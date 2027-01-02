#include "app/App.h"
#include "app/Clock.h"
#include "app/TextureCubeLoader.h"
#include "app/TextureLoader.h"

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
    constexpr float LIGHT_DIR[3] = { 0.45f, -1.0f, 0.25f };
    constexpr float LIGHT_INTENSITY = 1.0f;
    constexpr float AMBIENT_INTENSITY = 0.14f;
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

    gfx::MeshHandle sphereHandle;
    gfx::TextureCubeHandle skyboxHandle;

    gfx::Texture2DHandle rusty04Diffuse;
    gfx::Texture2DHandle rusty04Normal;
    gfx::Texture2DHandle rusty04Arm;

    gfx::Texture2DHandle rustyGridDiffuse;
    gfx::Texture2DHandle rustyGridNormal;
    gfx::Texture2DHandle rustyGridArm;

    gfx::MaterialHandle rusty04Material;
    gfx::MaterialHandle rustyGridMaterial;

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
        { "Lumenika - PBR minimal", 1000, 700, 4, 5 },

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

            scene->rusty04Diffuse = scene->textureCache.add(
                smp::loadEmbeddedTexture("rusty_metal_04_1k/rusty_metal_04_diff_1k.jpg", true, true));
            scene->rusty04Normal =
                scene->textureCache.add(smp::loadEmbeddedTexture("rusty_metal_04_1k/rusty_metal_04_nor_gl_1k.jpg"));
            scene->rusty04Arm =
                scene->textureCache.add(smp::loadEmbeddedTexture("rusty_metal_04_1k/rusty_metal_04_arm_1k.jpg"));

            scene->rustyGridDiffuse = scene->textureCache.add(
                smp::loadEmbeddedTexture("rusty_metal_grid_1k/rusty_metal_grid_diff_1k.jpg", true, true));
            scene->rustyGridNormal = scene->textureCache.add(
                smp::loadEmbeddedTexture("rusty_metal_grid_1k/rusty_metal_grid_nor_gl_1k.jpg"));
            scene->rustyGridArm =
                scene->textureCache.add(smp::loadEmbeddedTexture("rusty_metal_grid_1k/rusty_metal_grid_arm_1k.jpg"));

            {
                gl::PbrMaterial desc;
                desc.baseColorMap = scene->rusty04Diffuse;
                desc.normalMap = scene->rusty04Normal;
                desc.armMap = scene->rusty04Arm;
                desc.hasEnvMap = true;
                scene->rusty04Material = desc.build(*scene->renderResources);
            }
            {
                gl::PbrMaterial desc;
                desc.baseColorMap = scene->rustyGridDiffuse;
                desc.normalMap = scene->rustyGridNormal;
                desc.armMap = scene->rustyGridArm;
                desc.hasEnvMap = true;
                scene->rustyGridMaterial = desc.build(*scene->renderResources);
            }

            static constexpr const char* FJORDS_FACE_NAMES[6] = { "right.jpg",  "left.jpg",  "top.jpg",
                                                                  "bottom.jpg", "front.jpg", "back.jpg" };
            scene->skyboxHandle =
                scene->textureCubeCache.add(smp::loadEmbeddedTextureCube("skyboxes/fjords", true, FJORDS_FACE_NAMES));

            scene->path.setSkybox(scene->skyboxHandle);

            if (auto* grid = scene->path.addOverlay<gl::GridPass>("Grid"))
            {
                grid->setGridSize(1.0f);
            }
            if (auto* axes = scene->path.addOverlay<gl::AxesPass>("Axes"))
            {
                axes->setAxisLength(100.0f);
            }

            scene->path.setClearColor(0.07f, 0.08f, 0.11f, 1.0f);
            scene->path.setTonemapEnabled(true);
            scene->path.setGammaEnabled(true);

            const bool pathReady = scene->path.initialize(*scene->renderResources, 1000, 700);

            scene->orbitCamera.distance = 6.0f;
            scene->orbitCamera.elevation = 0.4f;

            scene->ready = pathReady && scene->sphereHandle.isValid() && scene->skyboxHandle.isValid() &&
                           scene->rusty04Material.isValid() && scene->rustyGridMaterial.isValid();

            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: pbrMinimal::main(): initialization incomplete, rendering "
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

            scene->path.geometryPass().clearQueue();

            scene->time += scene->clock.tick();

            gfx::RenderCommand rusty04Cmd;
            rusty04Cmd.mesh = scene->sphereHandle;
            rusty04Cmd.material = scene->rusty04Material;
            math::mat4Translate(rusty04Cmd.transform, -1.6f, 0.0f, 0.0f);
            scene->path.geometryPass().submit(rusty04Cmd);

            gfx::RenderCommand rustyGridCmd;
            rustyGridCmd.mesh = scene->sphereHandle;
            rustyGridCmd.material = scene->rustyGridMaterial;
            math::mat4Translate(rustyGridCmd.transform, 1.6f, 0.0f, 0.0f);
            scene->path.geometryPass().submit(rustyGridCmd);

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
