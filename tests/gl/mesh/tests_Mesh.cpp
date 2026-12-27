#include <doctest/doctest.h>

#include <lumenika/gl/mesh/Mesh.h>

#include <utility>

using namespace lmnk::gl;
using namespace lmnk::gfx;

TEST_SUITE("Mesh")
{
    TEST_CASE("setInstanceData on an invalid mesh is a no-op")
    {
        Mesh mesh;
        const float instanceData[4] = { 1.f, 2.f, 3.f, 4.f };
        const VertexLayout layout{ VertexLayout::Type::Float4 };

        mesh.setInstanceData(instanceData, sizeof(instanceData), layout, 1);

        CHECK_FALSE(mesh.isValid());
        CHECK_FALSE(mesh.isIndexed());
        CHECK(mesh.vertexCount() == 0);
        CHECK(mesh.indexCount() == 0);
    }

    TEST_CASE("create rejects null vertices")
    {
        Mesh::Desc desc{};
        desc.vertices = nullptr;
        desc.vertexDataSize = 12;
        desc.layout = VertexLayout{ VertexLayout::Type::Float3 };

        const Mesh mesh = Mesh::create(desc);

        CHECK_FALSE(mesh.isValid());
    }

    TEST_CASE("create rejects zero vertexDataSize")
    {
        const float vertices[3] = { 0.f, 0.f, 0.f };

        Mesh::Desc desc{};
        desc.vertices = vertices;
        desc.vertexDataSize = 0;
        desc.layout = VertexLayout{ VertexLayout::Type::Float3 };

        const Mesh mesh = Mesh::create(desc);

        CHECK_FALSE(mesh.isValid());
    }

    TEST_CASE("create rejects a layout with zero stride")
    {
        const float vertices[3] = { 0.f, 0.f, 0.f };

        Mesh::Desc desc{};
        desc.vertices = vertices;
        desc.vertexDataSize = sizeof(vertices);
        desc.layout = VertexLayout{};

        const Mesh mesh = Mesh::create(desc);

        CHECK_FALSE(mesh.isValid());
    }

    TEST_CASE("create rejects vertexDataSize not a multiple of the layout stride")
    {
        const float vertices[5] = { 0.f, 0.f, 0.f, 0.f, 0.f };

        Mesh::Desc desc{};
        desc.vertices = vertices;
        desc.vertexDataSize = sizeof(vertices); // 20 bytes, stride is 12 (Float3)
        desc.layout = VertexLayout{ VertexLayout::Type::Float3 };

        const Mesh mesh = Mesh::create(desc);

        CHECK_FALSE(mesh.isValid());
    }

    TEST_CASE("create rejects a null indices pointer when indexCount is > 0")
    {
        const float vertices[3] = { 0.f, 0.f, 0.f };

        Mesh::Desc desc{};
        desc.vertices = vertices;
        desc.vertexDataSize = sizeof(vertices);
        desc.layout = VertexLayout{ VertexLayout::Type::Float3 };
        desc.indices = nullptr;
        desc.indexCount = 3;

        const Mesh mesh = Mesh::create(desc);

        CHECK_FALSE(mesh.isValid());
    }

    TEST_CASE("move construction leaves the source mesh invalid and empty")
    {
        Mesh a;
        Mesh b = std::move(a);

        CHECK_FALSE(a.isValid());
        CHECK_FALSE(a.isIndexed());
        CHECK(a.vertexCount() == 0);
        CHECK(a.indexCount() == 0);
        CHECK_FALSE(b.isValid());
    }

    TEST_CASE("move assignment leaves the source mesh invalid and empty")
    {
        Mesh a;
        Mesh b;
        b = std::move(a);

        CHECK_FALSE(a.isValid());
        CHECK_FALSE(a.isIndexed());
        CHECK(a.vertexCount() == 0);
        CHECK(a.indexCount() == 0);
        CHECK_FALSE(b.isValid());
    }
}
