#include <doctest/doctest.h>

#include <lumenika/gl/pipeline/passes/GeometryPass.h>

using namespace lmnk::gl;
using namespace lmnk::gfx;

TEST_SUITE("GeometryPass")
{
    TEST_CASE("Stores the name given at construction")
    {
        GeometryPass pass{ "Opaque" };
        CHECK(pass.name() == "Opaque");
    }

    TEST_CASE("Is enabled by default")
    {
        GeometryPass pass{ "Opaque" };
        CHECK(pass.isEnabled());
    }

    TEST_CASE("submit appends to the pass's own queue")
    {
        GeometryPass pass{ "Opaque" };
        CHECK(pass.queue().empty());

        pass.submit(RenderCommand{});
        CHECK(pass.queue().size() == 1);
    }

    TEST_CASE("clearQueue removes all queued commands")
    {
        GeometryPass pass{ "Opaque" };
        pass.submit(RenderCommand{});
        pass.clearQueue();
        CHECK(pass.queue().empty());
    }

    TEST_CASE("execute() on an uninitialized pass is a no-op")
    {
        GeometryPass pass{ "Opaque" };
        pass.submit(RenderCommand{});

        MeshCache meshes;
        MaterialCache materials;
        ShaderCache shaders;
        Texture2DCache textures2D;
        TextureCubeCache texturesCube;
        SamplerCache samplers;
        RenderResources resources{ meshes, materials, shaders, textures2D, texturesCube, samplers };

        lmnk::gl::RenderPass& base = pass;
        CHECK_NOTHROW(base.execute(&resources));
    }
}
