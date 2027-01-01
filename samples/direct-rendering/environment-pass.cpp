#include "app/App.h"
#include "app/Clock.h"
#include "app/TextureCubeLoader.h"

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
    constexpr float LIGHT_DIR[3] = { 0.55f, -1.0f, 0.35f };
    constexpr float LIGHT_INTENSITY = 1.0f;
    constexpr float AMBIENT_INTENSITY = 0.15f;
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

    gl::Renderer renderer;
    gl::GeometryPass* geometryPass = nullptr;
    gl::SkyboxPass* skyboxPass = nullptr;
    gl::PresentPass* presentPass = nullptr;

    gfx::MeshHandle sphereHandle;
    gfx::TextureCubeHandle skyboxHandle;

    gfx::MaterialHandle sphereMaterial;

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
        { "Lumenika - environment pass", 1000, 700, 4, 5 },

        // onInit
        [&] {
            scene.emplace();

            scene->sphereHandle = scene->meshCache.create(gfx::Primitive::uvSphere());

            scene->renderResources.emplace(gl::RenderResources{ scene->meshCache,
                                                                scene->materialCache,
                                                                scene->shaderCache,
                                                                scene->textureCache,
                                                                scene->textureCubeCache,
                                                                scene->samplerCache });

            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseColor = { 0.02f, 0.02f, 0.02f };
                desc.specularColor = { 0.95f, 0.95f, 0.95f };
                desc.shininess = 128.0f;
                desc.hasEnvMap = true;
                scene->sphereMaterial = desc.build(*scene->renderResources);
            }

            static constexpr const char* FJORDS_FACE_NAMES[6] = { "right.jpg",  "left.jpg",  "top.jpg",
                                                                  "bottom.jpg", "front.jpg", "back.jpg" };
            scene->skyboxHandle =
                scene->textureCubeCache.add(smp::loadEmbeddedTextureCube("skyboxes/fjords", true, FJORDS_FACE_NAMES));

            scene->geometryPass = scene->renderer.createPass<gl::GeometryPass>("Geometry");
            scene->skyboxPass = scene->renderer.createPass<gl::SkyboxPass>("Skybox");
            scene->presentPass = scene->renderer.createPass<gl::PresentPass>("Present");

            scene->geometryPass->setOutputSize(scene->textureCache, 1000, 700);

            const bool rendererReady = scene->renderer.initialize(*scene->renderResources);

            scene->geometryPass->setClearColor(true, 0.1f, 0.1f, 0.1f, 1.0f);
            scene->geometryPass->setClearDepth(true, 1.0f);

            scene->skyboxPass->setTargetTextures(
                scene->geometryPass->colorOutput(), scene->geometryPass->depthOutput());
            scene->skyboxPass->setCubeMap(scene->skyboxHandle);

            scene->presentPass->setInput(scene->geometryPass->colorOutput());
            scene->presentPass->setTonemapEnabled(true);
            scene->presentPass->setGammaEnabled(true);

            scene->orbitCamera.distance = 5.0f;
            scene->orbitCamera.elevation = 0.4f;

            scene->ready = rendererReady && scene->sphereHandle.isValid() && scene->skyboxHandle.isValid() &&
                           scene->sphereMaterial.isValid() && scene->geometryPass != nullptr &&
                           scene->skyboxPass != nullptr && scene->presentPass != nullptr &&
                           scene->geometryPass->colorOutput().isValid();

            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: environmentPass::main(): initialization incomplete, rendering "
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

            if ((scene->geometryPass->outputWidth() != safeW || scene->geometryPass->outputHeight() != safeH) &&
                (scene->lastAttemptedW != safeW || scene->lastAttemptedH != safeH))
            {
                scene->lastAttemptedW = safeW;
                scene->lastAttemptedH = safeH;
                scene->geometryPass->setOutputSize(scene->textureCache, safeW, safeH);
                scene->skyboxPass->setTargetTextures(
                    scene->geometryPass->colorOutput(), scene->geometryPass->depthOutput());
                scene->presentPass->setInput(scene->geometryPass->colorOutput());
            }

            if (!scene->geometryPass->colorOutput().isValid())
            {
                return;
            }

            const auto& funcs = gl::Context::current().functions();
            funcs.glViewport(0, 0, safeW, safeH);

            gl::FrameData frame;
            frame.camera = scene->orbitCamera.toGpuData(
                0.785f, static_cast<float>(safeW) / static_cast<float>(safeH), 0.1f, 500.0f);

            scene::AmbientLight ambient;
            ambient.color[0] = ambient.color[1] = ambient.color[2] = 1.0f;
            ambient.intensity = AMBIENT_INTENSITY;
            frame.ambientLight = ambient.toGpuData();

            scene::DirectionalLight dirLight;
            dirLight.direction[0] = LIGHT_DIR[0];
            dirLight.direction[1] = LIGHT_DIR[1];
            dirLight.direction[2] = LIGHT_DIR[2];
            dirLight.color[0] = dirLight.color[1] = dirLight.color[2] = 1.0f;
            dirLight.intensity = LIGHT_INTENSITY;
            frame.directionalLight = dirLight.toGpuData();

            frame.hasEnvMap = true;
            frame.envMap = scene->skyboxHandle;

            scene->geometryPass->clearQueue();

            scene->time += scene->clock.tick();

            gfx::RenderCommand sphereCmd;
            sphereCmd.mesh = scene->sphereHandle;
            sphereCmd.material = scene->sphereMaterial;
            math::mat4Translate(sphereCmd.transform, 0.0f, 0.0f, 0.0f);
            scene->geometryPass->submit(sphereCmd);

            scene->renderer.setFrameData(frame);
            scene->renderer.render();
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
