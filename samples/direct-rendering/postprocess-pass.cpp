#include "app/App.h"
#include "app/Clock.h"

#include <lumenika/Lumenika.h>

#include <cstdio>
#include <optional>
#include <string>

namespace gl = lmnk::gl;
namespace gfx = lmnk::gfx;
namespace scene = lmnk::scene;
namespace math = lmnk::math;
namespace smp = lmnk::samples;

namespace
{
    constexpr const char* NEUTRAL_FRAG = R"glsl(
        #version 450 core

        in vec2 vTexCoord;
        out vec4 fragColor;

        uniform sampler2D uColorInput;

        void main()
        {
            vec3 color = texture(uColorInput, vTexCoord).rgb;
            color = pow(color, vec3(1.0 / 2.2));
            fragColor = vec4(color, 1.0);
        }
    )glsl";

    constexpr const char* MONO_SCANLINES_FRAG = R"glsl(
        #version 450 core

        in vec2 vTexCoord;
        out vec4 fragColor;

        uniform sampler2D uColorInput;
        uniform float uTime;

        void main()
        {
            vec3 col = texture(uColorInput, vTexCoord).rgb;
            float luma = dot(col, vec3(0.2126, 0.7152, 0.0722));
            float scan = 0.95 + 0.05 * sin((vTexCoord.y + uTime * 0.3) * 900.0);
            vec3 gray = vec3(luma) * scan;
            fragColor = vec4(gray, 1.0);
        }
    )glsl";

    constexpr const char* CHROMATIC_GRAIN_FRAG = R"glsl(
        #version 450 core

        in vec2 vTexCoord;
        out vec4 fragColor;

        uniform sampler2D uColorInput;
        uniform float uTime;

        float rand(vec2 p)
        {
            return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453);
        }

        void main()
        {
            vec2 c = vTexCoord - 0.5;
            float d = length(c);
            vec2 dir = normalize(c + vec2(0.0001));
            float ca = 0.007 * d * d;

            float r = texture(uColorInput, vTexCoord + dir * ca).r;
            float g = texture(uColorInput, vTexCoord).g;
            float b = texture(uColorInput, vTexCoord - dir * ca).b;
            vec3 color = vec3(r, g, b);

            float vignette = 1.0 - dot(c, c) * 2.8;
            color *= clamp(vignette, 0.0, 1.0);

            float grain = rand(vTexCoord + fract(uTime * 0.11)) * 0.06 - 0.03;
            color = clamp(color + grain, 0.0, 1.0);

            fragColor = vec4(color, 1.0);
        }
    )glsl";

    std::string effectSource(int index)
    {
        switch (index)
        {
            case 1:
                return MONO_SCANLINES_FRAG;
            case 2:
                return CHROMATIC_GRAIN_FRAG;
            default:
                return NEUTRAL_FRAG;
        }
    }

    const char* effectName(int index)
    {
        switch (index)
        {
            case 1:
                return "Mono Scanlines";
            case 2:
                return "Chromatic + Grain";
            default:
                return "Neutral";
        }
    }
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
    gl::PostProcessPass* postPass = nullptr;
    gl::PresentPass* presentPass = nullptr;

    gfx::MeshHandle cubeHandle;
    gfx::MeshHandle sphereHandle;
    gfx::MeshHandle planeHandle;

    gfx::MaterialHandle cubeMaterial;
    gfx::MaterialHandle sphereMaterial;
    gfx::MaterialHandle planeMaterial;

    scene::OrbitCamera orbitCamera;

    int effectIndex = 0;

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
        { "Lumenika - postprocess pass (left click to cycle)", 1000, 700, 4, 5 },

        // onInit
        [&] {
            scene.emplace();

            scene->cubeHandle = scene->meshCache.create(gfx::Primitive::cube());
            scene->sphereHandle = scene->meshCache.create(gfx::Primitive::uvSphere());
            scene->planeHandle = scene->meshCache.create(gfx::Primitive::plane());

            scene->renderResources.emplace(gl::RenderResources{ scene->meshCache,
                                                                scene->materialCache,
                                                                scene->shaderCache,
                                                                scene->textureCache,
                                                                scene->textureCubeCache,
                                                                scene->samplerCache });

            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseColor = { 0.95f, 0.90f, 0.20f };
                desc.specularColor = { 0.35f, 0.35f, 0.35f };
                desc.shininess = 24.0f;
                scene->cubeMaterial = desc.build(*scene->renderResources);
            }
            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseColor = { 0.20f, 0.65f, 0.95f };
                desc.specularColor = { 0.35f, 0.35f, 0.35f };
                desc.shininess = 64.0f;
                scene->sphereMaterial = desc.build(*scene->renderResources);
            }
            {
                gl::BlinnPhongMaterial desc;
                desc.diffuseColor = { 0.28f, 0.30f, 0.34f };
                desc.specularColor = { 0.10f, 0.10f, 0.10f };
                desc.shininess = 8.0f;
                scene->planeMaterial = desc.build(*scene->renderResources);
                if (gl::Material* mat = scene->materialCache.get(scene->planeMaterial))
                {
                    gfx::RenderState state = mat->renderState();
                    state.cullFace = false;
                    mat->setRenderState(state);
                }
            }

            scene->geometryPass = scene->renderer.createPass<gl::GeometryPass>("Geometry");
            scene->postPass = scene->renderer.createPass<gl::PostProcessPass>("PostFX");
            scene->presentPass = scene->renderer.createPass<gl::PresentPass>("Present");
            const bool rendererReady = scene->renderer.initialize(*scene->renderResources);

            scene->geometryPass->setOutputSize(scene->textureCache, 1000, 700);
            scene->geometryPass->setClearColor(true, 0.10f, 0.11f, 0.14f, 1.0f);
            scene->geometryPass->setClearDepth(true, 1.0f);

            scene->postPass->setInput(scene->geometryPass->colorOutput());
            scene->postPass->setOutputSize(scene->textureCache, 1000, 700);
            scene->postPass->setEffectSource(effectSource(scene->effectIndex));

            scene->presentPass->setInput(scene->postPass->colorOutput());
            scene->presentPass->setTonemapEnabled(false);
            scene->presentPass->setGammaEnabled(false);

            scene->orbitCamera.distance = 6.0f;
            scene->orbitCamera.elevation = 0.45f;

            scene->ready = rendererReady && scene->cubeHandle.isValid() && scene->sphereHandle.isValid() &&
                           scene->planeHandle.isValid() && scene->cubeMaterial.isValid() &&
                           scene->sphereMaterial.isValid() && scene->planeMaterial.isValid() &&
                           scene->geometryPass != nullptr && scene->postPass != nullptr &&
                           scene->presentPass != nullptr && scene->geometryPass->colorOutput().isValid() &&
                           scene->postPass->colorOutput().isValid();

            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: postprocessPass::main(): initialization incomplete, rendering "
                    "disabled\n");
            }
            else
            {
                std::fprintf(stdout, "[postprocess-pass] Effect: %s\n", effectName(scene->effectIndex));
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
                scene->postPass->setInput(scene->geometryPass->colorOutput());
                scene->postPass->setOutputSize(scene->textureCache, safeW, safeH);
                scene->presentPass->setInput(scene->postPass->colorOutput());
            }

            if (!scene->geometryPass->colorOutput().isValid() || !scene->postPass->colorOutput().isValid())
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
            ambient.intensity = 0.10f;
            frame.ambientLight = ambient.toGpuData();

            scene::DirectionalLight dirLight;
            dirLight.direction[0] = -0.4f;
            dirLight.direction[1] = -0.8f;
            dirLight.direction[2] = -0.2f;
            dirLight.color[0] = dirLight.color[1] = dirLight.color[2] = 1.0f;
            dirLight.intensity = 1.0f;
            frame.directionalLight = dirLight.toGpuData();

            scene->geometryPass->clearQueue();

            const float dt = scene->clock.tick();
            scene->angle += 0.8f * dt;
            scene->postPass->setUniformFloat("uTime", scene->clock.elapsed());

            gfx::RenderCommand cubeCmd;
            cubeCmd.mesh = scene->cubeHandle;
            cubeCmd.material = scene->cubeMaterial;
            {
                math::Mat4 r;
                math::Mat4 t;
                math::mat4RotateY(r, scene->angle);
                math::mat4Translate(t, -1.5f, 0.5f, 0.0f);
                math::mat4Mul(cubeCmd.transform, t, r);
            }
            scene->geometryPass->submit(cubeCmd);

            gfx::RenderCommand sphereCmd;
            sphereCmd.mesh = scene->sphereHandle;
            sphereCmd.material = scene->sphereMaterial;
            math::mat4Translate(sphereCmd.transform, 1.5f, 0.5f, 0.0f);
            scene->geometryPass->submit(sphereCmd);

            gfx::RenderCommand planeCmd;
            planeCmd.mesh = scene->planeHandle;
            planeCmd.material = scene->planeMaterial;
            {
                math::Mat4 s;
                math::Mat4 t;
                math::mat4Scale(s, 8.0f, 1.0f, 8.0f);
                math::mat4Translate(t, 0.0f, -1.15f, 0.0f);
                math::mat4Mul(planeCmd.transform, t, s);
            }
            scene->geometryPass->submit(planeCmd);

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
            if (button == 1 && pressed)
            {
                scene->effectIndex = (scene->effectIndex + 1) % 3;
                scene->postPass->setEffectSource(effectSource(scene->effectIndex));
                std::fprintf(stdout, "[postprocess-pass] Effect: %s\n", effectName(scene->effectIndex));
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
