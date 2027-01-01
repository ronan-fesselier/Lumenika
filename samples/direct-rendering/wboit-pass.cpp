#include "app/App.h"
#include "app/Clock.h"

#include <lumenika/Lumenika.h>

#include <cstdio>
#include <optional>

namespace gl = lmnk::gl;
namespace gfx = lmnk::gfx;
namespace scene = lmnk::scene;
namespace math = lmnk::math;
namespace smp = lmnk::samples;

namespace
{
    constexpr float SPHERE_RING_RADIUS = 1.6f;
} // namespace

struct Scene
{
    gl::ShaderCache shaderCache;
    gl::MeshCache meshCache;
    gl::Texture2DCache textureCache;
    gl::TextureCubeCache textureCubeCache;
    gl::SamplerCache samplerCache;
    gl::MaterialCache materialCache;
    std::optional<gl::RenderResources> renderResources;

    gl::ForwardRenderPath path;
    gl::WboitPass* wboitPass = nullptr;

    gfx::MeshHandle cubeHandle;
    gfx::MeshHandle sphereHandle;

    gfx::MaterialHandle cubeMaterial;

    scene::OrbitCamera orbitCamera;

    bool middleDown = false;
    bool rightDown = false;
    bool hasMouse = false;
    int lastMouseX = 0;
    int lastMouseY = 0;

    float time = 0.0f;
    smp::Clock clock;

    int lastAttemptedW = 0;
    int lastAttemptedH = 0;

    bool ready = false;
};

int main()
{
    std::optional<Scene> scene;

    return smp::run(
        { "Lumenika - WBOIT pass", 1000, 700, 4, 5 },

        // onInit
        [&] {
            scene.emplace();

            scene->cubeHandle = scene->meshCache.create(gfx::Primitive::cube());
            scene->sphereHandle = scene->meshCache.create(gfx::Primitive::uvSphere());

            scene->renderResources.emplace(gl::RenderResources{ scene->meshCache,
                                                                scene->materialCache,
                                                                scene->shaderCache,
                                                                scene->textureCache,
                                                                scene->textureCubeCache,
                                                                scene->samplerCache });

            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseColor = { 0.95f, 0.90f, 0.30f };
                desc.specularColor = { 0.3f, 0.3f, 0.3f };
                desc.shininess = 24.0f;
                scene->cubeMaterial = desc.build(*scene->renderResources);
            }

            scene->wboitPass = scene->path.enableTransparency<gl::WboitPass>("Wboit");

            auto* grid = scene->path.addOverlay<gl::GridPass>("Grid");
            grid->setGridSize(1.0f);
            grid->setFadeDistance(60.0f);
            auto* axes = scene->path.addOverlay<gl::AxesPass>("Axes");
            axes->setAxisLength(1000.0f);
            axes->setFadeDistance(60.0f);

            scene->path.setClearColor(0.08f, 0.10f, 0.14f, 1.0f);
            scene->path.setTonemapEnabled(true);
            scene->path.setGammaEnabled(true);

            const bool pathReady = scene->path.initialize(*scene->renderResources, 1000, 700);

            scene->orbitCamera.distance = 6.0f;
            scene->orbitCamera.elevation = 0.4f;
            scene->orbitCamera.target[1] = 0.75f;

            scene->ready = pathReady && scene->cubeHandle.isValid() && scene->sphereHandle.isValid() &&
                           scene->cubeMaterial.isValid() && scene->wboitPass != nullptr;

            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: wboitPass::main(): initialization incomplete, rendering "
                    "disabled\n");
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

            if (scene->lastAttemptedW != safeW || scene->lastAttemptedH != safeH)
            {
                scene->lastAttemptedW = safeW;
                scene->lastAttemptedH = safeH;
                scene->path.setOutputSize(safeW, safeH);
            }

            const auto& funcs = gl::Context::current().functions();
            funcs.glViewport(0, 0, safeW, safeH);

            gl::FrameData frame;
            frame.camera = scene->orbitCamera.toGpuData(
                0.785f, static_cast<float>(safeW) / static_cast<float>(safeH), 0.1f, 500.0f);

            scene::AmbientLight ambient;
            ambient.color[0] = ambient.color[1] = ambient.color[2] = 1.0f;
            ambient.intensity = 0.12f;
            frame.ambientLight = ambient.toGpuData();

            scene::DirectionalLight dirLight;
            dirLight.direction[0] = -0.4f;
            dirLight.direction[1] = -0.8f;
            dirLight.direction[2] = -0.2f;
            dirLight.color[0] = dirLight.color[1] = dirLight.color[2] = 1.0f;
            dirLight.intensity = 1.0f;
            frame.directionalLight = dirLight.toGpuData();

            scene->path.geometryPass().clearQueue();
            scene->wboitPass->clearQueue();

            scene->time += scene->clock.tick();

            gfx::RenderCommand cubeCmd;
            cubeCmd.mesh = scene->cubeHandle;
            cubeCmd.material = scene->cubeMaterial;
            math::mat4Translate(cubeCmd.transform, 0.0f, 0.0f, 0.0f);
            scene->path.geometryPass().submit(cubeCmd);

            const float r = SPHERE_RING_RADIUS;
            const gfx::UniformVec3 colors[3] = { { 1.0f, 0.2f, 0.2f }, { 0.2f, 1.0f, 0.3f }, { 0.2f, 0.4f, 1.0f } };
            const float offsets[3][3] = { { 0.0f, 1.5f, r },
                                          { -0.8f * r, 1.5f, -0.5f * r },
                                          { 0.8f * r, 1.5f, -0.5f * r } };

            for (int i = 0; i < 3; ++i)
            {
                gl::WboitPass::Command cmd;
                cmd.mesh = scene->sphereHandle;
                cmd.color = colors[i];
                cmd.opacity = 0.45f;
                math::mat4Translate(cmd.transform, offsets[i][0], offsets[i][1], offsets[i][2]);
                scene->wboitPass->submit(cmd);
            }

            scene->path.render(frame);
        },

        // onShutdown
        [&] { scene.reset(); },

        // onMouseMove
        [&](int x, int y) {
            if (!scene)
            {
                return;
            }
            if (!scene->hasMouse)
            {
                scene->lastMouseX = x;
                scene->lastMouseY = y;
                scene->hasMouse = true;
                return;
            }
            const float dx = static_cast<float>(x - scene->lastMouseX);
            const float dy = static_cast<float>(y - scene->lastMouseY);
            scene->lastMouseX = x;
            scene->lastMouseY = y;
            if (scene->middleDown)
            {
                scene->orbitCamera.orbit(dx, dy);
            }
            if (scene->rightDown)
            {
                scene->orbitCamera.pan(dx, dy);
            }
        },

        // onMouseButton
        [&](int button, bool pressed) {
            if (!scene)
            {
                return;
            }
            if (button == 2)
            {
                scene->middleDown = pressed;
            }
            if (button == 3)
            {
                scene->rightDown = pressed;
            }
        },

        // onScroll
        [&](float delta) {
            if (!scene)
            {
                return;
            }
            scene->orbitCamera.zoom(delta);
        });
}
