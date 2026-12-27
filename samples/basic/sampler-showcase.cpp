#include "app/App.h"
#include "app/TextureLoader.h"

#include <lumenika/Lumenika.h>

#include <cstdio>
#include <optional>

namespace gl = lmnk::gl;
namespace gfx = lmnk::gfx;

// Shaders
static constexpr const char* VERT_SRC = R"glsl(
    #version 450 core

    layout(location = 0) in vec2 aPos;
    layout(location = 1) in vec2 aUV;

    out vec2 vUV;

    void main()
    {
        vUV = aUV;
        gl_Position = vec4(aPos, 0.0, 1.0);
    }
)glsl";

static constexpr const char* FRAG_SRC = R"glsl(
    #version 450 core

    in vec2 vUV;

    uniform sampler2D uTex0;

    out vec4 fragColor;

    void main()
    {
        fragColor = texture(uTex0, vUV);
    }
)glsl";

// Geometry: pos(2) + uv(2), three quads left to right
// clang-format off
static constexpr float VERTICES[] = {
    // Quad 1: clamp to edge + nearest
    -0.95f,  0.85f, -1.0f,  2.0f,
    -0.95f, -0.85f, -1.0f, -1.0f,
    -0.35f,  0.85f,  2.0f,  2.0f,
    -0.95f, -0.85f, -1.0f, -1.0f,
    -0.35f, -0.85f,  2.0f, -1.0f,
    -0.35f,  0.85f,  2.0f,  2.0f,

    // Quad 2: repeat + linear mipmap
    -0.30f,  0.85f, -1.0f,  2.0f,
    -0.30f, -0.85f, -1.0f, -1.0f,
     0.30f,  0.85f,  2.0f,  2.0f,
    -0.30f, -0.85f, -1.0f, -1.0f,
     0.30f, -0.85f,  2.0f, -1.0f,
     0.30f,  0.85f,  2.0f,  2.0f,

    // Quad 3: clamp to border + linear
     0.35f,  0.85f, -1.0f,  2.0f,
     0.35f, -0.85f, -1.0f, -1.0f,
     0.95f,  0.85f,  2.0f,  2.0f,
     0.35f, -0.85f, -1.0f, -1.0f,
     0.95f, -0.85f,  2.0f, -1.0f,
     0.95f,  0.85f,  2.0f,  2.0f
};
// clang-format on

struct Scene
{
    gl::VertexArray vao;
    gfx::VertexLayout layout{ { gfx::VertexLayout::Type::Float2, gfx::VertexLayout::Type::Float2 } };
    gl::Buffer vbo{ gl::Buffer::Target::VertexAttributesArray };
    gl::ShaderProgram program;

    gl::Texture2D box;
    gl::Sampler clampNearest;
    gl::Sampler repeatLinear;
    gl::Sampler clampBorder;

    bool ready = false;
};

int main()
{
    std::optional<Scene> scene;

    return lmnk::samples::run(
        { "Lumenika - sampler showcase", 1280, 720, 4, 5 },

        // onInit
        [&] {
            scene.emplace();

            scene->vao.bind();
            scene->vbo.bind();
            scene->vbo.setData(VERTICES, sizeof(VERTICES));
            scene->vao.setVertexLayout(scene->layout);
            scene->vao.unbind();

            scene->program = gl::ShaderProgram::fromSources(
                { { gl::ShaderProgram::Stage::Vertex, VERT_SRC }, { gl::ShaderProgram::Stage::Fragment, FRAG_SRC } });
            if (!scene->program.isValid())
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: samplerShowcase::main(): shader pipeline initialization failed\n");
            }

            scene->box = lmnk::samples::loadEmbeddedTexture("container/container.jpg");
            if (!scene->box.isValid())
            {
                std::fprintf(
                    stderr, "[lumenika::samples] WARNING: samplerShowcase::main(): texture initialization failed\n");
            }

            scene->clampNearest = gl::Sampler::create({ .minFilter = gl::Sampler::Filter::Nearest,
                                                        .magFilter = gl::Sampler::Filter::Nearest,
                                                        .wrapS = gl::Sampler::Wrap::ClampToEdge,
                                                        .wrapT = gl::Sampler::Wrap::ClampToEdge });
            if (!scene->clampNearest.isValid())
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: samplerShowcase::main(): clamp+nearest sampler initialization "
                    "failed\n");
            }

            scene->repeatLinear = gl::Sampler::create({ .minFilter = gl::Sampler::Filter::LinearMipmapLinear,
                                                        .magFilter = gl::Sampler::Filter::Linear,
                                                        .wrapS = gl::Sampler::Wrap::Repeat,
                                                        .wrapT = gl::Sampler::Wrap::Repeat });
            if (!scene->repeatLinear.isValid())
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: samplerShowcase::main(): repeat+linear sampler initialization "
                    "failed\n");
            }

            scene->clampBorder = gl::Sampler::create({ .minFilter = gl::Sampler::Filter::Linear,
                                                       .magFilter = gl::Sampler::Filter::Linear,
                                                       .wrapS = gl::Sampler::Wrap::ClampToBorder,
                                                       .wrapT = gl::Sampler::Wrap::ClampToBorder,
                                                       .borderColor = { 1.f, 0.f, 0.f, 1.f } });
            if (!scene->clampBorder.isValid())
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: samplerShowcase::main(): clamp+border sampler initialization "
                    "failed\n");
            }

            if (scene->program.isValid())
            {
                scene->program.bind();
                scene->program.setUniform("uTex0", 0);
                gl::ShaderProgram::unbind();
            }

            scene->ready = scene->program.isValid() && scene->box.isValid() && scene->clampNearest.isValid() &&
                           scene->repeatLinear.isValid() && scene->clampBorder.isValid();
            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: samplerShowcase::main(): initialization incomplete, rendering "
                    "disabled\n");
            }
        },

        // onRender
        [&](int width, int height) {
            if (!scene || !scene->ready)
            {
                return;
            }

            const auto& f = gl::Context::current().functions();

            f.glViewport(0, 0, width, height);
            f.glClearColor(0.08f, 0.09f, 0.12f, 1.0f);
            f.glClear(gl::COLOR_BUFFER_BIT);

            scene->program.bind();
            scene->box.bind(0);
            scene->vao.bind();

            // Quad 1: clamp to edge + nearest
            scene->clampNearest.bind(0);
            f.glDrawArrays(gl::TRIANGLES, 0, 6);

            // Quad 2: repeat + linear mipmap
            scene->repeatLinear.bind(0);
            f.glDrawArrays(gl::TRIANGLES, 6, 6);

            // Quad 3: clamp to border + linear
            scene->clampBorder.bind(0);
            f.glDrawArrays(gl::TRIANGLES, 12, 6);

            scene->vao.unbind();
            gl::Sampler::unbind(0);
            gl::Texture2D::unbind(0);
            gl::ShaderProgram::unbind();
        },

        // onShutdown
        [&] {
            scene.reset();
            // VertexArray, Buffer, ShaderProgram, Texture2D and Sampler cleaned up by RAII
        });
}
