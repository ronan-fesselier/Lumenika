#include "app/App.h"
#include "app/Clock.h"
#include "app/ObjLoader.h"
#include "app/TextureLoader.h"

#include <lumenika/Lumenika.h>

#include <embedded_objects.h>

#include <cmath>
#include <cstdio>
#include <optional>
#include <string_view>

namespace gl = lmnk::gl;
namespace gfx = lmnk::gfx;
namespace scene = lmnk::scene;
namespace math = lmnk::math;
namespace smp = lmnk::samples;

namespace
{
    constexpr float ROCK_Y = 1.8f;
    constexpr float ROCK_SCALE = 0.72f;

    constexpr int SHADOW_RESOLUTION = 1024;
    constexpr float POINT_ORBIT_RADIUS = 4.0f;
    constexpr float POINT_HEIGHT = 3.5f;
    constexpr float POINT_ORBIT_SPEED = 0.20f;
    constexpr float POINT_FAR = 20.0f;
    constexpr float POINT_RADIUS = 12.0f;
    constexpr float POINT_INTENSITY = 6.0f;
    constexpr float MARKER_SCALE = 0.22f;

    constexpr float POINT_COLOR[3] = { 1.0f, 0.82f, 0.55f };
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
    gl::PointShadowPass* shadowPass = nullptr;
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
    gfx::MaterialHandle markerMaterial;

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
        { "Lumenika - point shadow pass", 1280, 720, 4, 5 },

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
                std::fprintf(stderr, "[lumenika::samples] WARNING: pointShadowPass::main(): rock.obj load failed\n");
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
            {
                gl::UnlitMaterial desc;
                desc.color = { 1.2f, 1.15f, 1.0f };
                scene->markerMaterial = desc.build(scene->shaderCache, scene->materialCache);
            }

            scene->shadowPass = scene->renderer.createPass<gl::PointShadowPass>("Shadow");
            scene->geometryPass = scene->renderer.createPass<gl::GeometryPass>("Geometry");
            scene->gridPass = scene->renderer.createPass<gl::GridPass>("Grid");
            scene->axesPass = scene->renderer.createPass<gl::AxesPass>("Axes");
            scene->presentPass = scene->renderer.createPass<gl::PresentPass>("Present");

            scene->shadowPass->setResolution(scene->textureCubeCache, SHADOW_RESOLUTION);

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

            scene->orbitCamera.distance = 10.0f;
            scene->orbitCamera.elevation = 0.55f;
            scene->orbitCamera.target[1] = 1.2f;

            const auto textureLoaded = [&](gfx::Texture2DHandle h) {
                const gl::Texture2D* tex = scene->textureCache.get(h);
                return tex != nullptr && tex->isValid();
            };

            scene->ready = rendererReady && scene->rockHandle.isValid() && scene->markerSphereHandle.isValid() &&
                           textureLoaded(scene->rockDiffuseHandle) && textureLoaded(scene->terrainDiffuseHandle) &&
                           scene->rockMaterial.isValid() && scene->floorMaterial.isValid() &&
                           scene->markerMaterial.isValid() && scene->shadowPass != nullptr &&
                           scene->geometryPass != nullptr && scene->gridPass != nullptr && scene->axesPass != nullptr &&
                           scene->presentPass != nullptr && scene->geometryPass->colorOutput().isValid();

            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: pointShadowPass::main(): initialization incomplete, "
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
            ambient.intensity = 0.13f;
            frame.ambientLight = ambient.toGpuData();

            scene->time += scene->clock.tick();

            const float a = scene->time * POINT_ORBIT_SPEED;
            const float px = std::cos(a) * POINT_ORBIT_RADIUS;
            const float pz = std::sin(a) * POINT_ORBIT_RADIUS;
            const float py = POINT_HEIGHT;

            const scene::PointLight point = scene::PointLight::create(
                px, py, pz, POINT_COLOR[0], POINT_COLOR[1], POINT_COLOR[2], POINT_INTENSITY, POINT_RADIUS, POINT_FAR);

            scene->shadowPass->addLight(point);

            frame.lights.clear();
            frame.lights.push_back(point.toGpuData());
            frame.pointShadowCount = 1;
            frame.pointShadowMaps[0] = scene->shadowPass->depthOutput(0);

            scene->geometryPass->clearQueue();

            gfx::RenderCommand markerCmd;
            markerCmd.mesh = scene->markerSphereHandle;
            markerCmd.material = scene->markerMaterial;
            {
                math::Mat4 s;
                math::Mat4 t;
                math::mat4Scale(s, MARKER_SCALE, MARKER_SCALE, MARKER_SCALE);
                math::mat4Translate(t, px, py, pz);
                math::mat4Mul(markerCmd.transform, t, s);
            }
            scene->geometryPass->submit(markerCmd);

            gfx::RenderCommand floorCmd;
            floorCmd.mesh = scene->rockHandle;
            floorCmd.material = scene->floorMaterial;
            {
                math::Mat4 s;
                math::Mat4 t;
                math::mat4Scale(s, 9.0f, 1.0f, 9.0f);
                math::mat4Translate(t, 0.0f, 0.0f, 0.0f);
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
