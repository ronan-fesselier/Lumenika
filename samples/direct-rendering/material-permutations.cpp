#include "app/App.h"
#include "app/Clock.h"
#include "app/TextureLoader.h"

#include <lumenika/Lumenika.h>

#include <cmath>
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
    constexpr float LIGHT_DIR[3] = { 0.55f, -1.0f, 0.35f };
    constexpr float LIGHT_INTENSITY = 1.15f;
    constexpr float AMBIENT_INTENSITY = 0.13f;

    constexpr int SHADOW_RESOLUTION = 2048;
    constexpr int POINT_SHADOW_RESOLUTION = 1024;
    constexpr float SHADOW_RADIUS = 12.0f;
    constexpr float SHADOW_NEAR = 1.0f;
    constexpr float SHADOW_FAR = 40.0f;
} // namespace

struct Scene
{
    gl::ShaderCache shaderCache;
    gl::MeshCache meshCache;
    gl::MaterialCache materialCache;
    gl::Texture2DCache textureCache;
    gl::TextureCubeCache textureCubeCache;
    gl::SamplerCache samplerCache;
    std::optional<gl::RenderResources> renderResources;

    gl::Renderer renderer;
    gl::DirectionalShadowPass* shadowPass = nullptr;
    gl::PointShadowPass* pointShadowPass = nullptr;
    gl::GeometryPass* geometryPass = nullptr;
    gl::GridPass* gridPass = nullptr;
    gl::AxesPass* axesPass = nullptr;
    gl::PresentPass* presentPass = nullptr;

    gfx::MeshHandle sphereMesh;
    gfx::MeshHandle cubeMesh;
    gfx::MeshHandle planeMesh;

    // Four Blinn-Phong permutations on the same sphere mesh
    gfx::MaterialHandle matFlat;    // solid color, no maps, no shadow
    gfx::MaterialHandle matDiffuse; // diffuse map only
    gfx::MaterialHandle matNormal;  // diffuse + normal map
    gfx::MaterialHandle matShadow;  // diffuse + normal + shadow

    gfx::MaterialHandle matFloor;  // floor: diffuse + normal + specular + shadow
    gfx::MaterialHandle matCube;   // rotating occluder: diffuse + shadow
    gfx::MaterialHandle markerMat; // Unlit directional-light marker
    gfx::MaterialHandle matOrb;    // Unlit orbiting point-light marker

    gfx::Texture2DHandle toyDiffuse;
    gfx::Texture2DHandle brickDiffuse;
    gfx::Texture2DHandle brickNormal;

    gfx::Texture2DHandle terrainDiffuse;
    gfx::Texture2DHandle terrainNormal;
    gfx::Texture2DHandle terrainRough;

    scene::OrbitCamera orbitCamera;
    smp::Clock clock;
    float time = 0.0f;

    bool middleDown = false;
    bool rightDown = false;
    bool hasMouse = false;
    int lastMouseX = 0;
    int lastMouseY = 0;

    int lastAttemptedW = 0;
    int lastAttemptedH = 0;

    bool ready = false;
};

int main()
{
    std::optional<Scene> scene;

    return smp::run(
        { "Lumenika - material permutations", 1280, 720, 4, 5 },

        // onInit
        [&] {
            scene.emplace();

            scene->sphereMesh = scene->meshCache.create(gfx::Primitive::uvSphere());
            scene->cubeMesh = scene->meshCache.create(gfx::Primitive::cube());
            scene->planeMesh = scene->meshCache.create(gfx::Primitive::plane());

            scene->toyDiffuse =
                scene->textureCache.add(smp::loadEmbeddedTexture("toybox/toy_box_diffuse.png", true, true));
            scene->brickDiffuse =
                scene->textureCache.add(smp::loadEmbeddedTexture("brickwall/brickwall.jpg", true, true));
            scene->brickNormal = scene->textureCache.add(smp::loadEmbeddedTexture("brickwall/brickwall_normal.jpg"));

            scene->terrainDiffuse = scene->textureCache.add(
                smp::loadEmbeddedTexture("rocky_terrain_1k/rocky_terrain_diff_1k.jpg", true, true));
            scene->terrainNormal =
                scene->textureCache.add(smp::loadEmbeddedTexture("rocky_terrain_1k/rocky_terrain_nor_gl_1k.jpg"));
            scene->terrainRough =
                scene->textureCache.add(smp::loadEmbeddedTexture("rocky_terrain_1k/rocky_terrain_rough_1k.jpg"));

            scene->renderResources.emplace(gl::RenderResources{ scene->meshCache,
                                                                scene->materialCache,
                                                                scene->shaderCache,
                                                                scene->textureCache,
                                                                scene->textureCubeCache,
                                                                scene->samplerCache });

            // Sphere 1: flat color, no maps, no shadow
            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseColor = { 0.85f, 0.40f, 0.15f };
                desc.specularColor = { 0.6f, 0.6f, 0.6f };
                desc.shininess = 48.0f;
                desc.hasPunctualLights = true;
                scene->matFlat = desc.build(*scene->renderResources);
            }

            // Sphere 2: diffuse map only
            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseMap = scene->brickDiffuse;
                desc.specularColor = { 0.3f, 0.3f, 0.3f };
                desc.shininess = 24.0f;
                scene->matDiffuse = desc.build(*scene->renderResources);
            }

            // Sphere 3: diffuse + normal map
            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseMap = scene->brickDiffuse;
                desc.normalMap = scene->brickNormal;
                desc.specularColor = { 0.4f, 0.4f, 0.4f };
                desc.shininess = 32.0f;
                scene->matNormal = desc.build(*scene->renderResources);
            }

            // Sphere 4: diffuse + normal + directional shadow
            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseMap = scene->brickDiffuse;
                desc.normalMap = scene->brickNormal;
                desc.specularColor = { 0.4f, 0.4f, 0.4f };
                desc.shininess = 32.0f;
                desc.hasDirectionalShadow = true;
                desc.hasPunctualLights = true;
                desc.hasPunctualShadows = true;
                scene->matShadow = desc.build(*scene->renderResources);
            }

            // Floor: diffuse + normal + specular + shadow
            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseMap = scene->terrainDiffuse;
                desc.normalMap = scene->terrainNormal;
                desc.specularMap = scene->terrainRough;
                desc.specularColor = { 0.25f, 0.25f, 0.25f };
                desc.shininess = 12.0f;
                desc.hasDirectionalShadow = true;
                desc.hasPunctualLights = true;
                desc.hasPunctualShadows = true;
                scene->matFloor = desc.build(*scene->renderResources);
                if (gl::Material* mat = scene->materialCache.get(scene->matFloor))
                {
                    gfx::RenderState state = mat->renderState();
                    state.cullFace = false;
                    mat->setRenderState(state);
                }
            }

            // Rotating occluder cube: casts a shadow on sphere 4 and the floor
            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseMap = scene->toyDiffuse;
                desc.specularColor = { 0.3f, 0.3f, 0.3f };
                desc.shininess = 16.0f;
                desc.hasDirectionalShadow = true;
                desc.hasPunctualLights = true;
                desc.hasPunctualShadows = true;
                scene->matCube = desc.build(*scene->renderResources);
            }

            // Unlit marker at the directional light origin
            {
                gl::UnlitMaterial desc;
                desc.color = { 1.5f, 1.4f, 0.9f };
                scene->markerMat = desc.build(scene->shaderCache, scene->materialCache);
            }

            // Unlit orb visualizing the orbiting point light
            {
                gl::UnlitMaterial desc;
                desc.color = { 2.0f, 0.85f, 0.25f };
                scene->matOrb = desc.build(scene->shaderCache, scene->materialCache);
            }

            scene->pointShadowPass = scene->renderer.createPass<gl::PointShadowPass>("PointShadow");
            scene->shadowPass = scene->renderer.createPass<gl::DirectionalShadowPass>("Shadow");
            scene->geometryPass = scene->renderer.createPass<gl::GeometryPass>("Geometry");
            scene->gridPass = scene->renderer.createPass<gl::GridPass>("Grid");
            scene->axesPass = scene->renderer.createPass<gl::AxesPass>("Axes");
            scene->presentPass = scene->renderer.createPass<gl::PresentPass>("Present");

            scene->shadowPass->setResolution(scene->textureCache, SHADOW_RESOLUTION, SHADOW_RESOLUTION);
            scene->pointShadowPass->setResolution(scene->textureCubeCache, POINT_SHADOW_RESOLUTION);

            const bool rendererReady = scene->renderer.initialize(*scene->renderResources);

            scene->geometryPass->setOutputSize(scene->textureCache, 1280, 720);
            scene->geometryPass->setClearColor(true, 0.08f, 0.09f, 0.12f, 1.0f);
            scene->geometryPass->setClearDepth(true, 1.0f);

            scene->gridPass->setGridSize(1.0f);
            scene->gridPass->setFadeDistance(60.0f);
            scene->axesPass->setAxisLength(300.0f);
            scene->axesPass->setFadeDistance(60.0f);
            scene->gridPass->setTargetTextures(scene->geometryPass->colorOutput(), scene->geometryPass->depthOutput());
            scene->axesPass->setTargetTextures(scene->geometryPass->colorOutput(), scene->geometryPass->depthOutput());

            scene->presentPass->setInput(scene->geometryPass->colorOutput());
            scene->presentPass->setTonemapEnabled(true);
            scene->presentPass->setGammaEnabled(true);

            scene->orbitCamera.distance = 16.0f;
            scene->orbitCamera.elevation = 0.45f;
            scene->orbitCamera.target[1] = 0.5f;

            const auto textureLoaded = [&](gfx::Texture2DHandle h) {
                const gl::Texture2D* tex = scene->textureCache.get(h);
                return tex != nullptr && tex->isValid();
            };

            scene->ready = rendererReady && scene->sphereMesh.isValid() && scene->cubeMesh.isValid() &&
                           scene->planeMesh.isValid() && scene->matFlat.isValid() && scene->matDiffuse.isValid() &&
                           scene->matNormal.isValid() && scene->matShadow.isValid() && scene->matFloor.isValid() &&
                           scene->matCube.isValid() && scene->markerMat.isValid() && scene->matOrb.isValid() &&
                           textureLoaded(scene->terrainDiffuse) && scene->shadowPass != nullptr &&
                           scene->pointShadowPass != nullptr && scene->geometryPass != nullptr &&
                           scene->gridPass != nullptr && scene->axesPass != nullptr && scene->presentPass != nullptr &&
                           scene->geometryPass->colorOutput().isValid();

            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: materialPermutations::main(): initialization incomplete, "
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

            scene->time += scene->clock.tick();

            math::Mat4 lightSpaceMat;
            gl::DirectionalShadowPass::buildLightSpaceMatrix(
                lightSpaceMat.data(), LIGHT_DIR, 0.0f, 0.0f, 0.0f, SHADOW_RADIUS, SHADOW_NEAR, SHADOW_FAR);
            scene->shadowPass->setLightSpaceMatrix(lightSpaceMat.data());

            const float orbAngle = scene->time * 0.65f;
            const float orbX = std::cos(orbAngle) * 3.5f;
            const float orbZ = std::sin(orbAngle) * 3.5f;
            constexpr float orbY = 1.2f;
            const scene::PointLight orb =
                scene::PointLight::create(orbX, orbY, orbZ, 1.0f, 0.55f, 0.12f, 8.5f, 4.5f, 6.0f, 0.05f);
            scene->pointShadowPass->addLight(orb);

            scene->shadowPass->clearQueue();
            scene->geometryPass->clearQueue();

            // Floor
            {
                gfx::RenderCommand cmd;
                cmd.mesh = scene->planeMesh;
                cmd.material = scene->matFloor;
                math::Mat4 s;
                math::Mat4 t;
                math::mat4Scale(s, 16.0f, 1.0f, 10.0f);
                math::mat4Translate(t, 0.0f, -1.0f, 0.0f);
                math::mat4Mul(cmd.transform, t, s);
                scene->geometryPass->submit(cmd);
            }

            // Rotating occluder cube
            {
                gfx::RenderCommand cmd;
                cmd.mesh = scene->cubeMesh;
                cmd.material = scene->matCube;
                math::Mat4 r;
                math::Mat4 t;
                math::mat4RotateY(r, scene->time * 0.9f);
                math::mat4Translate(t, 4.5f, 2.2f, 0.0f);
                math::mat4Mul(cmd.transform, t, r);
                scene->geometryPass->submit(cmd);
                scene->shadowPass->submit(cmd);
                scene->pointShadowPass->submit(cmd);
            }

            constexpr float SPHERE_X[4] = { -4.5f, -1.5f, 1.5f, 4.5f };
            const gfx::MaterialHandle sphereMats[4] = {
                scene->matFlat, scene->matDiffuse, scene->matNormal, scene->matShadow
            };

            for (int i = 0; i < 4; ++i)
            {
                gfx::RenderCommand cmd;
                cmd.mesh = scene->sphereMesh;
                cmd.material = sphereMats[i];
                math::mat4Translate(cmd.transform, SPHERE_X[i], 0.0f, 0.0f);
                scene->geometryPass->submit(cmd);
                scene->shadowPass->submit(cmd);
                scene->pointShadowPass->submit(cmd);
            }

            // Orb marker (orbiting point light)
            {
                gfx::RenderCommand cmd;
                cmd.mesh = scene->sphereMesh;
                cmd.material = scene->matOrb;
                math::Mat4 s;
                math::Mat4 t;
                math::mat4Scale(s, 0.18f, 0.18f, 0.18f);
                math::mat4Translate(t, orbX, orbY, orbZ);
                math::mat4Mul(cmd.transform, t, s);
                scene->geometryPass->submit(cmd);
            }

            // Unlit marker at approximate directional light origin
            {
                gfx::RenderCommand cmd;
                cmd.mesh = scene->sphereMesh;
                cmd.material = scene->markerMat;
                const float d = SHADOW_RADIUS + SHADOW_NEAR;
                const float mx = -LIGHT_DIR[0] * d;
                const float my = -LIGHT_DIR[1] * d;
                const float mz = -LIGHT_DIR[2] * d;
                math::Mat4 s;
                math::Mat4 t;
                math::mat4Scale(s, 0.18f, 0.18f, 0.18f);
                math::mat4Translate(t, mx, my, mz);
                math::mat4Mul(cmd.transform, t, s);
                scene->geometryPass->submit(cmd);
            }

            gl::FrameData frame;
            frame.camera =
                scene->orbitCamera.toGpuData(0.9f, static_cast<float>(safeW) / static_cast<float>(safeH), 0.1f, 500.0f);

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

            frame.hasDirectionalShadow = true;
            frame.directionalShadowMap = scene->shadowPass->depthOutput();
            std::memcpy(
                frame.directionalLightSpaceMatrix, lightSpaceMat.data(), sizeof(frame.directionalLightSpaceMatrix));

            frame.pointShadowCount = 1;
            frame.pointShadowMaps[0] = scene->pointShadowPass->depthOutput(0);

            frame.lights.clear();
            frame.lights.push_back(orb.toGpuData());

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
