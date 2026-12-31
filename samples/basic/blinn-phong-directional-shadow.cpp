#include "app/App.h"
#include "app/Clock.h"

#include <lumenika/Lumenika.h>

#include <cstdio>
#include <cstring>
#include <optional>

namespace gl = lmnk::gl;
namespace gfx = lmnk::gfx;
namespace scene = lmnk::scene;
namespace math = lmnk::math;
namespace smp = lmnk::samples;

namespace
{
    constexpr int SHADOW_RESOLUTION = 2048;
    constexpr float SCENE_RADIUS = 6.0f;
    constexpr float SHADOW_NEAR = 1.0f;
    constexpr float SHADOW_FAR = 25.0f;
    constexpr float LIGHT_DIR[3] = { -0.7f, -0.5f, -0.2f };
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
    gl::DirectionalShadowPass* shadowPass = nullptr;
    gl::GeometryPass* geometryPass = nullptr;
    gl::PresentPass* presentPass = nullptr;

    gfx::MeshHandle cubeHandle;
    gfx::MeshHandle planeHandle;
    gfx::MaterialHandle cubeMaterial;
    gfx::MaterialHandle planeMaterial;

    scene::OrbitCamera orbitCamera;

    bool middleDown = false;
    bool rightDown = false;
    bool hasMouse = false;
    int lastMouseX = 0;
    int lastMouseY = 0;

    float angle = 0.0f;
    smp::Clock clock;

    int lastAttemptedW = 0;
    int lastAttemptedH = 0;

    bool ready = false;
};

int main()
{
    std::optional<Scene> scene;

    return smp::run(
        { "Lumenika - blinn-phong-directional-shadow", 1024, 768, 4, 5 },

        // onInit
        [&] {
            scene.emplace();

            scene->cubeHandle = scene->meshCache.create(gfx::Primitive::cube());
            scene->planeHandle = scene->meshCache.create(gfx::Primitive::plane());

            scene->renderResources.emplace(gl::RenderResources{ scene->meshCache,
                                                                scene->materialCache,
                                                                scene->shaderCache,
                                                                scene->textureCache,
                                                                scene->textureCubeCache,
                                                                scene->samplerCache });

            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseColor = { 0.95f, 0.55f, 0.25f };
                desc.specularColor = { 1.0f, 1.0f, 1.0f };
                desc.shininess = 64.0f;
                desc.hasDirectionalShadow = true;
                scene->cubeMaterial = desc.build(*scene->renderResources);
            }
            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseColor = { 0.35f, 0.40f, 0.45f };
                desc.specularColor = { 1.0f, 1.0f, 1.0f };
                desc.shininess = 64.0f;
                desc.hasDirectionalShadow = true;
                scene->planeMaterial = desc.build(*scene->renderResources);
                if (gl::Material* mat = scene->materialCache.get(scene->planeMaterial))
                {
                    gfx::RenderState state = mat->renderState();
                    state.cullFace = false;
                    mat->setRenderState(state);
                }
            }

            scene->shadowPass = scene->renderer.createPass<gl::DirectionalShadowPass>("Shadow");
            scene->geometryPass = scene->renderer.createPass<gl::GeometryPass>("Geometry");
            scene->presentPass = scene->renderer.createPass<gl::PresentPass>("Present");

            scene->shadowPass->setResolution(scene->textureCache, SHADOW_RESOLUTION, SHADOW_RESOLUTION);

            const bool rendererReady = scene->renderer.initialize(*scene->renderResources);

            scene->geometryPass->setOutputSize(scene->textureCache, 1024, 768);
            scene->geometryPass->setClearColor(true, 0.08f, 0.10f, 0.14f, 1.0f);
            scene->geometryPass->setClearDepth(true, 1.0f);
            scene->presentPass->setInput(scene->geometryPass->colorOutput());
            scene->presentPass->setTonemapEnabled(true);
            scene->presentPass->setGammaEnabled(true);

            scene->orbitCamera.target[0] = 0.f;
            scene->orbitCamera.target[1] = 0.f;
            scene->orbitCamera.target[2] = 0.f;
            scene->orbitCamera.distance = 7.f;
            scene->orbitCamera.azimuth = -0.9f;
            scene->orbitCamera.elevation = 0.35f;

            scene->ready = rendererReady && scene->cubeHandle.isValid() && scene->planeHandle.isValid() &&
                           scene->cubeMaterial.isValid() && scene->planeMaterial.isValid() &&
                           scene->shadowPass != nullptr && scene->geometryPass != nullptr &&
                           scene->presentPass != nullptr && scene->geometryPass->colorOutput().isValid();

            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: blinnPhongDirectionalShadow::main(): initialization incomplete, "
                    "rendering disabled\n");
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

            gl::FrameData frame;
            frame.camera = scene->orbitCamera.toGpuData(
                0.785f, static_cast<float>(safeW) / static_cast<float>(safeH), 0.1f, 100.f);

            scene::AmbientLight ambient;
            ambient.color[0] = ambient.color[1] = ambient.color[2] = 1.0f;
            ambient.intensity = 0.15f;
            frame.ambientLight = ambient.toGpuData();

            scene::DirectionalLight dirLight;
            dirLight.direction[0] = LIGHT_DIR[0];
            dirLight.direction[1] = LIGHT_DIR[1];
            dirLight.direction[2] = LIGHT_DIR[2];
            dirLight.color[0] = dirLight.color[1] = dirLight.color[2] = 1.0f;
            dirLight.intensity = 1.0f;
            frame.directionalLight = dirLight.toGpuData();

            math::Mat4 lightSpaceMat;
            gl::DirectionalShadowPass::buildLightSpaceMatrix(
                lightSpaceMat.data(), LIGHT_DIR, 0.0f, 0.0f, 0.0f, SCENE_RADIUS, SHADOW_NEAR, SHADOW_FAR);
            scene->shadowPass->setLightSpaceMatrix(lightSpaceMat.data());

            frame.hasDirectionalShadow = true;
            frame.directionalShadowMap = scene->shadowPass->depthOutput();
            std::memcpy(
                frame.directionalLightSpaceMatrix, lightSpaceMat.data(), sizeof(frame.directionalLightSpaceMatrix));

            scene->shadowPass->clearQueue();
            scene->geometryPass->clearQueue();

            const float dt = scene->clock.tick();
            scene->angle += 0.8f * dt;

            gfx::RenderCommand cubeCmd;
            cubeCmd.mesh = scene->cubeHandle;
            cubeCmd.material = scene->cubeMaterial;
            {
                math::Mat4 rot;
                math::Mat4 trans;
                math::mat4RotateY(rot, scene->angle);
                math::mat4Translate(trans, 0.f, 0.5f, 0.f);
                math::mat4Mul(cubeCmd.transform, trans, rot);
            }
            scene->geometryPass->submit(cubeCmd);
            scene->shadowPass->submit(cubeCmd);

            gfx::RenderCommand planeCmd;
            planeCmd.mesh = scene->planeHandle;
            planeCmd.material = scene->planeMaterial;
            {
                math::Mat4 s;
                math::Mat4 t;
                math::mat4Scale(s, 6.0f, 1.0f, 6.0f);
                math::mat4Translate(t, 0.f, -0.001f, 0.f);
                math::mat4Mul(planeCmd.transform, t, s);
            }
            scene->geometryPass->submit(planeCmd);
            scene->shadowPass->submit(planeCmd);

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
