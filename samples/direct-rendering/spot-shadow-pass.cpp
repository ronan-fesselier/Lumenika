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
} // namespace

static constexpr const char* LIT_VERT_SRC = R"glsl(
    #version 450 core

    layout(location = 0) in vec3 aPosition;
    layout(location = 1) in vec3 aNormal;
    layout(location = 2) in vec2 aUV;

    out vec3 vFragPosWS;
    out vec3 vNormalWS;
    out vec2 vUV;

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

    void main()
    {
        vec4 worldPos = object.model * vec4(aPosition, 1.0);
        gl_Position   = camera.viewProj * worldPos;
        vFragPosWS    = worldPos.xyz;
        vNormalWS     = normalize(mat3(object.normalMatrix) * aNormal);
        vUV           = aUV;
    }
)glsl";

static constexpr const char* LIT_FRAG_SRC = R"glsl(
    #version 450 core

    #define SPOT_COUNT 3

    in vec3 vFragPosWS;
    in vec3 vNormalWS;
    in vec2 vUV;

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

    // binding = gfx::UboBindings::MATERIAL_BLOCK
    layout(std140, binding = 16) uniform MaterialBlock {
        vec4 baseColor_alpha;
        vec4 specColor_shine;
    } material;

    uniform sampler2D uDiffuseMap;
    uniform int uHasDiffuse;

    uniform vec3 uSpotPosition[SPOT_COUNT];
    uniform vec3 uSpotDirection[SPOT_COUNT];
    uniform vec3 uSpotColor[SPOT_COUNT];
    uniform float uSpotInnerCos[SPOT_COUNT];
    uniform float uSpotOuterCos[SPOT_COUNT];
    uniform mat4 uSpotLightSpace[SPOT_COUNT];
    uniform sampler2D uSpotShadowMap[SPOT_COUNT];

    float shadowFactor(int index, vec4 fragPosLS, vec3 N, vec3 L)
    {
        vec3 proj = fragPosLS.xyz / fragPosLS.w;
        proj = proj * 0.5 + 0.5;

        if (proj.z < 0.0 || proj.z > 1.0 || proj.x < 0.0 || proj.x > 1.0 || proj.y < 0.0 || proj.y > 1.0)
        {
            return 1.0;
        }

        float currentDepth = proj.z;
        float bias = max(0.003 * (1.0 - dot(N, L)), 0.001);

        float shadow = 0.0;
        vec2 texelSize = 1.0 / textureSize(uSpotShadowMap[index], 0);
        for (int x = -1; x <= 1; ++x)
        {
            for (int y = -1; y <= 1; ++y)
            {
                float pcfDepth = texture(uSpotShadowMap[index], proj.xy + vec2(x, y) * texelSize).r;
                shadow += (currentDepth - bias) > pcfDepth ? 0.0 : 1.0;
            }
        }
        return shadow / 9.0;
    }

    void main()
    {
        vec3 N = normalize(vNormalWS);
        vec3 V = normalize(camera.position - vFragPosWS);

        vec3 diffuseTex = (uHasDiffuse == 1) ? texture(uDiffuseMap, vUV).rgb * material.baseColor_alpha.rgb
                                              : material.baseColor_alpha.rgb;

        vec3 color = ambient.colorIntensity.rgb * ambient.colorIntensity.a * diffuseTex;

        for (int i = 0; i < SPOT_COUNT; ++i)
        {
            vec3 toLight = uSpotPosition[i] - vFragPosWS;
            float dist = length(toLight);
            vec3 L = toLight / max(dist, 1e-4);

            float cosAngle = dot(-L, normalize(uSpotDirection[i]));
            float coneFactor = clamp(
                (cosAngle - uSpotOuterCos[i]) / max(uSpotInnerCos[i] - uSpotOuterCos[i], 1e-4), 0.0, 1.0);
            if (coneFactor <= 0.0)
            {
                continue;
            }

            vec3 H = normalize(L + V);
            float diff = max(dot(N, L), 0.0);
            float spec = pow(max(dot(N, H), 0.0), material.specColor_shine.w);

            vec4 fragPosLS = uSpotLightSpace[i] * vec4(vFragPosWS, 1.0);
            float shadow = shadowFactor(i, fragPosLS, N, L);

            vec3 lightColor = uSpotColor[i] * coneFactor * shadow;
            color += lightColor * diff * diffuseTex + lightColor * spec * material.specColor_shine.rgb;
        }

        fragColor = vec4(color, material.baseColor_alpha.a);
    }
)glsl";

static constexpr const char* UNLIT_VERT_SRC = R"glsl(
    #version 450 core

    layout(location = 0) in vec3 aPosition;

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

    void main()
    {
        gl_Position = camera.viewProj * object.model * vec4(aPosition, 1.0);
    }
)glsl";

static constexpr const char* UNLIT_FRAG_SRC = R"glsl(
    #version 450 core

    out vec4 fragColor;

    // binding = gfx::UboBindings::MATERIAL_BLOCK
    layout(std140, binding = 16) uniform MaterialBlock {
        vec4 baseColor_alpha;
        vec4 specColor_shine;
    } material;

    void main()
    {
        fragColor = vec4(material.baseColor_alpha.rgb, 1.0);
    }
)glsl";

namespace
{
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

    gfx::MaterialHandle makeLitMaterial(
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

    gfx::MaterialHandle makeUnlitMaterial(
        gl::MaterialCache& materialCache, gfx::ShaderHandle shader, float r, float g, float b)
    {
        gfx::MaterialHandle handle = materialCache.create(shader, gfx::RenderState{});
        if (gl::Material* mat = materialCache.get(handle))
        {
            gl::Material::GpuData block;
            block.baseColorAlpha[0] = r;
            block.baseColorAlpha[1] = g;
            block.baseColorAlpha[2] = b;
            block.baseColorAlpha[3] = 1.0f;
            mat->setMaterialBlock(block);
        }
        return handle;
    }

    void setSpotUniforms(gl::Material& mat, int index, const scene::SpotLight& spot, const float lightSpace[16])
    {
        char name[32];

        std::snprintf(name, sizeof(name), "uSpotPosition[%d]", index);
        mat.setUniformVec3(name, spot.position);

        std::snprintf(name, sizeof(name), "uSpotDirection[%d]", index);
        mat.setUniformVec3(name, spot.direction);

        const float colorIntensity[3] = { spot.color[0] * spot.intensity,
                                          spot.color[1] * spot.intensity,
                                          spot.color[2] * spot.intensity };
        std::snprintf(name, sizeof(name), "uSpotColor[%d]", index);
        mat.setUniformVec3(name, colorIntensity);

        std::snprintf(name, sizeof(name), "uSpotInnerCos[%d]", index);
        mat.setUniform(name, std::cos(spot.innerAngle));

        std::snprintf(name, sizeof(name), "uSpotOuterCos[%d]", index);
        mat.setUniform(name, std::cos(spot.outerAngle));

        std::snprintf(name, sizeof(name), "uSpotLightSpace[%d]", index);
        mat.setUniformMat4(name, lightSpace);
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
    gl::SpotShadowPass* shadowPass = nullptr;
    gl::GeometryPass* geometryPass = nullptr;
    gl::GridPass* gridPass = nullptr;
    gl::AxesPass* axesPass = nullptr;
    gl::PresentPass* presentPass = nullptr;

    gfx::ShaderHandle litShaderHandle;
    gfx::ShaderHandle unlitShaderHandle;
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

            scene->litShaderHandle =
                scene->shaderCache.compile({ { gl::ShaderProgram::Stage::Vertex, LIT_VERT_SRC },
                                             { gl::ShaderProgram::Stage::Fragment, LIT_FRAG_SRC } });
            scene->unlitShaderHandle =
                scene->shaderCache.compile({ { gl::ShaderProgram::Stage::Vertex, UNLIT_VERT_SRC },
                                             { gl::ShaderProgram::Stage::Fragment, UNLIT_FRAG_SRC } });

            scene->rockDiffuseHandle =
                scene->textureCache.add(smp::loadEmbeddedTexture("obj/rock/rock.png", true, true));
            scene->terrainDiffuseHandle = scene->textureCache.add(
                smp::loadEmbeddedTexture("rocky_terrain_1k/rocky_terrain_diff_1k.jpg", true, true));

            scene->rockMaterial = makeLitMaterial(
                scene->materialCache,
                scene->litShaderHandle,
                gfx::RenderState{},
                0.75f,
                0.75f,
                0.75f,
                0.25f,
                0.25f,
                0.25f,
                16.0f);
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
            scene->floorMaterial = makeLitMaterial(
                scene->materialCache,
                scene->litShaderHandle,
                floorState,
                0.35f,
                0.35f,
                0.35f,
                0.03f,
                0.03f,
                0.03f,
                3.0f);
            if (gl::Material* mat = scene->materialCache.get(scene->floorMaterial))
            {
                mat->setUniform("uHasDiffuse", scene->terrainDiffuseHandle.isValid() ? 1 : 0);
                if (scene->terrainDiffuseHandle.isValid())
                {
                    mat->setTexture("uDiffuseMap", scene->terrainDiffuseHandle);
                }
            }

            for (int i = 0; i < SPOT_COUNT; ++i)
            {
                scene->markerMaterials[static_cast<std::size_t>(i)] = makeUnlitMaterial(
                    scene->materialCache,
                    scene->unlitShaderHandle,
                    SPOT_COLORS[i][0] * 1.2f,
                    SPOT_COLORS[i][1] * 1.2f,
                    SPOT_COLORS[i][2] * 1.2f);
            }

            scene->shadowPass = scene->renderer.createPass<gl::SpotShadowPass>("Shadow");
            scene->geometryPass = scene->renderer.createPass<gl::GeometryPass>("Geometry");
            scene->gridPass = scene->renderer.createPass<gl::GridPass>("Grid");
            scene->axesPass = scene->renderer.createPass<gl::AxesPass>("Axes");
            scene->presentPass = scene->renderer.createPass<gl::PresentPass>("Present");

            scene->shadowPass->setResolution(scene->textureCache, SHADOW_RESOLUTION, SHADOW_RESOLUTION);

            const bool rendererReady =
                scene->renderer.initialize(scene->renderResources.emplace(gl::RenderResources{ scene->meshCache,
                                                                                               scene->materialCache,
                                                                                               scene->shaderCache,
                                                                                               scene->textureCache,
                                                                                               scene->textureCubeCache,
                                                                                               scene->samplerCache }));

            for (int i = 0; i < SPOT_COUNT; ++i)
            {
                char name[32];
                std::snprintf(name, sizeof(name), "uSpotShadowMap[%d]", i);
                if (gl::Material* mat = scene->materialCache.get(scene->rockMaterial))
                {
                    mat->setTexture(name, scene->shadowPass->depthOutput(i));
                }
                if (gl::Material* mat = scene->materialCache.get(scene->floorMaterial))
                {
                    mat->setTexture(name, scene->shadowPass->depthOutput(i));
                }
            }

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
                           scene->litShaderHandle.isValid() && scene->unlitShaderHandle.isValid() &&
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

            scene->renderer.setFrameData(frame);
            scene->renderer.render();

            for (int i = 0; i < SPOT_COUNT; ++i)
            {
                if (gl::Material* mat = scene->materialCache.get(scene->rockMaterial))
                {
                    setSpotUniforms(
                        *mat, i, spots[static_cast<std::size_t>(i)], scene->shadowPass->lightSpaceMatrix(i));
                }
                if (gl::Material* mat = scene->materialCache.get(scene->floorMaterial))
                {
                    setSpotUniforms(
                        *mat, i, spots[static_cast<std::size_t>(i)], scene->shadowPass->lightSpaceMatrix(i));
                }
            }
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
