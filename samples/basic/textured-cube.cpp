#include "app/App.h"
#include "app/Clock.h"
#include "app/TextureLoader.h"

#include <lumenika/Lumenika.h>

#include <cstdio>
#include <cstring>
#include <numbers>
#include <optional>

namespace gl = lmnk::gl;
namespace gfx = lmnk::gfx;
namespace scene = lmnk::scene;
namespace math = lmnk::math;
namespace smp = lmnk::samples;

struct Scene
{
    gl::ShaderCache shaderCache;
    gl::MeshCache meshCache;
    gl::Texture2DCache textureCache;
    gl::TextureCubeCache textureCubeCache;
    gl::SamplerCache samplerCache;
    gl::MaterialCache materialCache;
    std::optional<gl::RenderResources> renderResources;

    gl::Renderer renderer;
    gl::GeometryPass* geometryPass = nullptr;
    gl::PresentPass* presentPass = nullptr;

    gfx::MeshHandle cubeHandle;
    gfx::Texture2DHandle boxHandle;
    gfx::MaterialHandle cubeMaterial;

    smp::Clock clock;

    int lastAttemptedW = 0;
    int lastAttemptedH = 0;

    bool ready = false;
};

int main()
{
    std::optional<Scene> scene;

    return smp::run(
        { "Lumenika - textured cube", 800, 600, 4, 5 },

        // onInit
        [&] {
            scene.emplace();

            scene->cubeHandle = scene->meshCache.create(gfx::Primitive::cube());
            scene->boxHandle = scene->textureCache.add(smp::loadEmbeddedTexture("container/container.jpg", true, true));

            scene->renderResources.emplace(gl::RenderResources{ scene->meshCache,
                                                                scene->materialCache,
                                                                scene->shaderCache,
                                                                scene->textureCache,
                                                                scene->textureCubeCache,
                                                                scene->samplerCache });

            {
                gl::UnlitMaterial desc;
                desc.color = { 1.f, 1.f, 1.f };
                desc.diffuseMap = scene->boxHandle;
                scene->cubeMaterial = desc.build(scene->shaderCache, scene->materialCache);
            }

            scene->geometryPass = scene->renderer.createPass<gl::GeometryPass>("Geometry");
            scene->presentPass = scene->renderer.createPass<gl::PresentPass>("Present");
            const bool rendererReady = scene->renderer.initialize(*scene->renderResources);

            scene->geometryPass->setOutputSize(scene->textureCache, 800, 600);
            scene->geometryPass->setClearColor(true, 0.01f, 0.01f, 0.01f, 1.0f);
            scene->geometryPass->setClearDepth(true, 1.0f);
            scene->presentPass->setInput(scene->geometryPass->colorOutput());
            scene->presentPass->setTonemapEnabled(false);
            scene->presentPass->setGammaEnabled(true);


            const auto isValidTexture = [&](gfx::Texture2DHandle h) {
                const gl::Texture2D* tex = scene->textureCache.get(h);
                return tex != nullptr && tex->isValid();
            };

            scene->ready = rendererReady && scene->cubeHandle.isValid() && isValidTexture(scene->boxHandle) &&
                           scene->cubeMaterial.isValid() && scene->geometryPass != nullptr &&
                           scene->presentPass != nullptr && scene->geometryPass->colorOutput().isValid();

            if (!scene->ready)
            {
                std::fprintf(stderr, "[lumenika::samples] WARNING: texturedCube::main(): initialization incomplete\n");
            }
        },

        // onRender
        [&](int width, int height) {
            if (!scene || !scene->ready)
            {
                return;
            }

            const int safeW = (width > 0) ? width : 1;
            const int safeH = (height > 0) ? height : 1;

            if ((scene->geometryPass->outputWidth() != safeW || scene->geometryPass->outputHeight() != safeH) &&
                (scene->lastAttemptedW != safeW || scene->lastAttemptedH != safeH))
            {
                scene->lastAttemptedW = safeW;
                scene->lastAttemptedH = safeH;
                scene->geometryPass->setOutputSize(scene->textureCache, safeW, safeH);
                scene->presentPass->setInput(scene->geometryPass->colorOutput());
            }

            if (!scene->geometryPass->colorOutput().isValid())
            {
                return;
            }

            const auto& funcs = gl::Context::current().functions();
            funcs.glViewport(0, 0, safeW, safeH);

            const float t = scene->clock.elapsed();

            gl::FrameData frame;
            math::Mat4 view;
            math::mat4LookAt(view, 0.0f, 1.5f, 3.0f, 0.0f, 0.0f, 0.0f);
            math::Mat4 proj;
            const float aspect = static_cast<float>(safeW) / static_cast<float>(safeH);
            math::mat4Perspective(proj, std::numbers::pi_v<float> / 4.0f, aspect, 0.1f, 100.0f);
            math::Mat4 viewProj;
            math::mat4Mul(viewProj, proj, view);
            std::memcpy(frame.camera.view, view.data(), sizeof(frame.camera.view));
            std::memcpy(frame.camera.proj, proj.data(), sizeof(frame.camera.proj));
            std::memcpy(frame.camera.viewProj, viewProj.data(), sizeof(frame.camera.viewProj));
            frame.camera.position[0] = 0.0f;
            frame.camera.position[1] = 1.5f;
            frame.camera.position[2] = 3.0f;

            scene->geometryPass->clearQueue();

            math::Mat4 rx;
            math::Mat4 ry;
            math::mat4RotateX(rx, t * 0.4f);
            math::mat4RotateY(ry, t * 0.8f);

            gfx::RenderCommand cubeCmd;
            cubeCmd.mesh = scene->cubeHandle;
            cubeCmd.material = scene->cubeMaterial;
            math::mat4Mul(cubeCmd.transform, ry, rx);
            scene->geometryPass->submit(cubeCmd);

            scene->renderer.setFrameData(frame);
            scene->renderer.render();
        },

        // onShutdown
        [&] { scene.reset(); });
}
