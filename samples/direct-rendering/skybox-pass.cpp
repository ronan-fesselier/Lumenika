#include "app/App.h"
#include "app/Clock.h"
#include "app/TextureCubeLoader.h"
#include "app/TextureLoader.h"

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
    constexpr float LIGHT_DIR[3] = { 0.55f, -1.0f, 0.35f };
    constexpr float LIGHT_INTENSITY = 1.6f;
    constexpr float AMBIENT_INTENSITY = 0.15f;
    constexpr int SHADOW_RESOLUTION = 2048;
    constexpr float SHADOW_SCENE_RADIUS = 12.0f;
    constexpr float SHADOW_NEAR = 1.0f;
    constexpr float SHADOW_FAR = 40.0f;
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
    gl::SkyboxPass* skyboxPass = nullptr;
    gl::GridPass* gridPass = nullptr;
    gl::AxesPass* axesPass = nullptr;
    gl::PresentPass* presentPass = nullptr;

    gfx::MeshHandle cubeHandle;
    gfx::MeshHandle sphereHandle;
    gfx::MeshHandle planeHandle;
    gfx::TextureCubeHandle skyboxHandle;

    gfx::Texture2DHandle brickDiffuse;
    gfx::Texture2DHandle brickNormal;
    gfx::Texture2DHandle rockDiffuse;
    gfx::Texture2DHandle rockNormal;

    gfx::MaterialHandle cubeMaterial;
    gfx::MaterialHandle sphereMaterial;
    gfx::MaterialHandle groundMaterial;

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
        { "Lumenika - skybox pass", 1000, 700, 4, 5 },

        // onInit
        [&] {
            scene.emplace();

            scene->cubeHandle = scene->meshCache.create(gfx::Primitive::cube());
            scene->sphereHandle = scene->meshCache.create(gfx::Primitive::uvSphere());
            scene->planeHandle = scene->meshCache.create(gfx::Primitive::plane());

            scene->brickDiffuse =
                scene->textureCache.add(smp::loadEmbeddedTexture("brickwall/brickwall.jpg", true, true));
            scene->brickNormal = scene->textureCache.add(smp::loadEmbeddedTexture("brickwall/brickwall_normal.jpg"));
            scene->rockDiffuse = scene->textureCache.add(
                smp::loadEmbeddedTexture("rocky_terrain_1k/rocky_terrain_diff_1k.jpg", true, true));
            scene->rockNormal =
                scene->textureCache.add(smp::loadEmbeddedTexture("rocky_terrain_1k/rocky_terrain_nor_gl_1k.jpg"));

            scene->renderResources.emplace(gl::RenderResources{ scene->meshCache,
                                                                scene->materialCache,
                                                                scene->shaderCache,
                                                                scene->textureCache,
                                                                scene->textureCubeCache,
                                                                scene->samplerCache });

            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseMap = scene->brickDiffuse;
                desc.normalMap = scene->brickNormal;
                desc.specularColor = { 0.4f, 0.4f, 0.4f };
                desc.shininess = 32.0f;
                desc.hasDirectionalShadow = true;
                scene->cubeMaterial = desc.build(*scene->renderResources);
            }
            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseMap = scene->brickDiffuse;
                desc.normalMap = scene->brickNormal;
                desc.specularColor = { 0.4f, 0.4f, 0.4f };
                desc.shininess = 32.0f;
                desc.hasDirectionalShadow = true;
                scene->sphereMaterial = desc.build(*scene->renderResources);
            }
            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseMap = scene->rockDiffuse;
                desc.normalMap = scene->rockNormal;
                desc.specularColor = { 0.2f, 0.2f, 0.2f };
                desc.shininess = 12.0f;
                desc.hasDirectionalShadow = true;
                scene->groundMaterial = desc.build(*scene->renderResources);
                if (gl::Material* mat = scene->materialCache.get(scene->groundMaterial))
                {
                    gfx::RenderState state = mat->renderState();
                    state.cullFace = false;
                    mat->setRenderState(state);
                }
            }

            static constexpr const char* FJORDS_FACE_NAMES[6] = { "right.jpg",  "left.jpg",  "top.jpg",
                                                                  "bottom.jpg", "front.jpg", "back.jpg" };
            scene->skyboxHandle =
                scene->textureCubeCache.add(smp::loadEmbeddedTextureCube("skyboxes/fjords", true, FJORDS_FACE_NAMES));

            scene->shadowPass = scene->renderer.createPass<gl::DirectionalShadowPass>("Shadow");
            scene->geometryPass = scene->renderer.createPass<gl::GeometryPass>("Geometry");
            scene->skyboxPass = scene->renderer.createPass<gl::SkyboxPass>("Skybox");
            scene->gridPass = scene->renderer.createPass<gl::GridPass>("Grid");
            scene->axesPass = scene->renderer.createPass<gl::AxesPass>("Axes");
            scene->presentPass = scene->renderer.createPass<gl::PresentPass>("Present");

            scene->shadowPass->setResolution(scene->textureCache, SHADOW_RESOLUTION, SHADOW_RESOLUTION);
            scene->geometryPass->setOutputSize(scene->textureCache, 1000, 700);

            const bool rendererReady = scene->renderer.initialize(*scene->renderResources);

            scene->geometryPass->setClearColor(true, 0.1f, 0.1f, 0.1f, 1.0f);
            scene->geometryPass->setClearDepth(true, 1.0f);

            scene->skyboxPass->setTargetTextures(
                scene->geometryPass->colorOutput(), scene->geometryPass->depthOutput());
            scene->skyboxPass->setCubeMap(scene->skyboxHandle);

            scene->gridPass->setTargetTextures(scene->geometryPass->colorOutput(), scene->geometryPass->depthOutput());
            scene->gridPass->setGridSize(1.0f);
            scene->gridPass->setFadeDistance(60.0f);

            scene->axesPass->setTargetTextures(scene->geometryPass->colorOutput(), scene->geometryPass->depthOutput());
            scene->axesPass->setAxisLength(1000.0f);
            scene->axesPass->setFadeDistance(60.0f);

            scene->presentPass->setInput(scene->geometryPass->colorOutput());
            scene->presentPass->setTonemapEnabled(true);
            scene->presentPass->setGammaEnabled(true);

            scene->orbitCamera.distance = 5.0f;
            scene->orbitCamera.elevation = 0.4f;

            const auto textureLoaded = [&](gfx::Texture2DHandle h) {
                const gl::Texture2D* tex = scene->textureCache.get(h);
                return tex != nullptr && tex->isValid();
            };

            scene->ready =
                rendererReady && scene->cubeHandle.isValid() && scene->sphereHandle.isValid() &&
                scene->planeHandle.isValid() && scene->skyboxHandle.isValid() && textureLoaded(scene->brickDiffuse) &&
                textureLoaded(scene->brickNormal) && textureLoaded(scene->rockDiffuse) &&
                textureLoaded(scene->rockNormal) && scene->cubeMaterial.isValid() && scene->sphereMaterial.isValid() &&
                scene->groundMaterial.isValid() && scene->shadowPass != nullptr && scene->geometryPass != nullptr &&
                scene->skyboxPass != nullptr && scene->gridPass != nullptr && scene->axesPass != nullptr &&
                scene->presentPass != nullptr && scene->geometryPass->colorOutput().isValid();

            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: skyboxPass::main(): initialization incomplete, rendering "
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

            math::Mat4 lightSpaceMat;
            gl::DirectionalShadowPass::buildLightSpaceMatrix(
                lightSpaceMat.data(), LIGHT_DIR, 0.0f, 0.0f, 0.0f, SHADOW_SCENE_RADIUS, SHADOW_NEAR, SHADOW_FAR);
            scene->shadowPass->setLightSpaceMatrix(lightSpaceMat.data());

            frame.hasDirectionalShadow = true;
            frame.directionalShadowMap = scene->shadowPass->depthOutput();
            std::memcpy(
                frame.directionalLightSpaceMatrix, lightSpaceMat.data(), sizeof(frame.directionalLightSpaceMatrix));

            scene->shadowPass->clearQueue();
            scene->geometryPass->clearQueue();

            scene->time += scene->clock.tick();

            gfx::RenderCommand cubeCmd;
            cubeCmd.mesh = scene->cubeHandle;
            cubeCmd.material = scene->cubeMaterial;
            {
                math::Mat4 r;
                math::Mat4 t;
                math::mat4RotateY(r, scene->time * 0.3f);
                math::mat4Translate(t, -1.5f, 0.5f, 0.0f);
                math::mat4Mul(cubeCmd.transform, t, r);
            }
            scene->geometryPass->submit(cubeCmd);
            scene->shadowPass->submit(cubeCmd);

            gfx::RenderCommand sphereCmd;
            sphereCmd.mesh = scene->sphereHandle;
            sphereCmd.material = scene->sphereMaterial;
            math::mat4Translate(sphereCmd.transform, 1.5f, 0.5f, 0.0f);
            scene->geometryPass->submit(sphereCmd);
            scene->shadowPass->submit(sphereCmd);

            gfx::RenderCommand planeCmd;
            planeCmd.mesh = scene->planeHandle;
            planeCmd.material = scene->groundMaterial;
            {
                math::Mat4 s;
                math::Mat4 t;
                math::mat4Scale(s, 8.0f, 1.0f, 8.0f);
                math::mat4Translate(t, 0.0f, -1.0f, 0.0f);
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
