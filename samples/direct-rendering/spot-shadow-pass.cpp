#include "app/App.h"
#include "app/Clock.h"
#include "app/ObjLoader.h"
#include "app/TextureLoader.h"

#include <lumenika/Lumenika.h>

#include <embedded_objects.h>

#include <array>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <optional>
#include <string_view>

namespace gl = lmnk::gl;
namespace gfx = lmnk::gfx;
namespace scene = lmnk::scene;
namespace math = lmnk::math;
namespace smp = lmnk::samples;

namespace
{
    constexpr int SPOT_COUNT = 3;

    constexpr float ROCK_Y = 5.10f;
    constexpr float ROCK_SCALE = 0.52f;

    constexpr int SHADOW_RESOLUTION = 1024;
    constexpr float SPOT_ORBIT_RADIUS = 5.5f;
    constexpr float SPOT_HEIGHT = 9.5f;
    constexpr float SPOT_ORBIT_SPEED = 0.22f;
    constexpr float SPOT_INNER_ANGLE = 0.35f;
    constexpr float SPOT_OUTER_ANGLE = 0.62f;
    constexpr float SPOT_FAR = 30.0f;
    constexpr float SPOT_RADIUS = 24.0f;
    constexpr float SPOT_INTENSITY = 2.8f;
    constexpr float MARKER_SCALE = 0.36f;

    constexpr float SPOT_COLORS[SPOT_COUNT][3] = { { 1.0f, 0.30f, 0.30f },
                                                   { 0.30f, 1.0f, 0.30f },
                                                   { 0.30f, 0.55f, 1.0f } };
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
    gl::SpotShadowPass* shadowPass = nullptr;
    gl::GeometryPass* geometryPass = nullptr;
    gl::GridPass* gridPass = nullptr;
    gl::AxesPass* axesPass = nullptr;
    gl::PresentPass* presentPass = nullptr;

    gfx::MeshHandle rockHandle;
    gfx::MeshHandle markerSphereHandle;

    gfx::Texture2DHandle rockDiffuseHandle;
    gfx::Texture2DHandle terrainDiffuseHandle;

    gfx::MaterialHandle rockMaterial;
    gfx::MaterialHandle floorMaterial;
    std::array<gfx::MaterialHandle, SPOT_COUNT> markerMaterials{};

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
        { "Lumenika - spot shadow pass", 1280, 720, 4, 5 },

        // onInit
        [&] {
            scene.emplace();

            const auto* objRes = smp::models::find("obj/rock/rock.obj");
            if (objRes)
            {
                const std::string_view objText = objRes->str();
                if (const auto meshData = smp::ObjLoader::fromSource(objText))
                {
                    scene->rockHandle = scene->meshCache.create(*meshData);
                }
            }
            if (!scene->rockHandle.isValid())
            {
                std::fprintf(stderr, "[lumenika::samples] WARNING: spotShadowPass::main(): rock.obj load failed\n");
            }

            scene->markerSphereHandle = scene->meshCache.create(gfx::Primitive::uvSphere());

            scene->rockDiffuseHandle =
                scene->textureCache.add(smp::loadEmbeddedTexture("obj/rock/rock.png", true, true));
            scene->terrainDiffuseHandle = scene->textureCache.add(
                smp::loadEmbeddedTexture("rocky_terrain_1k/rocky_terrain_diff_1k.jpg", true, true));

            scene->renderResources.emplace(gl::RenderResources{ scene->meshCache,
                                                                scene->materialCache,
                                                                scene->shaderCache,
                                                                scene->textureCache,
                                                                scene->textureCubeCache,
                                                                scene->samplerCache });

            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseColor = { 0.75f, 0.75f, 0.75f };
                desc.specularColor = { 0.25f, 0.25f, 0.25f };
                desc.shininess = 16.0f;
                desc.diffuseMap = scene->rockDiffuseHandle;
                desc.hasPunctualLights = true;
                desc.hasPunctualShadows = true;
                scene->rockMaterial = desc.build(*scene->renderResources);
            }
            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseColor = { 0.35f, 0.35f, 0.35f };
                desc.specularColor = { 0.03f, 0.03f, 0.03f };
                desc.shininess = 3.0f;
                desc.diffuseMap = scene->terrainDiffuseHandle;
                desc.hasPunctualLights = true;
                desc.hasPunctualShadows = true;
                scene->floorMaterial = desc.build(*scene->renderResources);
                if (gl::Material* mat = scene->materialCache.get(scene->floorMaterial))
                {
                    gfx::RenderState state = mat->renderState();
                    state.cullFace = false;
                    mat->setRenderState(state);
                }
            }

            for (int i = 0; i < SPOT_COUNT; ++i)
            {
                gl::UnlitMaterial desc;
                desc.color = { SPOT_COLORS[i][0] * 1.2f, SPOT_COLORS[i][1] * 1.2f, SPOT_COLORS[i][2] * 1.2f };
                scene->markerMaterials[static_cast<std::size_t>(i)] =
                    desc.build(scene->shaderCache, scene->materialCache);
            }

            scene->shadowPass = scene->renderer.createPass<gl::SpotShadowPass>("Shadow");
            scene->geometryPass = scene->renderer.createPass<gl::GeometryPass>("Geometry");
            scene->gridPass = scene->renderer.createPass<gl::GridPass>("Grid");
            scene->axesPass = scene->renderer.createPass<gl::AxesPass>("Axes");
            scene->presentPass = scene->renderer.createPass<gl::PresentPass>("Present");

            scene->shadowPass->setResolution(scene->textureCache, SHADOW_RESOLUTION, SHADOW_RESOLUTION);

            const bool rendererReady = scene->renderer.initialize(*scene->renderResources);

            scene->geometryPass->setOutputSize(scene->textureCache, 1280, 720);
            scene->geometryPass->setClearColor(true, 0.02f, 0.02f, 0.04f, 1.0f);
            scene->geometryPass->setClearDepth(true, 1.0f);

            scene->gridPass->setTargetTextures(scene->geometryPass->colorOutput(), scene->geometryPass->depthOutput());
            scene->gridPass->setGridSize(1.0f);
            scene->gridPass->setFadeDistance(90.0f);
            scene->axesPass->setTargetTextures(scene->geometryPass->colorOutput(), scene->geometryPass->depthOutput());
            scene->axesPass->setAxisLength(500.0f);
            scene->axesPass->setFadeDistance(90.0f);

            scene->presentPass->setInput(scene->geometryPass->colorOutput());
            scene->presentPass->setTonemapEnabled(true);
            scene->presentPass->setGammaEnabled(true);

            scene->orbitCamera.distance = 22.0f;
            scene->orbitCamera.elevation = 0.60f;
            scene->orbitCamera.target[1] = 0.45f;

            const auto textureLoaded = [&](gfx::Texture2DHandle h) {
                const gl::Texture2D* tex = scene->textureCache.get(h);
                return tex != nullptr && tex->isValid();
            };

            scene->ready = rendererReady && scene->rockHandle.isValid() && scene->markerSphereHandle.isValid() &&
                           textureLoaded(scene->rockDiffuseHandle) && textureLoaded(scene->terrainDiffuseHandle) &&
                           scene->rockMaterial.isValid() && scene->floorMaterial.isValid() &&
                           scene->markerMaterials[0].isValid() && scene->markerMaterials[1].isValid() &&
                           scene->markerMaterials[2].isValid() && scene->shadowPass != nullptr &&
                           scene->geometryPass != nullptr && scene->gridPass != nullptr && scene->axesPass != nullptr &&
                           scene->presentPass != nullptr && scene->geometryPass->colorOutput().isValid();

            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: spotShadowPass::main(): initialization incomplete, "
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
                scene->gridPass->setTargetTextures(
                    scene->geometryPass->colorOutput(), scene->geometryPass->depthOutput());
                scene->axesPass->setTargetTextures(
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
            frame.camera =
                scene->orbitCamera.toGpuData(0.9f, static_cast<float>(safeW) / static_cast<float>(safeH), 0.1f, 500.0f);

            scene::AmbientLight ambient;
            ambient.color[0] = ambient.color[1] = ambient.color[2] = 1.0f;
            ambient.intensity = 0.10f;
            frame.ambientLight = ambient.toGpuData();

            scene->geometryPass->clearQueue();

            scene->time += scene->clock.tick();

            std::array<scene::SpotLight, SPOT_COUNT> spots;
            const float spotAngleStep = (2.0f * std::numbers::pi_v<float>) / static_cast<float>(SPOT_COUNT);
            for (int i = 0; i < SPOT_COUNT; ++i)
            {
                const float a = scene->time * SPOT_ORBIT_SPEED + static_cast<float>(i) * spotAngleStep;
                const float px = std::cos(a) * SPOT_ORBIT_RADIUS;
                const float pz = std::sin(a) * SPOT_ORBIT_RADIUS;
                const float py = SPOT_HEIGHT;

                const float dx = -px;
                const float dy = ROCK_Y - py;
                const float dz = -pz;

                spots[static_cast<std::size_t>(i)] = scene::SpotLight::create(
                    px,
                    py,
                    pz,
                    dx,
                    dy,
                    dz,
                    SPOT_COLORS[i][0],
                    SPOT_COLORS[i][1],
                    SPOT_COLORS[i][2],
                    SPOT_INTENSITY,
                    SPOT_INNER_ANGLE,
                    SPOT_OUTER_ANGLE,
                    SPOT_RADIUS,
                    SPOT_FAR);

                scene->shadowPass->addLight(spots[static_cast<std::size_t>(i)]);
                frame.lights.push_back(spots[static_cast<std::size_t>(i)].toGpuData());

                gfx::RenderCommand markerCmd;
                markerCmd.mesh = scene->markerSphereHandle;
                markerCmd.material = scene->markerMaterials[static_cast<std::size_t>(i)];
                {
                    math::Mat4 s;
                    math::Mat4 t;
                    math::mat4Scale(s, MARKER_SCALE, MARKER_SCALE, MARKER_SCALE);
                    math::mat4Translate(t, px, py, pz);
                    math::mat4Mul(markerCmd.transform, t, s);
                }
                scene->geometryPass->submit(markerCmd);
            }

            gfx::RenderCommand floorCmd;
            floorCmd.mesh = scene->rockHandle;
            floorCmd.material = scene->floorMaterial;
            {
                math::Mat4 s;
                math::Mat4 t;
                math::mat4Scale(s, 8.5f, 2.4f, 8.5f);
                math::mat4Translate(t, 0.0f, -2.15f, 0.0f);
                math::mat4Mul(floorCmd.transform, t, s);
            }
            scene->geometryPass->submit(floorCmd);

            gfx::RenderCommand rockCmd;
            rockCmd.mesh = scene->rockHandle;
            rockCmd.material = scene->rockMaterial;
            {
                math::Mat4 s;
                math::Mat4 t;
                math::mat4Scale(s, ROCK_SCALE, ROCK_SCALE, ROCK_SCALE);
                math::mat4Translate(t, 0.0f, ROCK_Y, 0.0f);
                math::mat4Mul(rockCmd.transform, t, s);
            }
            scene->geometryPass->submit(rockCmd);
            scene->shadowPass->submit(rockCmd);

            frame.spotShadowCount = SPOT_COUNT;
            for (int i = 0; i < SPOT_COUNT; ++i)
            {
                frame.spotShadowMaps[static_cast<std::size_t>(i)] = scene->shadowPass->depthOutput(i);
                frame.spotLightSpaceMatrices[static_cast<std::size_t>(i)] = scene->shadowPass->lightSpaceMatrix(i);
            }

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
