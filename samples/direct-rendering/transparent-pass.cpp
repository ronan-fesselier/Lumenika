#include "app/App.h"
#include "app/Clock.h"

#include <lumenika/Lumenika.h>

#include <cmath>
#include <cstdio>
#include <optional>

namespace gl = lmnk::gl;
namespace gfx = lmnk::gfx;
namespace scene = lmnk::scene;
namespace math = lmnk::math;
namespace smp = lmnk::samples;

static constexpr const char* VERT_SRC = R"glsl(
    #version 450 core

    layout(location = 0) in vec3 aPosition;
    layout(location = 1) in vec3 aNormal;
    layout(location = 2) in vec2 aUV;
    layout(location = 3) in vec4 aTangent;

    out vec3 vFragPosWS;
    out vec3 vNormalWS;

    // binding = gfx::UboBindings::OBJECT_BLOCK
    layout(std140, binding = 8) uniform ObjectBlock {
        mat4 model;
        mat4 normalMatrix; // upper-left 3x3 used, read as mat3(...)
    } object;

    layout(std140, binding = 0) uniform CameraBlock {
        mat4 view;
        mat4 proj;
        mat4 viewProj;
        vec3 position;
        float _pad0;
        vec3 direction;
        float _pad1;
    } camera;

    void main()
    {
        vec4 worldPos = object.model * vec4(aPosition, 1.0);
        gl_Position    = camera.viewProj * worldPos;
        vFragPosWS     = worldPos.xyz;
        vNormalWS      = normalize(mat3(object.normalMatrix) * aNormal);
    }
)glsl";

static constexpr const char* FRAG_SRC = R"glsl(
    #version 450 core

    in vec3 vFragPosWS;
    in vec3 vNormalWS;

    out vec4 fragColor;

    layout(std140, binding = 0) uniform CameraBlock {
        mat4 view;
        mat4 proj;
        mat4 viewProj;
        vec3 position;
        float _pad0;
        vec3 direction;
        float _pad1;
    } camera;

    layout(std140, binding = 1) uniform AmbientBlock {
        vec4 colorIntensity;
    } ambient;

    layout(std140, binding = 2) uniform DirectionalLightBlock {
        vec4 direction;      // w unused
        vec4 colorIntensity;
    } dirLight;

    // binding = gfx::UboBindings::MATERIAL_BLOCK
    layout(std140, binding = 16) uniform MaterialBlock {
        vec4 baseColor_alpha; // rgb = diffuse tint  , a = alpha
        vec4 specColor_shine; // rgb = specular color, w = shininess
    } material;

    void main()
    {
        vec3 N = normalize(vNormalWS);
        vec3 L = normalize(-dirLight.direction.xyz);
        vec3 V = normalize(camera.position - vFragPosWS);
        vec3 H = normalize(L + V);

        float diff = max(dot(N, L), 0.0);
        float spec = pow(max(dot(N, H), 0.0), material.specColor_shine.w);

        vec3 ambientColor = ambient.colorIntensity.rgb * ambient.colorIntensity.a;
        vec3 lightColor   = dirLight.colorIntensity.rgb * dirLight.colorIntensity.a;
        vec3 diffuse      = material.baseColor_alpha.rgb;

        vec3 color = ambientColor * diffuse
                   + diff * lightColor * diffuse
                   + spec * lightColor * material.specColor_shine.rgb;

        fragColor = vec4(color, material.baseColor_alpha.a);
    }
)glsl";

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
    gl::TransparentPass* transparentPass = nullptr;
    gl::PresentPass* presentPass = nullptr;

    gfx::ShaderHandle shaderHandle;

    gfx::MeshHandle cubeHandle;
    gfx::MeshHandle sphereHandle;
    gfx::MeshHandle planeHandle;

    gfx::MaterialHandle cubeMaterial;
    gfx::MaterialHandle sphereMaterial;
    gfx::MaterialHandle planeMaterial;
    gfx::MaterialHandle glassRedMaterial;
    gfx::MaterialHandle glassGreenMaterial;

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

namespace
{
    gfx::MaterialHandle makeMaterial(
        Scene& scene,
        const gfx::RenderState& state,
        float r,
        float g,
        float b,
        float a,
        float specR,
        float specG,
        float specB,
        float shininess)
    {
        gfx::MaterialHandle handle = scene.materialCache.create(scene.shaderHandle, state);
        if (gl::Material* mat = scene.materialCache.get(handle))
        {
            gl::Material::GpuData block;
            block.baseColorAlpha[0] = r;
            block.baseColorAlpha[1] = g;
            block.baseColorAlpha[2] = b;
            block.baseColorAlpha[3] = a;
            block.specColorShine[0] = specR;
            block.specColorShine[1] = specG;
            block.specColorShine[2] = specB;
            block.specColorShine[3] = shininess;
            mat->setMaterialBlock(block);
        }
        return handle;
    }
} // namespace

int main()
{
    std::optional<Scene> scene;

    return smp::run(
        { "Lumenika - transparent pass", 800, 600, 4, 2 },

        // onInit
        [&] {
            scene.emplace();

            scene->shaderHandle = scene->shaderCache.compile(
                { { gl::ShaderProgram::Stage::Vertex, VERT_SRC }, { gl::ShaderProgram::Stage::Fragment, FRAG_SRC } });

            scene->cubeHandle = scene->meshCache.create(gfx::Primitive::cube());
            scene->sphereHandle = scene->meshCache.create(gfx::Primitive::uvSphere());
            scene->planeHandle = scene->meshCache.create(gfx::Primitive::plane());

            scene->cubeMaterial =
                makeMaterial(*scene, gfx::RenderState{}, 0.95f, 0.90f, 0.20f, 1.0f, 0.35f, 0.35f, 0.35f, 24.0f);
            scene->sphereMaterial =
                makeMaterial(*scene, gfx::RenderState{}, 0.20f, 0.65f, 0.95f, 1.0f, 0.35f, 0.35f, 0.35f, 64.0f);

            gfx::RenderState planeState;
            planeState.cullFace = false;
            scene->planeMaterial =
                makeMaterial(*scene, planeState, 0.28f, 0.30f, 0.34f, 1.0f, 0.20f, 0.20f, 0.20f, 8.0f);

            scene->glassRedMaterial = makeMaterial(
                *scene, gfx::RenderState::transparent(), 0.95f, 0.25f, 0.25f, 0.45f, 0.35f, 0.35f, 0.35f, 96.0f);
            scene->glassGreenMaterial = makeMaterial(
                *scene, gfx::RenderState::transparent(), 0.25f, 0.95f, 0.55f, 0.35f, 0.35f, 0.35f, 0.35f, 96.0f);

            scene->renderResources.emplace(gl::RenderResources{ scene->meshCache,
                                                                scene->materialCache,
                                                                scene->shaderCache,
                                                                scene->textureCache,
                                                                scene->textureCubeCache,
                                                                scene->samplerCache });

            scene->geometryPass = scene->renderer.createPass<gl::GeometryPass>("Geometry");
            scene->transparentPass = scene->renderer.createPass<gl::TransparentPass>("Transparent");
            scene->presentPass = scene->renderer.createPass<gl::PresentPass>("Present");
            const bool rendererReady = scene->renderer.initialize(*scene->renderResources);

            scene->geometryPass->setOutputSize(scene->textureCache, 800, 600);
            scene->geometryPass->setClearColor(true, 0.08f, 0.10f, 0.14f, 1.0f);
            scene->geometryPass->setClearDepth(true, 1.0f);

            scene->transparentPass->setTargetTextures(
                scene->geometryPass->colorOutput(), scene->geometryPass->depthOutput());

            scene->presentPass->setInput(scene->geometryPass->colorOutput());
            scene->presentPass->setTonemapEnabled(true);
            scene->presentPass->setGammaEnabled(true);

            scene->orbitCamera.distance = 4.5f;
            scene->orbitCamera.target[1] = 0.25f;

            scene->ready = rendererReady && scene->shaderHandle.isValid() && scene->cubeHandle.isValid() &&
                           scene->sphereHandle.isValid() && scene->planeHandle.isValid() &&
                           scene->cubeMaterial.isValid() && scene->sphereMaterial.isValid() &&
                           scene->planeMaterial.isValid() && scene->glassRedMaterial.isValid() &&
                           scene->glassGreenMaterial.isValid() && scene->geometryPass != nullptr &&
                           scene->transparentPass != nullptr && scene->presentPass != nullptr &&
                           scene->geometryPass->colorOutput().isValid();

            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: transparentPass::main(): initialization incomplete, rendering "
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
                scene->transparentPass->setTargetTextures(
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
                0.785f, static_cast<float>(safeW) / static_cast<float>(safeH), 0.1f, 100.0f);

            scene::AmbientLight ambient;
            ambient.color[0] = ambient.color[1] = ambient.color[2] = 1.0f;
            ambient.intensity = 0.08f;
            frame.ambientLight = ambient.toGpuData();

            scene::DirectionalLight dirLight;
            dirLight.direction[0] = -0.4f;
            dirLight.direction[1] = -0.8f;
            dirLight.direction[2] = -0.2f;
            dirLight.color[0] = dirLight.color[1] = dirLight.color[2] = 1.0f;
            dirLight.intensity = 1.0f;
            frame.directionalLight = dirLight.toGpuData();

            scene->geometryPass->clearQueue();
            scene->transparentPass->clearQueue();

            const float dt = scene->clock.tick();
            scene->angle += 0.8f * dt;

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

            gfx::RenderCommand cubeCmd;
            cubeCmd.mesh = scene->cubeHandle;
            cubeCmd.material = scene->cubeMaterial;
            {
                math::Mat4 r;
                math::Mat4 t;
                math::mat4RotateY(r, scene->angle);
                math::mat4Translate(t, -1.6f, 0.0f, 0.0f);
                math::mat4Mul(cubeCmd.transform, t, r);
            }
            scene->geometryPass->submit(cubeCmd);

            gfx::RenderCommand sphereCmd;
            sphereCmd.mesh = scene->sphereHandle;
            sphereCmd.material = scene->sphereMaterial;
            math::mat4Translate(sphereCmd.transform, 1.6f, 0.05f, 0.0f);
            scene->geometryPass->submit(sphereCmd);

            const float t = scene->angle * 1.3f;
            const float zA = 0.9f * std::sin(t);
            const float zB = -0.9f * std::sin(t);

            gfx::RenderCommand glassA;
            glassA.mesh = scene->sphereHandle;
            glassA.material = scene->glassRedMaterial;
            {
                math::Mat4 s;
                math::Mat4 tr;
                math::mat4Scale(s, 0.90f, 0.90f, 0.90f);
                math::mat4Translate(tr, -1.20f, 0.55f, zA);
                math::mat4Mul(glassA.transform, tr, s);
            }
            scene->transparentPass->submit(glassA);

            gfx::RenderCommand glassB;
            glassB.mesh = scene->sphereHandle;
            glassB.material = scene->glassGreenMaterial;
            {
                math::Mat4 s;
                math::Mat4 tr;
                math::mat4Scale(s, 0.90f, 0.90f, 0.90f);
                math::mat4Translate(tr, 1.20f, 0.55f, zB);
                math::mat4Mul(glassB.transform, tr, s);
            }
            scene->transparentPass->submit(glassB);

            scene->transparentPass->setCameraPosition(
                frame.camera.position[0], frame.camera.position[1], frame.camera.position[2]);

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
