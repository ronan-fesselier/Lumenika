#include <doctest/doctest.h>

#include <lumenika/gfx/mesh/Primitive.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

using namespace lmnk::gfx;

namespace
{
    bool indicesInRange(const MeshData& mesh)
    {
        if (mesh.vertexCount == 0)
        {
            return mesh.indexCount == 0;
        }

        if (mesh.indexCount == 0)
        {
            return true;
        }

        if (mesh.indexType == MeshData::IndexType::UInt32)
        {
            constexpr std::size_t INDEX_BYTE_SIZE = 4u;
            const std::byte* cursor = mesh.indexData.data();
            for (std::size_t i = 0; i < mesh.indexCount; ++i)
            {
                std::uint32_t idx = 0;
                std::memcpy(&idx, cursor, INDEX_BYTE_SIZE);
                if (static_cast<std::size_t>(idx) >= mesh.vertexCount)
                {
                    return false;
                }

                cursor += INDEX_BYTE_SIZE;
            }
            return true;
        }

        constexpr std::size_t INDEX_BYTE_SIZE = 2u;
        const std::byte* cursor = mesh.indexData.data();
        for (std::size_t i = 0; i < mesh.indexCount; ++i)
        {
            std::uint16_t idx = 0;
            std::memcpy(&idx, cursor, INDEX_BYTE_SIZE);
            if (static_cast<std::size_t>(idx) >= mesh.vertexCount)
            {
                return false;
            }

            cursor += INDEX_BYTE_SIZE;
        }
        return true;
    }
} // namespace

TEST_SUITE("Primitive")
{
    TEST_CASE("cube layout and counts")
    {
        const MeshData mesh = Primitive::cube();

        CHECK(mesh.layout.attributes().size() == 4);
        CHECK(mesh.layout.stride() == 48); // 12 floats
        CHECK(mesh.vertexCount == 24);
        CHECK(mesh.vertexData.size() == 24u * 48u);
        CHECK(mesh.indexCount == 36);
        CHECK(indicesInRange(mesh));
    }

    TEST_CASE("cube generates tangents orthogonal to the normal, unit length, with correct handedness")
    {
        const MeshData mesh = Primitive::cube();

        constexpr std::size_t STRIDE_FLOATS = 12;
        float v[STRIDE_FLOATS];
        std::memcpy(v, mesh.vertexData.data(), sizeof(v));

        const float nx = v[3], ny = v[4], nz = v[5];
        const float tx = v[8], ty = v[9], tz = v[10];
        const float tw = v[11];

        CHECK(nx == doctest::Approx(1.0f));
        CHECK(ny == doctest::Approx(0.0f));
        CHECK(nz == doctest::Approx(0.0f));

        const float tangentLen = std::sqrt(tx * tx + ty * ty + tz * tz);
        CHECK(tangentLen == doctest::Approx(1.0f));

        const float dotNT = nx * tx + ny * ty + nz * tz;
        CHECK(dotNT == doctest::Approx(0.0f).epsilon(1e-5));

        CHECK(tx == doctest::Approx(0.0f));
        CHECK(ty == doctest::Approx(0.0f));
        CHECK(tz == doctest::Approx(1.0f));
        CHECK(tw == doctest::Approx(-1.0f));
    }

    TEST_CASE("plane default layout and counts")
    {
        const MeshData mesh = Primitive::plane();

        CHECK(mesh.layout.attributes().size() == 4);
        CHECK(mesh.layout.stride() == 48); // 12 floats
        CHECK(mesh.vertexCount == 4);
        CHECK(mesh.vertexData.size() == 4u * 48u);
        CHECK(mesh.indexCount == 6);
        CHECK(indicesInRange(mesh));
    }

    TEST_CASE("plane clamps invalid subdivisions")
    {
        const MeshData mesh = Primitive::plane(0, 0);

        CHECK(mesh.vertexCount == 4);
        CHECK(mesh.indexCount == 6);
        CHECK(indicesInRange(mesh));
    }

    TEST_CASE("uvSphere counts follow stacks and slices")
    {
        constexpr int STACKS = 6;
        constexpr int SLICES = 10;
        const MeshData mesh = Primitive::uvSphere(STACKS, SLICES);

        const std::size_t expectedVertices =
            static_cast<std::size_t>(STACKS + 1) * static_cast<std::size_t>(SLICES + 1);
        const std::size_t expectedIndices = static_cast<std::size_t>(STACKS) * static_cast<std::size_t>(SLICES) * 6u;

        CHECK(mesh.layout.attributes().size() == 4);
        CHECK(mesh.layout.stride() == 48); // 12 floats
        CHECK(mesh.vertexCount == expectedVertices);
        CHECK(mesh.vertexData.size() == expectedVertices * 48u);
        CHECK(mesh.indexCount == expectedIndices);
        CHECK(indicesInRange(mesh));
    }

    TEST_CASE("uvSphere clamps invalid arguments")
    {
        const MeshData mesh = Primitive::uvSphere(0, 0);

        // clamps to stacks=1, slices=3
        CHECK(mesh.vertexCount == 8);
        CHECK(mesh.indexCount == 18);
        CHECK(indicesInRange(mesh));
    }

    TEST_CASE("quad layout and counts")
    {
        const MeshData mesh = Primitive::quad();

        CHECK(mesh.layout.attributes().size() == 2);
        CHECK(mesh.layout.stride() == 20); // 5 floats
        CHECK(mesh.vertexCount == 4);
        CHECK(mesh.vertexData.size() == 4u * 20u);
        CHECK(mesh.indexCount == 6);
        CHECK(indicesInRange(mesh));
    }
}
