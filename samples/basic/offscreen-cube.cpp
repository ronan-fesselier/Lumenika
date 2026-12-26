#include "app/App.h"
#include "app/Clock.h"
#include "app/TextureLoader.h"

#include <lumenika/Lumenika.h>

#include <cstdio>
#include <numbers>
#include <optional>

namespace gl = lmnk::gl;
namespace gfx = lmnk::gfx;
namespace math = lmnk::math;

// Shaders
static constexpr const char* VERT_SRC = R"glsl(
    #version 450 core

    layout(location = 0) in vec3 aPos;
    layout(location = 1) in vec2 aUV;

    uniform mat4 uModel;
    uniform mat4 uView;
    uniform mat4 uProj;

    out vec2 vUV;

    void main()
    {
        vUV         = aUV;
        gl_Position = uProj * uView * uModel * vec4(aPos, 1.0);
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

static constexpr const char* QUAD_VERT_SRC = R"glsl(
    #version 450 core

    layout(location = 0) in vec2 aPos;
    layout(location = 1) in vec2 aUV;

    out vec2 vUV;

    void main()
    {
        vUV         = aUV;
        gl_Position = vec4(aPos, 0.0, 1.0);
    }
)glsl";

static constexpr const char* QUAD_FRAG_SRC = R"glsl(
    #version 450 core

    in vec2 vUV;
    uniform sampler2D uRenderTarget;
    uniform vec2 uTexelSize;

    out vec4 fragColor;

    void main()
    {
        // 9x9 box blur: demonstrates sampling neighboring pixels, which requires
        // rendering to an offscreen texture first rather than drawing directly to screen
        vec4 sum = vec4(0.0);
        for (int y = -4; y <= 4; ++y)
        {
            for (int x = -4; x <= 4; ++x)
            {
                vec2 offset = vec2(float(x), float(y)) * uTexelSize;
                sum += texture(uRenderTarget, vUV + offset);
            }
        }
        fragColor = sum / 81.0;
    }
)glsl";

// Scene
struct Scene
{
    // Offscreen pass
    gl::VertexArray cubeVao;
    gfx::VertexLayout cubeLayout{ { gfx::VertexLayout::Type::Float3, gfx::VertexLayout::Type::Float2 } };
    gl::Buffer cubeVbo{ gl::Buffer::Target::VertexAttributesArray };
    gl::ShaderProgram cubeProgram;
    gl::Texture2D textureBox;
    gl::RenderTarget rt;

    // Blit pass
    gl::ShaderProgram quadProg;
    gl::Buffer quadVbo{ gl::Buffer::Target::VertexAttributesArray };
    gl::VertexArray quadVao;

    lmnk::samples::Clock clock;
    bool ready = false;
};

// Geometry: pos(3) + uv(2), 36 vertices
// clang-format off
static constexpr float CUBE_VERTICES[] = {
    // +Z
    -0.5f,-0.5f, 0.5f,  0.0f, 0.0f,   0.5f,-0.5f, 0.5f,  1.0f, 0.0f,   0.5f, 0.5f, 0.5f,  1.0f, 1.0f,
    -0.5f,-0.5f, 0.5f,  0.0f, 0.0f,   0.5f, 0.5f, 0.5f,  1.0f, 1.0f,  -0.5f, 0.5f, 0.5f,  0.0f, 1.0f,
    // -Z
     0.5f,-0.5f,-0.5f,  0.0f, 0.0f,  -0.5f,-0.5f,-0.5f,  1.0f, 0.0f,  -0.5f, 0.5f,-0.5f,  1.0f, 1.0f,
     0.5f,-0.5f,-0.5f,  0.0f, 0.0f,  -0.5f, 0.5f,-0.5f,  1.0f, 1.0f,   0.5f, 0.5f,-0.5f,  0.0f, 1.0f,
    // -X
    -0.5f,-0.5f,-0.5f,  0.0f, 0.0f,  -0.5f,-0.5f, 0.5f,  1.0f, 0.0f,  -0.5f, 0.5f, 0.5f,  1.0f, 1.0f,
    -0.5f,-0.5f,-0.5f,  0.0f, 0.0f,  -0.5f, 0.5f, 0.5f,  1.0f, 1.0f,  -0.5f, 0.5f,-0.5f,  0.0f, 1.0f,
    // +X
     0.5f,-0.5f, 0.5f,  1.0f, 0.0f,   0.5f,-0.5f,-0.5f,  0.0f, 0.0f,   0.5f, 0.5f,-0.5f,  0.0f, 1.0f,
     0.5f,-0.5f, 0.5f,  1.0f, 0.0f,   0.5f, 0.5f,-0.5f,  0.0f, 1.0f,   0.5f, 0.5f, 0.5f,  1.0f, 1.0f,
    // -Y
    -0.5f,-0.5f,-0.5f,  0.0f, 0.0f,   0.5f,-0.5f,-0.5f,  1.0f, 0.0f,   0.5f,-0.5f, 0.5f,  1.0f, 1.0f,
    -0.5f,-0.5f,-0.5f,  0.0f, 0.0f,   0.5f,-0.5f, 0.5f,  1.0f, 1.0f,  -0.5f,-0.5f, 0.5f,  0.0f, 1.0f,
    // +Y
    -0.5f, 0.5f, 0.5f,  0.0f, 0.0f,   0.5f, 0.5f, 0.5f,  1.0f, 0.0f,   0.5f, 0.5f,-0.5f,  1.0f, 1.0f,
    -0.5f, 0.5f, 0.5f,  0.0f, 0.0f,   0.5f, 0.5f,-0.5f,  1.0f, 1.0f,  -0.5f, 0.5f,-0.5f,  0.0f, 1.0f
};

static constexpr float QUAD_VERTICES[] = {
    // x      y      u     v
    -1.0f,  1.0f,  0.0f, 1.0f,
    -1.0f, -1.0f,  0.0f, 0.0f,
     1.0f,  1.0f,  1.0f, 1.0f,
     1.0f, -1.0f,  1.0f, 0.0f
};
// clang-format on

// Entry point
int main()
{
    static constexpr int RT_W = 512;
    static constexpr int RT_H = 512;

    std::optional<Scene> scene;

    return lmnk::samples::run(
        { "Lumenika - offscreen cube", 800, 600, 4, 5 },

        // onInit
        [&] {
            scene.emplace();

            const auto& f = gl::Context::current().functions();

            // Cube
            scene->cubeProgram = gl::ShaderProgram::fromSources(
                { { gl::ShaderProgram::Stage::Vertex, VERT_SRC }, { gl::ShaderProgram::Stage::Fragment, FRAG_SRC } });
            if (!scene->cubeProgram.isValid())
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: offscreenCube::main(): cube shader pipeline initialization failed\n");
            }

            scene->textureBox = lmnk::samples::loadEmbeddedTexture("container/container.jpg");
            if (!scene->textureBox.isValid())
            {
                std::fprintf(
                    stderr, "[lumenika::samples] WARNING: offscreenCube::main(): box texture initialization failed\n");
            }

            scene->cubeVao.bind();
            scene->cubeVbo.bind();
            scene->cubeVbo.setData(CUBE_VERTICES, sizeof(CUBE_VERTICES));
            scene->cubeVao.setVertexLayout(scene->cubeLayout);
            scene->cubeVao.unbind();

            if (scene->cubeProgram.isValid())
            {
                scene->cubeProgram.bind();
                scene->cubeProgram.setUniform("uTex0", 0);
                gl::ShaderProgram::unbind();
            }

            // Quad
            scene->quadProg = gl::ShaderProgram::fromSources({ { gl::ShaderProgram::Stage::Vertex, QUAD_VERT_SRC },
                                                               { gl::ShaderProgram::Stage::Fragment, QUAD_FRAG_SRC } });
            if (!scene->quadProg.isValid())
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: offscreenCube::main(): blit shader pipeline initialization failed\n");
            }

            scene->quadVao.bind();
            scene->quadVbo.bind();
            scene->quadVbo.setData(QUAD_VERTICES, sizeof(QUAD_VERTICES));
            scene->quadVao.setVertexLayout({ gfx::VertexLayout::Type::Float2, gfx::VertexLayout::Type::Float2 });
            scene->quadVao.unbind();

            scene->rt.resize(RT_W, RT_H);
            const bool rtReady = scene->rt.isValid() && scene->rt.isComplete();
            if (!rtReady)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: offscreenCube::main(): render target initialization failed or "
                    "incomplete\n");
            }

            if (scene->quadProg.isValid())
            {
                scene->quadProg.bind();
                scene->quadProg.setUniform("uRenderTarget", 0);
                gl::ShaderProgram::unbind();
            }

            f.glEnable(gl::DEPTH_TEST);

            scene->ready =
                scene->cubeProgram.isValid() && scene->textureBox.isValid() && rtReady && scene->quadProg.isValid();
            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: offscreenCube::main(): initialization incomplete, rendering "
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

            const float t = scene->clock.elapsed();

            math::Mat4 rx, ry, model;
            math::mat4RotateX(rx, t * 0.4f);
            math::mat4RotateY(ry, t * 0.8f);
            math::mat4Mul(model, ry, rx);

            math::Mat4 view;
            math::mat4LookAt(view, 0.0f, 1.5f, 3.0f, 0.0f, 0.0f, 0.0f);

            math::Mat4 proj;
            const float aspect = height > 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;
            math::mat4Perspective(proj, std::numbers::pi_v<float> / 4.0f, aspect, 0.1f, 100.0f);

            // Offscreen pass
            scene->rt.bind();
            f.glViewport(0, 0, RT_W, RT_H);
            f.glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
            f.glClear(gl::COLOR_BUFFER_BIT | gl::DEPTH_BUFFER_BIT);

            scene->cubeProgram.bind();
            scene->cubeProgram.setUniformMat4("uModel", model.data());
            scene->cubeProgram.setUniformMat4("uView", view.data());
            scene->cubeProgram.setUniformMat4("uProj", proj.data());

            scene->textureBox.bind(0);

            scene->cubeVao.bind();
            f.glDrawArrays(gl::TRIANGLES, 0, 36);
            scene->cubeVao.unbind();

            gl::Texture2D::unbind(0);
            gl::ShaderProgram::unbind();
            scene->rt.unbind();

            // Blit pass
            f.glViewport(0, 0, width, height);
            f.glClearColor(0.12f, 0.12f, 0.12f, 1.0f);
            f.glClear(gl::COLOR_BUFFER_BIT | gl::DEPTH_BUFFER_BIT);
            f.glDisable(gl::DEPTH_TEST);

            scene->quadProg.bind();
            scene->quadProg.setUniform(
                "uTexelSize",
                gfx::UniformVec2{ 1.0f / static_cast<float>(scene->rt.width()),
                                  1.0f / static_cast<float>(scene->rt.height()) });
            scene->rt.texture().bind(0);
            scene->quadVao.bind();
            f.glDrawArrays(gl::TRIANGLE_STRIP, 0, 4);
            scene->quadVao.unbind();

            gl::Texture2D::unbind(0);
            gl::ShaderProgram::unbind();
            f.glEnable(gl::DEPTH_TEST);
        },

        // onShutdown
        [&] {
            scene.reset();
            // VertexArray, Buffer, ShaderProgram and Texture2D cleaned up by RAII
        });
}
