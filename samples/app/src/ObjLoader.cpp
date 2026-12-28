#include "../ObjLoader.h"

#include <TangentUtils.h>

#include <charconv>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <unordered_map>

namespace lmnk::samples
{
    namespace
    {
        // Hash function for vertex indices (v/vt/vn)
        struct VertexKey
        {
            int posIdx = 0;
            int uvIdx = 0;
            int normalIdx = 0;

            bool operator==(const VertexKey& other) const noexcept
            {
                return posIdx == other.posIdx && uvIdx == other.uvIdx && normalIdx == other.normalIdx;
            }
        };

        struct VertexKeyHash
        {
            std::size_t operator()(const VertexKey& k) const noexcept
            {
                // boost::hash_combine-style mix: avoids components cancelling each other out on collision
                std::size_t seed = std::hash<int>{}(k.posIdx);
                seed ^= std::hash<int>{}(k.uvIdx) + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
                seed ^= std::hash<int>{}(k.normalIdx) + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
                return seed;
            }
        };

        bool parseIndexComponent(const std::string& part, int& out)
        {
            if (part.empty())
            {
                return true;
            }

            const auto result = std::from_chars(part.data(), part.data() + part.size(), out);
            return result.ec == std::errc{};
        }

        // Parse OBJ face index format: v, v/vt, v/vt/vn, v//vn
        std::optional<VertexKey> parseFaceIndex(const std::string& token)
        {
            VertexKey key;
            std::istringstream ss(token);
            std::string part;

            // Position (required)
            if (!std::getline(ss, part, '/') || !parseIndexComponent(part, key.posIdx))
            {
                return std::nullopt;
            }

            // UV (optional)
            if (std::getline(ss, part, '/') && !parseIndexComponent(part, key.uvIdx))
            {
                return std::nullopt;
            }

            // Normal (optional)
            if (std::getline(ss, part, '/') && !parseIndexComponent(part, key.normalIdx))
            {
                return std::nullopt;
            }

            return key;
        }
    } // namespace

    std::optional<gfx::MeshData> ObjLoader::fromSource(std::string_view sourceText)
    {
        std::istringstream stream(std::string{ sourceText });
        return parseOBJ(stream, "<embedded>");
    }

    std::optional<gfx::MeshData> ObjLoader::fromFile(const std::filesystem::path& path)
    {
        std::ifstream file(path);
        if (!file.is_open())
        {
            std::fprintf(
                stderr,
                "[lumenika::samples] WARNING: ObjLoader::fromFile(): Failed to open file: %s\n",
                path.string().c_str());
            return std::nullopt;
        }

        return parseOBJ(file, path.string());
    }

    std::optional<gfx::MeshData> ObjLoader::parseOBJ(std::istream& stream, std::string_view sourceName)
    {
        std::vector<float> positions; // x, y, z
        std::vector<float> normals;   // nx, ny, nz
        std::vector<float> uvs;       // u, v

        std::vector<float> interleavedVertices;
        std::vector<unsigned int> indices;
        std::unordered_map<VertexKey, unsigned int, VertexKeyHash> vertexMap;

        std::string line;
        while (std::getline(stream, line))
        {
            if (line.empty() || line[0] == '#')
            {
                continue;
            }

            std::istringstream ss{ line };
            std::string prefix;
            ss >> prefix;

            if (prefix == "v") // Vertex position
            {
                float x = 0.0f, y = 0.0f, z = 0.0f;
                if (!(ss >> x >> y >> z))
                {
                    std::fprintf(
                        stderr,
                        "[lumenika::samples] WARNING: ObjLoader::parseOBJ(): Malformed 'v' line in OBJ: %.*s\n",
                        static_cast<int>(sourceName.size()),
                        sourceName.data());
                    return std::nullopt;
                }
                positions.push_back(x);
                positions.push_back(y);
                positions.push_back(z);
            }
            else if (prefix == "vt") // Texture coordinate
            {
                float u = 0.0f, v = 0.0f;
                if (!(ss >> u >> v))
                {
                    std::fprintf(
                        stderr,
                        "[lumenika::samples] WARNING: ObjLoader::parseOBJ(): Malformed 'vt' line in OBJ: %.*s\n",
                        static_cast<int>(sourceName.size()),
                        sourceName.data());
                    return std::nullopt;
                }
                uvs.push_back(u);
                uvs.push_back(v);
            }
            else if (prefix == "vn") // Normal
            {
                float nx = 0.0f, ny = 0.0f, nz = 0.0f;
                if (!(ss >> nx >> ny >> nz))
                {
                    std::fprintf(
                        stderr,
                        "[lumenika::samples] WARNING: ObjLoader::parseOBJ(): Malformed 'vn' line in OBJ: %.*s\n",
                        static_cast<int>(sourceName.size()),
                        sourceName.data());
                    return std::nullopt;
                }
                normals.push_back(nx);
                normals.push_back(ny);
                normals.push_back(nz);
            }
            else if (prefix == "f") // Face
            {
                std::vector<std::string> faceTokens;
                std::string token;
                while (ss >> token)
                {
                    faceTokens.push_back(token);
                }

                // Triangulate if needed (quad -> 2 triangles)
                for (size_t i = 1; i + 1 < faceTokens.size(); ++i)
                {
                    for (size_t j : { size_t{ 0 }, i, i + 1 })
                    {
                        const auto parsedKey = parseFaceIndex(faceTokens[j]);
                        if (!parsedKey.has_value())
                        {
                            std::fprintf(
                                stderr,
                                "[lumenika::samples] WARNING: ObjLoader::parseOBJ(): Malformed face index '%s' in OBJ: "
                                "%.*s\n",
                                faceTokens[j].c_str(),
                                static_cast<int>(sourceName.size()),
                                sourceName.data());
                            return std::nullopt;
                        }
                        const VertexKey& key = *parsedKey;

                        // Check if we've seen this vertex combination before
                        auto it = vertexMap.find(key);
                        if (it != vertexMap.end())
                        {
                            indices.push_back(it->second);
                        }
                        else
                        {
                            unsigned int newIndex = static_cast<unsigned int>(interleavedVertices.size() / 8);

                            // Add interleaved vertex: pos(3) + normal(3) + uv(2)
                            const int posCount = static_cast<int>(positions.size() / 3);
                            const int posIdx = key.posIdx < 0 ? posCount + key.posIdx + 1 : key.posIdx;
                            if (posIdx <= 0 || posIdx > posCount)
                            {
                                std::fprintf(
                                    stderr,
                                    "[lumenika::samples] WARNING: ObjLoader::parseOBJ(): face position index %d out "
                                    "of bounds (%d vertices) in OBJ: %.*s\n",
                                    key.posIdx,
                                    posCount,
                                    static_cast<int>(sourceName.size()),
                                    sourceName.data());
                                return std::nullopt;
                            }
                            {
                                int idx = (posIdx - 1) * 3;
                                interleavedVertices.push_back(positions[idx]);
                                interleavedVertices.push_back(positions[idx + 1]);
                                interleavedVertices.push_back(positions[idx + 2]);
                            }

                            // Normal
                            const int normalCount = static_cast<int>(normals.size() / 3);
                            const int normalIdx = key.normalIdx < 0 ? normalCount + key.normalIdx + 1 : key.normalIdx;
                            if (normalIdx > 0 && normalIdx <= normalCount)
                            {
                                int idx = (normalIdx - 1) * 3;
                                interleavedVertices.push_back(normals[idx]);
                                interleavedVertices.push_back(normals[idx + 1]);
                                interleavedVertices.push_back(normals[idx + 2]);
                            }
                            else
                            {
                                interleavedVertices.push_back(0.0f);
                                interleavedVertices.push_back(1.0f);
                                interleavedVertices.push_back(0.0f);
                            }

                            // UV
                            const int uvCount = static_cast<int>(uvs.size() / 2);
                            const int uvIdx = key.uvIdx < 0 ? uvCount + key.uvIdx + 1 : key.uvIdx;
                            if (uvIdx > 0 && uvIdx <= uvCount)
                            {
                                int idx = (uvIdx - 1) * 2;
                                interleavedVertices.push_back(uvs[idx]);
                                interleavedVertices.push_back(uvs[idx + 1]);
                            }
                            else
                            {
                                interleavedVertices.push_back(0.0f);
                                interleavedVertices.push_back(0.0f);
                            }

                            vertexMap[key] = newIndex;
                            indices.push_back(newIndex);
                        }
                    }
                }
            }
        }

        if (interleavedVertices.empty())
        {
            std::fprintf(
                stderr,
                "[lumenika::samples] WARNING: ObjLoader::parseOBJ(): No vertices found in OBJ: %.*s\n",
                static_cast<int>(sourceName.size()),
                sourceName.data());

            return std::nullopt;
        }

        gfx::detail::computeTangents(interleavedVertices, indices);

        gfx::MeshData data;
        data.setVertexData(
            interleavedVertices.data(),
            interleavedVertices.size() * sizeof(float),
            {
                gfx::VertexLayout::Type::Float3, // position
                gfx::VertexLayout::Type::Float3, // normal
                gfx::VertexLayout::Type::Float2, // uv
                gfx::VertexLayout::Type::Float4  // tangent (xyz + handedness w)
            });
        data.setIndexData(indices.data(), indices.size(), gfx::MeshData::IndexType::UInt32);

        return data;
    }
} // namespace lmnk::samples
