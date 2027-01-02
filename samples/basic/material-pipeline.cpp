#include "app/App.h"
#include "app/TextureLoader.h"

#include <lumenika/Lumenika.h>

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
    out vec2 vUV;
    out mat3 vTBN;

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
        gl_Position   = camera.viewProj * worldPos;
        vFragPosWS    = worldPos.xyz;
        vUV           = aUV;

        mat3 normalMatrix = mat3(object.normalMatrix);
        vec3 N = normalize(normalMatrix * aNormal);
        vec3 T = normalize(normalMatrix * aTangent.xyz);
        T      = normalize(T - dot(T, N) * N);
        vec3 B = cross(N, T) * aTangent.w;
        vTBN   = mat3(T, B, N);
    }
)glsl";

static constexpr const char* FRAG_SRC = R"glsl(
    #version 450 core

    in vec3 vFragPosWS;
    in vec2 vUV;
    in mat3 vTBN;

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

    uniform sampler2D uDiffuseMap;
    uniform sampler2D uNormalMap;

    uniform int uHasDiffuse; // 1 when a diffuse texture is bound
    uniform int uHasNormal;  // 1 when a normal map is bound

    void main()
    {
        vec3 N;
        if(uHasNormal == 1)
        {
            vec3 nmap = texture(uNormalMap, vUV).rgb * 2.0 - 1.0;
            N = normalize(vTBN * nmap);
        }
        else
        {
            N = normalize(vTBN[2]); // geometry normal
        }

        vec3 diffuse = (uHasDiffuse == 1)
            ? texture(uDiffuseMap, vUV).rgb * material.baseColor_alpha.rgb
            : material.baseColor_alpha.rgb;
        vec3 L       = normalize(-dirLight.direction.xyz);
        vec3 V       = normalize(camera.position - vFragPosWS);
        vec3 H       = normalize(L + V);
        float diff   = max(dot(N, L), 0.0);
        float spec   = pow(max(dot(N, H), 0.0), material.specColor_shine.w);

        vec3 ambientColor = ambient.colorIntensity.rgb * ambient.colorIntensity.a;
        vec3 lightColor   = dirLight.colorIntensity.rgb * dirLight.colorIntensity.a;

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
    gl::PresentPass* presentPass = nullptr;

    gfx::ShaderHandle shaderHandle;

    // Meshes
    gfx::MeshHandle cubeHandle;
    gfx::MeshHandle sphereHandle;
    gfx::MeshHandle quadHandle;

    // Textures
    gfx::Texture2DHandle toyboxDiffuseHandle;
    gfx::Texture2DHandle toyboxNormalHandle;
    gfx::Texture2DHandle brickDiffuseHandle;
    gfx::Texture2DHandle brickNormalHandle;

    // Materials: one per object, same shader, different block data and textures
    gfx::MaterialHandle cubeMaterial;   // toybox     + white tint + shininess 64
    gfx::MaterialHandle sphereMaterial; // brickwall  + white tint + shininess 128
    gfx::MaterialHandle quadMaterial;   // no texture + red tint   + shininess 256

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
        { "Lumenika - material pipeline", 1100, 700, 4, 5 },

        // onInit
        [&] {
            scene.emplace();

            // Shader
            scene->shaderHandle = scene->shaderCache.compile(
                { { gl::ShaderProgram::Stage::Vertex, VERT_SRC }, { gl::ShaderProgram::Stage::Fragment, FRAG_SRC } });

            // Meshes
            scene->cubeHandle = scene->meshCache.create(gfx::Primitive::cube());
            scene->sphereHandle = scene->meshCache.create(gfx::Primitive::uvSphere(32, 16));
            scene->quadHandle = scene->meshCache.create(gfx::Primitive::plane());

            // Textures
            scene->toyboxDiffuseHandle =
                scene->textureCache.add(smp::loadEmbeddedTexture("toybox/toy_box_diffuse.png"));
            scene->toyboxNormalHandle = scene->textureCache.add(smp::loadEmbeddedTexture("toybox/toy_box_normal.png"));
            scene->brickDiffuseHandle = scene->textureCache.add(smp::loadEmbeddedTexture("brickwall/brickwall.jpg"));
            scene->brickNormalHandle =
                scene->textureCache.add(smp::loadEmbeddedTexture("brickwall/brickwall_normal.jpg"));

            // Materials
            gfx::RenderState opaqueState; // depthTest=true, cullBack, CCW - all defaults

            // Cube
            scene->cubeMaterial = scene->materialCache.create(scene->shaderHandle, opaqueState);
            if (gl::Material* mat = scene->materialCache.get(scene->cubeMaterial))
            {
                mat->setTexture("uDiffuseMap", scene->toyboxDiffuseHandle);
                mat->setTexture("uNormalMap", scene->toyboxNormalHandle);
                mat->setUniform("uHasDiffuse", 1);
                mat->setUniform("uHasNormal", 1);
                gl::BlinnPhongMaterial::Block block;
                block.specColorShine[3] = 8.f;
                mat->setMaterialBlock(block);
            }

            // Sphere
            scene->sphereMaterial = scene->materialCache.create(scene->shaderHandle, opaqueState);
            if (gl::Material* mat = scene->materialCache.get(scene->sphereMaterial))
            {
                mat->setTexture("uDiffuseMap", scene->brickDiffuseHandle);
                mat->setTexture("uNormalMap", scene->brickNormalHandle);
                mat->setUniform("uHasDiffuse", 1);
                mat->setUniform("uHasNormal", 1);
                gl::BlinnPhongMaterial::Block block;
                block.specColorShine[3] = 32.f;
                mat->setMaterialBlock(block);
            }

            // Quad
            gfx::RenderState quadState;
            quadState.cullFace = false;
            scene->quadMaterial = scene->materialCache.create(scene->shaderHandle, quadState);
            if (gl::Material* mat = scene->materialCache.get(scene->quadMaterial))
            {
                mat->setUniform("uHasDiffuse", 0);
                mat->setUniform("uHasNormal", 0);
                gl::BlinnPhongMaterial::Block block;
                block.baseColorAlpha[0] = 1.0f; // bright red
                block.baseColorAlpha[1] = 0.25f;
                block.baseColorAlpha[2] = 0.25f;
                block.specColorShine[0] = block.specColorShine[1] = block.specColorShine[2] = 1.f;
                block.specColorShine[3] = 16.f;
                mat->setMaterialBlock(block);
            }

            scene->renderResources.emplace(gl::RenderResources{ scene->meshCache,
                                                                scene->materialCache,
                                                                scene->shaderCache,
                                                                scene->textureCache,
                                                                scene->textureCubeCache,
                                                                scene->samplerCache });

            scene->geometryPass = scene->renderer.createPass<gl::GeometryPass>("Geometry");
            scene->presentPass = scene->renderer.createPass<gl::PresentPass>("Present");
            const bool rendererReady = scene->renderer.initialize(*scene->renderResources);

            scene->geometryPass->setOutputSize(scene->textureCache, 1100, 700);
            scene->geometryPass->setClearColor(true, 0.08f, 0.10f, 0.14f, 1.0f);
            scene->geometryPass->setClearDepth(true, 1.0f);
            scene->presentPass->setInput(scene->geometryPass->colorOutput());
            scene->presentPass->setTonemapEnabled(false);
            scene->presentPass->setGammaEnabled(false);

            scene->orbitCamera.distance = 7.f;
            scene->orbitCamera.target[1] = 0.3f;

            const auto isValidTexture = [&](gfx::Texture2DHandle h) {
                const gl::Texture2D* tex = scene->textureCache.get(h);
                return tex != nullptr && tex->isValid();
            };

            scene->ready = rendererReady && scene->shaderHandle.isValid() && scene->cubeHandle.isValid() &&
                           scene->sphereHandle.isValid() && scene->quadHandle.isValid() &&
                           scene->cubeMaterial.isValid() && scene->sphereMaterial.isValid() &&
                           scene->quadMaterial.isValid() && isValidTexture(scene->toyboxDiffuseHandle) &&
                           isValidTexture(scene->toyboxNormalHandle) && isValidTexture(scene->brickDiffuseHandle) &&
                           isValidTexture(scene->brickNormalHandle) && scene->geometryPass != nullptr &&
                           scene->presentPass != nullptr && scene->geometryPass->colorOutput().isValid();

            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: materialPipeline::main(): initialization incomplete, rendering "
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
            ambient.color[0] = ambient.color[1] = ambient.color[2] = 1.f;
            ambient.intensity = 0.45f;
            frame.ambientLight = ambient.toGpuData();

            scene::DirectionalLight dirLight;
            dirLight.direction[0] = -0.3f;
            dirLight.direction[1] = -0.5f;
            dirLight.direction[2] = -0.8f;
            dirLight.color[0] = dirLight.color[1] = dirLight.color[2] = 1.f;
            dirLight.intensity = 1.2f;
            frame.directionalLight = dirLight.toGpuData();

            scene->geometryPass->clearQueue();

            // Left: cube (toybox)
            gfx::RenderCommand cubeCmd;
            cubeCmd.mesh = scene->cubeHandle;
            cubeCmd.material = scene->cubeMaterial;
            math::mat4Translate(cubeCmd.transform, -2.8f, 0.f, 0.f);
            scene->geometryPass->submit(cubeCmd);

            // Center: sphere (brickwall)
            gfx::RenderCommand sphereCmd;
            sphereCmd.mesh = scene->sphereHandle;
            sphereCmd.material = scene->sphereMaterial;
            math::mat4Translate(sphereCmd.transform, 0.f, 0.f, 0.f);
            scene->geometryPass->submit(sphereCmd);

            // Right: quad (red, no texture)
            gfx::RenderCommand quadCmd;
            quadCmd.mesh = scene->quadHandle;
            quadCmd.material = scene->quadMaterial;
            math::mat4Translate(quadCmd.transform, 2.8f, 0.f, 0.f);
            scene->geometryPass->submit(quadCmd);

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
