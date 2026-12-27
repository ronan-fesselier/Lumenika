#include <doctest/doctest.h>

#include <lumenika/Lumenika.h>

using namespace lmnk::gl;
using namespace lmnk::gfx;

TEST_SUITE("SamplerCache - structural")
{
    TEST_CASE("Default SamplerCache is empty")
    {
        SamplerCache cache;
        CHECK(cache.empty());
        CHECK(cache.size() == 0);
    }

    TEST_CASE("Get on unknown handle returns nullptr")
    {
        SamplerCache cache;
        CHECK(cache.get(SamplerHandle{}) == nullptr);
        CHECK(cache.get(SamplerHandle{ 999 }) == nullptr);
    }

    TEST_CASE("Contains returns false for unknown handle")
    {
        SamplerCache cache;
        CHECK(!cache.contains(SamplerHandle{}));
        CHECK(!cache.contains(SamplerHandle{ 1 }));
    }

    TEST_CASE("Remove returns false on empty cache")
    {
        SamplerCache cache;
        CHECK(!cache.remove(SamplerHandle{ 1 }));
    }
}

TEST_SUITE("Texture2DCache")
{
    TEST_CASE("Texture2DCache::upload returns invalid handle and keeps cache empty on contract failure")
    {
        Texture2DCache cache;

        const unsigned char pixels[4] = { 255, 255, 255, 255 };
        Texture2D::Params params;
        params.internalFormat = Texture2D::InternalFormat::RGBA16F;

        const Texture2DHandle handle = cache.upload(pixels, 1, 1, params);
        CHECK_FALSE(handle.isValid());
        CHECK(cache.empty());
    }
}

TEST_SUITE("TextureCubeCache")
{
    TEST_CASE("TextureCubeCache::upload returns invalid handle and keeps cache empty on contract failure")
    {
        TextureCubeCache cache;

        TextureCube::FaceData faces[6]{};
        const unsigned char px[4] = { 255, 255, 255, 255 };

        for (auto& face : faces)
        {
            face.pixels = px;
            face.width = 1;
            face.height = 1;
        }

        TextureCube::Params params;
        params.internalFormat = TextureCube::InternalFormat::RGBA16F;

        const TextureCubeHandle handle = cache.upload(faces, params);
        CHECK_FALSE(handle.isValid());
        CHECK(cache.empty());
    }
}

TEST_SUITE("MeshCache - structural")
{
    TEST_CASE("Default MeshCache is empty")
    {
        MeshCache cache;
        CHECK(cache.empty());
        CHECK(cache.size() == 0);
    }

    TEST_CASE("Get on unknown handle returns nullptr")
    {
        MeshCache cache;
        CHECK(cache.get(MeshHandle{}) == nullptr);
        CHECK(cache.get(MeshHandle{ 999 }) == nullptr);
    }

    TEST_CASE("Contains returns false for unknown handle")
    {
        MeshCache cache;
        CHECK(!cache.contains(MeshHandle{}));
        CHECK(!cache.contains(MeshHandle{ 1 }));
    }

    TEST_CASE("Remove returns false on empty cache")
    {
        MeshCache cache;
        CHECK(!cache.remove(MeshHandle{ 1 }));
    }

    TEST_CASE("create rejects an invalid Desc and keeps cache empty")
    {
        MeshCache cache;

        Mesh::Desc desc{};
        desc.vertices = nullptr;
        desc.vertexDataSize = 12;
        desc.layout = VertexLayout{ VertexLayout::Type::Float3 };

        const MeshHandle handle = cache.create(desc);
        CHECK_FALSE(handle.isValid());
        CHECK(cache.empty());
    }

    TEST_CASE("create rejects an invalid MeshData and keeps cache empty")
    {
        MeshCache cache;

        MeshData data;
        data.layout = VertexLayout{ VertexLayout::Type::Float3 };

        const MeshHandle handle = cache.create(data);
        CHECK_FALSE(handle.isValid());
        CHECK(cache.empty());
    }
}

TEST_SUITE("MaterialCache - structural")
{
    TEST_CASE("Default MaterialCache is empty")
    {
        MaterialCache cache;
        CHECK(cache.empty());
        CHECK(cache.size() == 0);
    }

    TEST_CASE("Get on unknown handle returns nullptr")
    {
        MaterialCache cache;
        CHECK(cache.get(MaterialHandle{}) == nullptr);
        CHECK(cache.get(MaterialHandle{ 999 }) == nullptr);
    }

    TEST_CASE("Contains returns false for unknown handle")
    {
        MaterialCache cache;
        CHECK(!cache.contains(MaterialHandle{}));
        CHECK(!cache.contains(MaterialHandle{ 1 }));
    }

    TEST_CASE("Remove returns false on empty cache")
    {
        MaterialCache cache;
        CHECK(!cache.remove(MaterialHandle{ 1 }));
    }

    TEST_CASE("create rejects an invalid shader handle and keeps cache empty")
    {
        MaterialCache cache;

        const MaterialHandle handle = cache.create(ShaderHandle{}, RenderState{});
        CHECK_FALSE(handle.isValid());
        CHECK(cache.empty());
    }
}

TEST_SUITE("ShaderCache - structural")
{
    TEST_CASE("Default ShaderCache is empty")
    {
        ShaderCache cache;
        CHECK(cache.empty());
        CHECK(cache.size() == 0);
    }

    TEST_CASE("Get on unknown handle returns nullptr")
    {
        ShaderCache cache;
        CHECK(cache.get(ShaderHandle{}) == nullptr);
        CHECK(cache.get(ShaderHandle{ 999 }) == nullptr);
    }

    TEST_CASE("Contains returns false for unknown handle")
    {
        ShaderCache cache;
        CHECK(!cache.contains(ShaderHandle{}));
        CHECK(!cache.contains(ShaderHandle{ 1 }));
    }

    TEST_CASE("Remove returns false on empty cache")
    {
        ShaderCache cache;
        CHECK(!cache.remove(ShaderHandle{ 1 }));
    }

    TEST_CASE("compile rejects an empty source list and keeps cache empty")
    {
        ShaderCache cache;

        const ShaderHandle handle = cache.compile({});
        CHECK_FALSE(handle.isValid());
        CHECK(cache.empty());
    }
}
