#include "app/App.h"
#include "app/Clock.h"
#include "app/ObjLoader.h"
#include "app/TextureLoader.h"

#include <lumenika/Lumenika.h>

#include <embedded_objects.h>

#include <cmath>
#include <cstdio>
#include <numbers>
#include <optional>
#include <random>
#include <string_view>
#include <vector>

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

    out vec3 vFragPosWS;
    out vec3 vNormalWS;
    out vec2 vUV;
    out vec4 vFragPosLS;

    // binding = gfx::UboBindings::OBJECT_BLOCK
    layout(std140, binding = 8) uniform ObjectBlock {
        mat4 model;
        mat4 normalMatrix;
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

    // binding = gfx::UboBindings::SHADOW_MATRICES_BLOCK
    layout(std140, binding = 3) uniform ShadowMatricesBlock {
        mat4 lightSpaceMatrix;
    } shadow;

    void main()
    {
        vec4 worldPos = object.model * vec4(aPosition, 1.0);
        gl_Position   = camera.viewProj * worldPos;
        vFragPosWS    = worldPos.xyz;
        vNormalWS     = normalize(mat3(object.normalMatrix) * aNormal);
        vUV           = aUV;
        vFragPosLS    = shadow.lightSpaceMatrix * worldPos;
    }
)glsl";

static constexpr const char* FRAG_SRC = R"glsl(
    #version 450 core

    in vec3 vFragPosWS;
    in vec3 vNormalWS;
    in vec2 vUV;
    in vec4 vFragPosLS;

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
        vec4 direction;
        vec4 colorIntensity;
    } dirLight;

    // binding = gfx::UboBindings::MATERIAL_BLOCK
    layout(std140, binding = 16) uniform MaterialBlock {
        vec4 baseColor_alpha;
        vec4 specColor_shine;
    } material;

    uniform sampler2D uDiffuseMap;
    uniform int uHasDiffuse;
    uniform sampler2D uShadowMap;

    float shadowFactor(vec4 fragPosLS)
    {
        vec3 proj = fragPosLS.xyz / fragPosLS.w;
        proj = proj * 0.5 + 0.5;

        if (proj.z < 0.0 || proj.z > 1.0 || proj.x < 0.0 || proj.x > 1.0 || proj.y < 0.0 || proj.y > 1.0)
        {
            return 1.0;
        }

        float currentDepth = proj.z;
        float bias = max(0.0015 * (1.0 - dot(normalize(vNormalWS), normalize(-dirLight.direction.xyz))), 0.0005);

        float shadow = 0.0;
        vec2 texelSize = 1.0 / textureSize(uShadowMap, 0);
        for (int x = -1; x <= 1; ++x)
        {
            for (int y = -1; y <= 1; ++y)
            {
                float pcfDepth = texture(uShadowMap, proj.xy + vec2(x, y) * texelSize).r;
                shadow += (currentDepth - bias) > pcfDepth ? 0.0 : 1.0;
            }
        }
        return shadow / 9.0;
    }

    void main()
    {
        vec3 N = normalize(vNormalWS);
        vec3 L = normalize(-dirLight.direction.xyz);
        vec3 V = normalize(camera.position - vFragPosWS);
        vec3 H = normalize(L + V);

        float diff = max(dot(N, L), 0.0);
        float spec = pow(max(dot(N, H), 0.0), material.specColor_shine.w);
        float shadow = shadowFactor(vFragPosLS);

        vec3 diffuse = (uHasDiffuse == 1) ? texture(uDiffuseMap, vUV).rgb * material.baseColor_alpha.rgb
                                          : material.baseColor_alpha.rgb;

        vec3 ambientColor = ambient.colorIntensity.rgb * ambient.colorIntensity.a;
        vec3 lightColor   = dirLight.colorIntensity.rgb * dirLight.colorIntensity.a;

        vec3 color = ambientColor * diffuse
                   + shadow * diff * lightColor * diffuse
                   + shadow * spec * lightColor * material.specColor_shine.rgb;

        fragColor = vec4(color, material.baseColor_alpha.a);
    }
)glsl";

namespace
{
    constexpr int ROCK_COUNT = 8;
    constexpr float ROCK_RING_RADIUS = 4.6f;
    constexpr float ROCK_ORBIT_SPEED = 0.45f;
    constexpr float ROCK_BOB_SPEED = 1.7f;
    constexpr float ROCK_ANGLE_STEP = (2.0f * std::numbers::pi_v<float>) / static_cast<float>(ROCK_COUNT);
    constexpr float ROCK_BASE_Y = 5.10f;
    constexpr float ROCK_BOB_AMPLITUDE = 0.20f;
    constexpr int SHADOW_RESOLUTION = 2048;
    constexpr float SHADOW_SCENE_RADIUS = 8.0f;
    constexpr float SHADOW_NEAR = 1.0f;
    constexpr float SHADOW_FAR = 30.0f;
    constexpr float LIGHT_DIR[3] = { -0.35f, -0.75f, -0.40f };

    gfx::MaterialHandle makeMaterial(
        gl::MaterialCache& materialCache,
        gfx::ShaderHandle shader,
        const gfx::RenderState& state,
        float r,
        float g,
        float b,
        float specR,
        float specG,
        float specB,
        float shininess)
    {
        gfx::MaterialHandle handle = materialCache.create(shader, state);
        if (gl::Material* mat = materialCache.get(handle))
        {
            gl::Material::GpuData block;
            block.baseColorAlpha[0] = r;
            block.baseColorAlpha[1] = g;
            block.baseColorAlpha[2] = b;
            block.specColorShine[0] = specR;
            block.specColorShine[1] = specG;
            block.specColorShine[2] = specB;
            block.specColorShine[3] = shininess;
            mat->setMaterialBlock(block);
        }
        return handle;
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
    gl::DirectionalShadowPass* shadowPass = nullptr;
    gl::GeometryPass* geometryPass = nullptr;
    gl::GridPass* gridPass = nullptr;
    gl::AxesPass* axesPass = nullptr;
    gl::PresentPass* presentPass = nullptr;

    gfx::ShaderHandle shaderHandle;
    gfx::MeshHandle rockHandle;

    gfx::Texture2DHandle rockDiffuseHandle;
    gfx::Texture2DHandle terrainDiffuseHandle;

    gfx::MaterialHandle rockMaterial;
    gfx::MaterialHandle floorMaterial;

    scene::OrbitCamera orbitCamera;

    std::vector<math::Vec3> rockSpinAxes;
    std::vector<float> rockSpinSpeeds;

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
        { "Lumenika - directional shadow pass", 1280, 720, 4, 5 },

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
                std::fprintf(
                    stderr, "[lumenika::samples] WARNING: directionalShadowPass::main(): rock.obj load failed\n");
            }

            scene->shaderHandle = scene->shaderCache.compile(
                { { gl::ShaderProgram::Stage::Vertex, VERT_SRC }, { gl::ShaderProgram::Stage::Fragment, FRAG_SRC } });

            scene->rockDiffuseHandle =
                scene->textureCache.add(smp::loadEmbeddedTexture("obj/rock/rock.png", true, true));
            scene->terrainDiffuseHandle = scene->textureCache.add(
                smp::loadEmbeddedTexture("rocky_terrain_1k/rocky_terrain_diff_1k.jpg", true, true));

            scene->rockMaterial = makeMaterial(
                scene->materialCache,
                scene->shaderHandle,
                gfx::RenderState{},
                0.75f,
                0.75f,
                0.75f,
                0.25f,
                0.25f,
                0.25f,
                12.0f);
            if (gl::Material* mat = scene->materialCache.get(scene->rockMaterial))
            {
                mat->setUniform("uHasDiffuse", scene->rockDiffuseHandle.isValid() ? 1 : 0);
                if (scene->rockDiffuseHandle.isValid())
                {
                    mat->setTexture("uDiffuseMap", scene->rockDiffuseHandle);
                }
            }

            gfx::RenderState floorState;
            floorState.cullFace = false;
            scene->floorMaterial = makeMaterial(
                scene->materialCache, scene->shaderHandle, floorState, 0.35f, 0.35f, 0.35f, 0.03f, 0.03f, 0.03f, 3.0f);
            if (gl::Material* mat = scene->materialCache.get(scene->floorMaterial))
            {
                mat->setUniform("uHasDiffuse", scene->terrainDiffuseHandle.isValid() ? 1 : 0);
                if (scene->terrainDiffuseHandle.isValid())
                {
                    mat->setTexture("uDiffuseMap", scene->terrainDiffuseHandle);
                }
            }

            scene->shadowPass = scene->renderer.createPass<gl::DirectionalShadowPass>("Shadow");
            scene->geometryPass = scene->renderer.createPass<gl::GeometryPass>("Geometry");
            scene->gridPass = scene->renderer.createPass<gl::GridPass>("Grid");
            scene->axesPass = scene->renderer.createPass<gl::AxesPass>("Axes");
            scene->presentPass = scene->renderer.createPass<gl::PresentPass>("Present");
            const bool rendererReady =
                scene->renderer.initialize(scene->renderResources.emplace(gl::RenderResources{ scene->meshCache,
                                                                                               scene->materialCache,
                                                                                               scene->shaderCache,
                                                                                               scene->textureCache,
                                                                                               scene->textureCubeCache,
                                                                                               scene->samplerCache }));

            scene->shadowPass->setResolution(scene->textureCache, SHADOW_RESOLUTION, SHADOW_RESOLUTION);

            if (gl::Material* mat = scene->materialCache.get(scene->rockMaterial))
            {
                mat->setTexture("uShadowMap", scene->shadowPass->depthOutput());
            }
            if (gl::Material* mat = scene->materialCache.get(scene->floorMaterial))
            {
                mat->setTexture("uShadowMap", scene->shadowPass->depthOutput());
            }

            scene->geometryPass->setOutputSize(scene->textureCache, 1280, 720);
            scene->geometryPass->setClearColor(true, 0.08f, 0.10f, 0.14f, 1.0f);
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

            scene->orbitCamera.distance = 14.0f;
            scene->orbitCamera.elevation = 0.50f;
            scene->orbitCamera.target[1] = 0.35f;

            std::mt19937 rng{ 1337u };
            std::uniform_real_distribution<float> axisDist(-1.0f, 1.0f);
            std::uniform_real_distribution<float> speedDist(0.5f, 2.5f);
            scene->rockSpinAxes.resize(ROCK_COUNT);
            scene->rockSpinSpeeds.resize(ROCK_COUNT);
            for (int i = 0; i < ROCK_COUNT; ++i)
            {
                float x = axisDist(rng);
                float y = axisDist(rng);
                float z = axisDist(rng);
                const float len = std::sqrt(x * x + y * y + z * z);
                if (len > 0.0f)
                {
                    x /= len;
                    y /= len;
                    z /= len;
                }
                else
                {
                    x = 0.0f;
                    y = 1.0f;
                    z = 0.0f;
                }
                scene->rockSpinAxes[i] = { x, y, z };
                scene->rockSpinSpeeds[i] = speedDist(rng);
            }

            const auto textureLoaded = [&](gfx::Texture2DHandle h) {
                const gl::Texture2D* tex = scene->textureCache.get(h);
                return tex != nullptr && tex->isValid();
            };

            scene->ready = rendererReady && scene->rockHandle.isValid() && scene->shaderHandle.isValid() &&
                           textureLoaded(scene->rockDiffuseHandle) && textureLoaded(scene->terrainDiffuseHandle) &&
                           scene->rockMaterial.isValid() && scene->floorMaterial.isValid() &&
                           scene->shadowPass != nullptr && scene->geometryPass != nullptr &&
                           scene->gridPass != nullptr && scene->axesPass != nullptr && scene->presentPass != nullptr &&
                           scene->shadowPass->depthOutput().isValid() && scene->geometryPass->colorOutput().isValid();

            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: directionalShadowPass::main(): initialization incomplete, "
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
            ambient.intensity = 0.12f;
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
                lightSpaceMat.data(), LIGHT_DIR, 0.0f, 0.0f, 0.0f, SHADOW_SCENE_RADIUS, SHADOW_NEAR, SHADOW_FAR);
            scene->shadowPass->setLightSpaceMatrix(lightSpaceMat.data());

            scene->shadowPass->clearQueue();
            scene->geometryPass->clearQueue();

            scene->time += scene->clock.tick();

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

            for (int i = 0; i < ROCK_COUNT; ++i)
            {
                const float a = scene->time * ROCK_ORBIT_SPEED + static_cast<float>(i) * ROCK_ANGLE_STEP;
                const float x = std::cos(a) * ROCK_RING_RADIUS;
                const float z = std::sin(a) * ROCK_RING_RADIUS;
                const float y =
                    ROCK_BASE_Y + ROCK_BOB_AMPLITUDE * std::sin(scene->time * ROCK_BOB_SPEED + static_cast<float>(i));

                gfx::RenderCommand rockCmd;
                rockCmd.mesh = scene->rockHandle;
                rockCmd.material = scene->rockMaterial;

                math::Mat4 s;
                math::Mat4 r;
                math::Mat4 rSpin;
                math::Mat4 t;
                math::mat4Scale(s, 0.42f, 0.42f, 0.42f);
                math::mat4RotateY(r, -a * 1.3f);

                const auto& axis = scene->rockSpinAxes[i];
                const float spinAngle = scene->time * scene->rockSpinSpeeds[i];
                const math::Quat spinQuat = math::quatAngleAxis(spinAngle, axis.x, axis.y, axis.z);
                math::quatToMat4(spinQuat, rSpin);

                math::Mat4 rs;
                math::mat4Mul(rs, r, rSpin);
                math::Mat4 rss;
                math::mat4Mul(rss, rs, s);
                math::mat4Translate(t, x, y, z);
                math::mat4Mul(rockCmd.transform, t, rss);

                scene->geometryPass->submit(rockCmd);
                scene->shadowPass->submit(rockCmd);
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
