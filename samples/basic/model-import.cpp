#include "app/App.h"
#include "app/ObjLoader.h"
#include "app/TextureLoader.h"

#include <lumenika/Lumenika.h>

#include <embedded_objects.h>

#include <cstdio>
#include <optional>
#include <string_view>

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

    gfx::MeshHandle meshHandle;
    gfx::Texture2DHandle diffuseHandle;
    gfx::Texture2DHandle normalHandle;
    gfx::Texture2DHandle specularHandle;
    gfx::MaterialHandle materialHandle;

    scene::OrbitCamera orbitCamera;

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
        { "Lumenika - model import", 1280, 720, 4, 5 },

        // onInit
        [&] {
            scene.emplace();

            const auto* objRes = smp::models::find("obj/backpack/backpack.obj");
            if (!objRes)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: modelImportMaterialMaps::main(): embedded object not found: "
                    "obj/backpack/backpack.obj\n");
                return;
            }

            const std::string_view objText = objRes->str();
            const auto meshData = smp::ObjLoader::fromSource(objText);
            if (!meshData)
            {
                std::fprintf(
                    stderr, "[lumenika::samples] WARNING: modelImportMaterialMaps::main(): ObjLoader failed\n");
                return;
            }

            scene->meshHandle = scene->meshCache.create(*meshData);
            if (!scene->meshHandle.isValid())
            {
                std::fprintf(
                    stderr, "[lumenika::samples] WARNING: modelImportMaterialMaps::main(): mesh creation failed\n");
                return;
            }

            if (auto tex = smp::loadEmbeddedTexture("obj/backpack/diffuse.jpg", false, true); tex.isValid())
            {
                scene->diffuseHandle = scene->textureCache.add(std::move(tex));
            }
            if (auto tex = smp::loadEmbeddedTexture("obj/backpack/normal.png", false); tex.isValid())
            {
                scene->normalHandle = scene->textureCache.add(std::move(tex));
            }
            if (auto tex = smp::loadEmbeddedTexture("obj/backpack/specular.jpg", false); tex.isValid())
            {
                scene->specularHandle = scene->textureCache.add(std::move(tex));
            }

            scene->renderResources.emplace(gl::RenderResources{ scene->meshCache,
                                                                scene->materialCache,
                                                                scene->shaderCache,
                                                                scene->textureCache,
                                                                scene->textureCubeCache,
                                                                scene->samplerCache });

            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseColor = { 0.75f, 0.75f, 0.75f };
                desc.specularColor = { 0.35f, 0.35f, 0.35f };
                desc.shininess = 32.0f;
                desc.diffuseMap = scene->diffuseHandle;
                desc.normalMap = scene->normalHandle;
                desc.specularMap = scene->specularHandle;
                scene->materialHandle = desc.build(*scene->renderResources);
            }

            scene->geometryPass = scene->renderer.createPass<gl::GeometryPass>("Geometry");
            scene->presentPass = scene->renderer.createPass<gl::PresentPass>("Present");
            const bool rendererReady = scene->renderer.initialize(*scene->renderResources);

            scene->geometryPass->setOutputSize(scene->textureCache, 1280, 720);
            scene->geometryPass->setClearColor(true, 0.08f, 0.10f, 0.14f, 1.0f);
            scene->geometryPass->setClearDepth(true, 1.0f);
            scene->presentPass->setInput(scene->geometryPass->colorOutput());
            scene->presentPass->setTonemapEnabled(true);
            scene->presentPass->setGammaEnabled(true);

            scene->orbitCamera.target[0] = 0.0f;
            scene->orbitCamera.target[1] = 0.5f;
            scene->orbitCamera.target[2] = 0.0f;
            scene->orbitCamera.distance = 5.5f;
            scene->orbitCamera.azimuth = 0.5f;
            scene->orbitCamera.elevation = 0.35f;

            scene->ready = rendererReady && scene->meshHandle.isValid() && scene->materialHandle.isValid() &&
                           scene->geometryPass != nullptr && scene->presentPass != nullptr &&
                           scene->geometryPass->colorOutput().isValid();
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
            frame.camera =
                scene->orbitCamera.toGpuData(0.9f, static_cast<float>(safeW) / static_cast<float>(safeH), 0.1f, 100.0f);

            scene::AmbientLight ambient;
            ambient.color[0] = ambient.color[1] = ambient.color[2] = 1.0f;
            ambient.intensity = 0.12f;
            frame.ambientLight = ambient.toGpuData();

            scene::DirectionalLight dirLight;
            dirLight.direction[0] = -0.2f;
            dirLight.direction[1] = -0.5f;
            dirLight.direction[2] = -0.8f;
            dirLight.color[0] = dirLight.color[1] = dirLight.color[2] = 1.0f;
            dirLight.intensity = 1.0f;
            frame.directionalLight = dirLight.toGpuData();

            scene->geometryPass->clearQueue();

            gfx::RenderCommand cmd;
            cmd.mesh = scene->meshHandle;
            cmd.material = scene->materialHandle;
            cmd.transform = math::Mat4::identity();
            scene->geometryPass->submit(cmd);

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
