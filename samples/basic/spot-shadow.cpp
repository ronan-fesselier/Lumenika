#include "app/App.h"
#include "app/Clock.h"

#include <lumenika/Lumenika.h>

#include <cmath>
#include <cstdio>
#include <numbers>
#include <optional>
#include <vector>

namespace gl = lmnk::gl;
namespace gfx = lmnk::gfx;
namespace scene = lmnk::scene;
namespace math = lmnk::math;

// Shaders
// Depth pass: renders scene depth from each spot light's point of view
static constexpr const char* DEPTH_VERT_SRC = R"glsl(
    #version 450 core

    layout(location = 0) in vec3 aPosition;

    uniform mat4 uLightSpaceMatrix;
    uniform mat4 uModel;

    void main()
    {
        gl_Position = uLightSpaceMatrix * uModel * vec4(aPosition, 1.0);
    }
)glsl";

static constexpr const char* DEPTH_FRAG_SRC = R"glsl(
    #version 450 core
    void main() {}
)glsl";

// Main pass: Blinn-Phong + directional light + up to MAX_SHADOW_CASTERS spot lights with PCF shadow
static constexpr const char* VERT_SRC = R"glsl(
    #version 450 core

    #define MAX_SHADOW_CASTERS 8

    layout(location = 0) in vec3 aPosition;
    layout(location = 1) in vec3 aNormal;

    // binding = gfx::UboBindings::CAMERA_BLOCK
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
    layout(std140, binding = 3) uniform SpotLightSpaceBlock {
        int  count;
        mat4 lsm[MAX_SHADOW_CASTERS];
    } spotSpace;

    uniform mat4 uModel;
    uniform mat3 uNormalMatrix;

    out vec3 vFragPosWS;
    out vec3 vNormalWS;
    out vec4 vFragPosLS[MAX_SHADOW_CASTERS];

    void main()
    {
        vec4 worldPos = uModel * vec4(aPosition, 1.0);
        gl_Position   = camera.viewProj * worldPos;
        vFragPosWS    = worldPos.xyz;
        vNormalWS     = uNormalMatrix * aNormal;
        for(int i = 0; i < spotSpace.count; ++i)
        {
            vFragPosLS[i] = spotSpace.lsm[i] * worldPos;
        }
    }
)glsl";

static constexpr const char* FRAG_SRC = R"glsl(
    #version 450 core

    #define MAX_SHADOW_CASTERS 8

    in vec3 vFragPosWS;
    in vec3 vNormalWS;
    in vec4 vFragPosLS[MAX_SHADOW_CASTERS];

    // binding = gfx::UboBindings::CAMERA_BLOCK
    layout(std140, binding = 0) uniform CameraBlock {
        mat4 view;
        mat4 proj;
        mat4 viewProj;
        vec3 position;
        float _pad0;
        vec3 direction;
        float _pad1;
    } camera;

    // binding = gfx::UboBindings::AMBIENT_LIGHT_BLOCK
    layout(std140, binding = 1) uniform AmbientLightBlock {
        vec4 colorIntensity;
    } ambient;

    // binding = gfx::UboBindings::DIRECTIONAL_LIGHT_BLOCK
    layout(std140, binding = 2) uniform DirectionalLightBlock {
        vec4 direction;
        vec4 colorIntensity;
    } dirLight;

    // binding = gfx::UboBindings::SHADOW_MATRICES_BLOCK
    layout(std140, binding = 3) uniform SpotLightSpaceBlock {
        int  count;
        mat4 lsm[MAX_SHADOW_CASTERS];
    } spotSpace;

    // Mirrors lmnk::scene::PunctualLight::GpuData
    struct GpuLight {
        vec4 position;      // xyz = pos, w = radius
        vec3 direction;     // normalized direction (unused for point lights)
        int  type;          // 0 = point, 1 = spot
        vec4 colorIntensity;
        vec4 params;        // x = cos(inner), y = cos(outer), z = shadowFarPlane, w = shadowNearPlane
    };

    // Mirrors an array of lmnk::scene::PunctualLight::GpuData uploaded via ShaderStorageBuffer<GpuData>
    // binding = gfx::SsboBindings::PUNCTUAL_LIGHTS_BLOCK
    layout(std430, binding = 0) readonly buffer SpotLightBlock {
        GpuLight lights[];
    } spotBlock;

    uniform vec3  uDiffuseColor;
    uniform vec3  uSpecularColor;
    uniform float uShininess;

    uniform sampler2DArray uShadowMaps;

    float pcf(int layer, vec4 fragPosLS)
    {
        vec3 proj = fragPosLS.xyz / fragPosLS.w;
        proj = proj * 0.5 + 0.5;

        if(proj.z < 0.0 || proj.z > 1.0 || proj.x < 0.0 || proj.x > 1.0 || proj.y < 0.0 || proj.y > 1.0)
        {
            return 1.0;
        }

        float currentDepth = proj.z;
        float shadow = 0.0;
        vec2 texelSize = 1.0 / vec2(textureSize(uShadowMaps, 0).xy);
        for(int x = -1; x <= 1; ++x)
        {
            for(int y = -1; y <= 1; ++y)
            {
                float pcfDepth = texture(uShadowMaps, vec3(proj.xy + vec2(x, y) * texelSize, float(layer))).r;
                shadow += currentDepth > pcfDepth ? 0.0 : 1.0;
            }
        }
        return shadow / 9.0;
    }

    out vec4 fragColor;

    void main()
    {
        vec3 N = normalize(vNormalWS);
        if(!gl_FrontFacing)
        {
            N = -N;
        }

        vec3 V = normalize(camera.position - vFragPosWS);

        // Directional light (Blinn-Phong, no shadow)
        vec3 L = normalize(-dirLight.direction.xyz);
        vec3 H = normalize(L + V);
        float diff = max(dot(N, L), 0.0);
        float spec = pow(max(dot(N, H), 0.0), uShininess);

        vec3 ambientColor = ambient.colorIntensity.rgb * ambient.colorIntensity.w;
        vec3 dirColor     = dirLight.colorIntensity.rgb * dirLight.colorIntensity.w;

        vec3 color = ambientColor * uDiffuseColor
                   + diff * dirColor * uDiffuseColor
                   + spec * dirColor * uSpecularColor;

        // Spot lights with PCF shadow
        for(int i = 0; i < spotBlock.lights.length(); ++i)
        {
            GpuLight lgt = spotBlock.lights[i];

            vec3 toLight = lgt.position.xyz - vFragPosWS;
            float dist = length(toLight);
            if(dist <= 1e-5)
            {
                continue;
            }

            vec3 Lp = toLight / dist;
            vec3 spotDir = normalize(lgt.direction.xyz);
            float cosTheta  = dot(-Lp, spotDir);
            float cosInner  = lgt.params.x;
            float cosOuter  = lgt.params.y;
            float spotFactor = smoothstep(cosOuter, cosInner, cosTheta);
            if(spotFactor <= 0.0)
            {
                continue;
            }

            float shadow = (i < spotSpace.count) ? pcf(i, vFragPosLS[i]) : 1.0;

            float radius = lgt.position.w;
            float attenuation;
            if(radius > 0.0)
            {
                float x = clamp(1.0 - dist / radius, 0.0, 1.0);
                attenuation = x * x;
            }
            else
            {
                attenuation = 1.0 / (1.0 + 0.09 * dist + 0.032 * dist * dist);
            }

            vec3 Hs = normalize(Lp + V);
            float spotDiff = max(dot(N, Lp), 0.0);
            float spotSpec = pow(max(dot(N, Hs), 0.0), uShininess);
            vec3 spotColor = lgt.colorIntensity.rgb * lgt.colorIntensity.w;

            color += shadow * spotFactor * attenuation
                   * (spotDiff * spotColor * uDiffuseColor + spotSpec * spotColor * uSpecularColor);
        }

        fragColor = vec4(color, 1.0);
    }
)glsl";

// Unlit shader for light marker cubes
static constexpr const char* UNLIT_VERT_SRC = R"glsl(
    #version 450 core

    layout(location = 0) in vec3 aPosition;
    layout(location = 1) in vec3 aNormal;

    // binding = gfx::UboBindings::CAMERA_BLOCK
    layout(std140, binding = 0) uniform CameraBlock {
        mat4 view;
        mat4 proj;
        mat4 viewProj;
        vec3 position;
        float _pad0;
        vec3 direction;
        float _pad1;
    } camera;

    uniform mat4 uModel;

    void main()
    {
        gl_Position = camera.viewProj * uModel * vec4(aPosition, 1.0);
    }
)glsl";

static constexpr const char* UNLIT_FRAG_SRC = R"glsl(
    #version 450 core

    uniform vec3 uEmissiveColor;
    out vec4 fragColor;

    void main()
    {
        fragColor = vec4(uEmissiveColor, 1.0);
    }
)glsl";

// Geometry
// clang-format off
static constexpr float CUBE_VERTICES[] = {
    // Cube: pos(3) + normal(3)
    // +Z face
    -0.5f,-0.5f, 0.5f,  0, 0, 1,   0.5f,-0.5f, 0.5f,  0, 0, 1,   0.5f, 0.5f, 0.5f,  0, 0, 1,
    -0.5f,-0.5f, 0.5f,  0, 0, 1,   0.5f, 0.5f, 0.5f,  0, 0, 1,  -0.5f, 0.5f, 0.5f,  0, 0, 1,
    // -Z face
     0.5f,-0.5f,-0.5f,  0, 0,-1,  -0.5f,-0.5f,-0.5f,  0, 0,-1,  -0.5f, 0.5f,-0.5f,  0, 0,-1,
     0.5f,-0.5f,-0.5f,  0, 0,-1,  -0.5f, 0.5f,-0.5f,  0, 0,-1,   0.5f, 0.5f,-0.5f,  0, 0,-1,
    // -X face
    -0.5f,-0.5f,-0.5f, -1, 0, 0,  -0.5f,-0.5f, 0.5f, -1, 0, 0,  -0.5f, 0.5f, 0.5f, -1, 0, 0,
    -0.5f,-0.5f,-0.5f, -1, 0, 0,  -0.5f, 0.5f, 0.5f, -1, 0, 0,  -0.5f, 0.5f,-0.5f, -1, 0, 0,
    // +X face
     0.5f,-0.5f, 0.5f,  1, 0, 0,   0.5f,-0.5f,-0.5f,  1, 0, 0,   0.5f, 0.5f,-0.5f,  1, 0, 0,
     0.5f,-0.5f, 0.5f,  1, 0, 0,   0.5f, 0.5f,-0.5f,  1, 0, 0,   0.5f, 0.5f, 0.5f,  1, 0, 0,
    // -Y face
    -0.5f,-0.5f,-0.5f,  0,-1, 0,   0.5f,-0.5f,-0.5f,  0,-1, 0,   0.5f,-0.5f, 0.5f,  0,-1, 0,
    -0.5f,-0.5f,-0.5f,  0,-1, 0,   0.5f,-0.5f, 0.5f,  0,-1, 0,  -0.5f,-0.5f, 0.5f,  0,-1, 0,
    // +Y face
    -0.5f, 0.5f, 0.5f,  0, 1, 0,   0.5f, 0.5f, 0.5f,  0, 1, 0,   0.5f, 0.5f,-0.5f,  0, 1, 0,
    -0.5f, 0.5f, 0.5f,  0, 1, 0,   0.5f, 0.5f,-0.5f,  0, 1, 0,  -0.5f, 0.5f,-0.5f,  0, 1, 0
};

static constexpr float PLANE_VERTICES[] = {
    // Plane: pos(3) + normal(3)
    -2.f, 0.f,-2.f,  0, 1, 0,
     2.f, 0.f, 2.f,  0, 1, 0,
     2.f, 0.f,-2.f,  0, 1, 0,
    -2.f, 0.f,-2.f,  0, 1, 0,
    -2.f, 0.f, 2.f,  0, 1, 0,
     2.f, 0.f, 2.f,  0, 1, 0
};
// clang-format on

// Lights
static constexpr int MAX_SHADOW_CASTERS = 8; ///< Must match MAX_SHADOW_CASTERS in VERT_SRC/FRAG_SRC.
static constexpr int SPOT_COUNT = 5;         ///< Number of orbiting spot lights rendered by this sample.
static_assert(SPOT_COUNT <= MAX_SHADOW_CASTERS, "SPOT_COUNT must fit within MAX_SHADOW_CASTERS");

struct SpotLightSpaceUBO
{
    int count = 0;
    gfx::Pad<12> pad0; // std140 pads int to 16 bytes before the mat4 array
    float lsm[MAX_SHADOW_CASTERS][16];
};

static constexpr float SPOT_ORBIT_RADIUS = 1.5f;
static constexpr float SPOT_HEIGHT = 3.0f;
static constexpr float SPOT_MARKER_SCALE = 0.07f;
static constexpr float SPOT_INNER_ANGLE = 0.20f;
static constexpr float SPOT_OUTER_ANGLE = 0.32f;
static constexpr float SPOT_RADIUS = 8.0f;
static constexpr float SPOT_INTENSITY = 1.2f;
static constexpr int SHADOW_RES = 1024;
static constexpr float SHADOW_NEAR = 0.5f;
static constexpr float SHADOW_FAR = 20.f;

static void buildSpotLightSpaceMatrix(math::Mat4& out, float px, float py, float pz, float dx, float dy, float dz)
{
    math::Mat4 lightView, lightProj;
    math::mat4LookAt(lightView, px, py, pz, px + dx, py + dy, pz + dz);
    math::mat4Perspective(lightProj, SPOT_OUTER_ANGLE * 2.5f, 1.0f, SHADOW_NEAR, SHADOW_FAR);
    math::mat4Mul(out, lightProj, lightView);
}

// Scene
struct Scene
{
    gl::ShaderProgram prog;
    gl::ShaderProgram depthProg;
    gl::ShaderProgram unlitProg;

    gl::Buffer cubeVbo{ gl::Buffer::Target::VertexAttributesArray };
    gl::VertexArray cubeVao;
    gl::Buffer planeVbo{ gl::Buffer::Target::VertexAttributesArray };
    gl::VertexArray planeVao;
    gl::Buffer markerVbo{ gl::Buffer::Target::VertexAttributesArray };
    gl::VertexArray markerVao;

    gl::UniformBuffer<scene::Camera::GpuData> cameraUbo;                  // binding 0
    gl::UniformBuffer<scene::AmbientLight::GpuData> ambientUbo;           // binding 1
    gl::UniformBuffer<scene::DirectionalLight::GpuData> dirLightUbo;      // binding 2
    gl::UniformBuffer<SpotLightSpaceUBO> spotSpaceUbo;                    // binding 3
    gl::ShaderStorageBuffer<scene::PunctualLight::GpuData> spotBlockSsbo; // binding 4

    GLuint shadowArrayId = 0;
    GLuint shadowFboId = 0;
    gl::Sampler shadowSampler;

    scene::OrbitCamera orbitCamera;

    bool middleDown = false;
    bool rightDown = false;
    bool hasMouse = false;
    int lastMouseX = 0;
    int lastMouseY = 0;

    float time = 0.f;
    lmnk::samples::Clock clock;
    bool ready = false;
};

int main()
{
    std::optional<Scene> scene;

    return lmnk::samples::run(
        { "Lumenika - spot shadow", 1024, 768, 4, 5 },

        // onInit
        [&] {
            scene.emplace();

            // Shaders
            scene->prog = gl::ShaderProgram::fromSources(
                { { gl::ShaderProgram::Stage::Vertex, VERT_SRC }, { gl::ShaderProgram::Stage::Fragment, FRAG_SRC } });
            if (!scene->prog.isValid())
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: spotShadow::main(): main shader pipeline initialization failed\n");
            }

            scene->depthProg =
                gl::ShaderProgram::fromSources({ { gl::ShaderProgram::Stage::Vertex, DEPTH_VERT_SRC },
                                                 { gl::ShaderProgram::Stage::Fragment, DEPTH_FRAG_SRC } });
            if (!scene->depthProg.isValid())
            {
                std::fprintf(
                    stderr, "[lumenika::samples] WARNING: spotShadow::main(): depth shader initialization failed\n");
            }

            scene->unlitProg =
                gl::ShaderProgram::fromSources({ { gl::ShaderProgram::Stage::Vertex, UNLIT_VERT_SRC },
                                                 { gl::ShaderProgram::Stage::Fragment, UNLIT_FRAG_SRC } });
            if (!scene->unlitProg.isValid())
            {
                std::fprintf(
                    stderr, "[lumenika::samples] WARNING: spotShadow::main(): unlit shader initialization failed\n");
            }

            // Geometry
            scene->cubeVao.bind();
            scene->cubeVbo.setData(CUBE_VERTICES, sizeof(CUBE_VERTICES));
            scene->cubeVao.setVertexLayout({ gfx::VertexLayout::Type::Float3, gfx::VertexLayout::Type::Float3 });
            scene->cubeVao.unbind();

            scene->planeVao.bind();
            scene->planeVbo.setData(PLANE_VERTICES, sizeof(PLANE_VERTICES));
            scene->planeVao.setVertexLayout({ gfx::VertexLayout::Type::Float3, gfx::VertexLayout::Type::Float3 });
            scene->planeVao.unbind();

            scene->markerVao.bind();
            scene->markerVbo.setData(CUBE_VERTICES, sizeof(CUBE_VERTICES));
            scene->markerVao.setVertexLayout({ gfx::VertexLayout::Type::Float3, gfx::VertexLayout::Type::Float3 });
            scene->markerVao.unbind();

            // Shadow map texture sampler
            if (scene->prog.isValid())
            {
                scene->prog.bind();
                scene->prog.setUniform("uShadowMaps", 4);
                scene->prog.setUniform("uShininess", 64.0f);
                gl::ShaderProgram::unbind();
            }

            // Shadow maps: one GL_TEXTURE_2D_ARRAY, one depth layer per shadow-casting spot light
            const auto& funcs = gl::Context::current().functions();
            funcs.glGenTextures(1, &scene->shadowArrayId);
            funcs.glBindTexture(gl::TEXTURE_2D_ARRAY, scene->shadowArrayId);
            funcs.glTexStorage3D(
                gl::TEXTURE_2D_ARRAY, 1, gl::DEPTH_COMPONENT32F, SHADOW_RES, SHADOW_RES, MAX_SHADOW_CASTERS);
            funcs.glBindTexture(gl::TEXTURE_2D_ARRAY, 0);

            funcs.glGenFramebuffers(1, &scene->shadowFboId);
            funcs.glBindFramebuffer(gl::FRAMEBUFFER, scene->shadowFboId);
            funcs.glDrawBuffer(gl::NONE);
            funcs.glReadBuffer(gl::NONE);
            bool shadowFboComplete = true;
            for (int i = 0; i < MAX_SHADOW_CASTERS; ++i)
            {
                funcs.glFramebufferTextureLayer(gl::FRAMEBUFFER, gl::DEPTH_ATTACHMENT, scene->shadowArrayId, 0, i);
                if (funcs.glCheckFramebufferStatus(gl::FRAMEBUFFER) != gl::FRAMEBUFFER_COMPLETE)
                {
                    shadowFboComplete = false;
                }
            }
            funcs.glBindFramebuffer(gl::FRAMEBUFFER, 0);

            scene->shadowSampler = gl::Sampler::create({ .minFilter = gl::Sampler::Filter::Nearest,
                                                         .magFilter = gl::Sampler::Filter::Nearest,
                                                         .wrapS = gl::Sampler::Wrap::ClampToEdge,
                                                         .wrapT = gl::Sampler::Wrap::ClampToEdge,
                                                         .wrapR = gl::Sampler::Wrap::ClampToEdge,
                                                         .compareMode = gl::Sampler::CompareMode::None });

            // Ambient UBO
            const auto ambGpu = scene::AmbientLight::toGpuData(math::Vec3{ 0.15f, 0.15f, 0.15f }, 1.0f);
            scene->ambientUbo.upload(ambGpu);
            scene->ambientUbo.bind(gfx::UboBindings::AMBIENT_LIGHT_BLOCK);

            // Directional light UBO
            scene::DirectionalLight dirLight{};
            dirLight.color[0] = 0.6f;
            dirLight.color[1] = 0.6f;
            dirLight.color[2] = 0.6f;
            dirLight.intensity = 0.5f;
            dirLight.direction[0] = -0.4f;
            dirLight.direction[1] = -0.8f;
            dirLight.direction[2] = -0.4f;
            const auto dirGpu = dirLight.toGpuData();
            scene->dirLightUbo.upload(dirGpu);
            scene->dirLightUbo.bind(gfx::UboBindings::DIRECTIONAL_LIGHT_BLOCK);

            // Spot light space UBO
            scene->spotSpaceUbo.bind(gfx::UboBindings::SHADOW_MATRICES_BLOCK);

            // Spot light block SSBO: allocate storage for SPOT_COUNT lights up front,
            // onRender() only needs to setSubData per frame afterwards.
            const std::vector<scene::PunctualLight::GpuData> initialSpotData(SPOT_COUNT);
            scene->spotBlockSsbo.upload(initialSpotData.data(), initialSpotData.size());
            scene->spotBlockSsbo.bind(gfx::SsboBindings::PUNCTUAL_LIGHTS_BLOCK);

            // Camera UBO
            scene->cameraUbo.bind(gfx::UboBindings::CAMERA_BLOCK);

            scene->orbitCamera.target[0] = 0.f;
            scene->orbitCamera.target[1] = 0.f;
            scene->orbitCamera.target[2] = 0.f;
            scene->orbitCamera.distance = 7.f;
            scene->orbitCamera.azimuth = 0.5f;
            scene->orbitCamera.elevation = 0.45f;

            scene->ready = scene->prog.isValid() && scene->depthProg.isValid() && scene->unlitProg.isValid() &&
                           scene->shadowArrayId != 0 && scene->shadowFboId != 0 && shadowFboComplete &&
                           scene->shadowSampler.isValid() && scene->cameraUbo.isValid() &&
                           scene->ambientUbo.isValid() && scene->dirLightUbo.isValid() &&
                           scene->spotSpaceUbo.isValid() && scene->spotBlockSsbo.isValid();
            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: spotShadow::main(): initialization incomplete, rendering disabled\n");
            }
        },

        // onRender
        [&](int width, int height) {
            if (!scene || !scene->ready)
            {
                return;
            }

            const auto& funcs = gl::Context::current().functions();
            funcs.glEnable(gl::DEPTH_TEST);
            funcs.glDepthMask(true);
            funcs.glDisable(gl::BLEND);
            funcs.glEnable(gl::CULL_FACE);
            funcs.glFrontFace(gl::CCW);

            const float dt = scene->clock.tick();
            scene->time += dt;

            // Cube
            math::Mat4 cubeModel;
            math::mat4Translate(cubeModel, 0.f, 0.5001f, 0.f);

            // Plane
            math::Mat4 planeModel;
            math::mat4Translate(planeModel, 0.f, 0.f, 0.f);

            scene::SpotLight spots[SPOT_COUNT];
            float spotPx[SPOT_COUNT], spotPy[SPOT_COUNT], spotPz[SPOT_COUNT];
            float spotDx[SPOT_COUNT], spotDy[SPOT_COUNT], spotDz[SPOT_COUNT];
            for (int i = 0; i < SPOT_COUNT; ++i)
            {
                const float phase = scene->time * 0.4f +
                                    static_cast<float>(i) * (2.f * static_cast<float>(std::numbers::pi) / SPOT_COUNT);
                spotPx[i] = std::cos(phase) * SPOT_ORBIT_RADIUS;
                spotPy[i] = SPOT_HEIGHT;
                spotPz[i] = std::sin(phase) * SPOT_ORBIT_RADIUS;

                const float dx = -spotPx[i];
                const float dy = -spotPy[i] * 0.8f;
                const float dz = -spotPz[i];
                const float len = std::sqrt(dx * dx + dy * dy + dz * dz);
                spotDx[i] = dx / len;
                spotDy[i] = dy / len;
                spotDz[i] = dz / len;

                const float hue = static_cast<float>(i) / static_cast<float>(SPOT_COUNT);
                const float r = 0.5f + 0.5f * std::cos(2.f * static_cast<float>(std::numbers::pi) * hue);
                const float g = 0.5f + 0.5f * std::cos(2.f * static_cast<float>(std::numbers::pi) * (hue + 1.f / 3.f));
                const float b = 0.5f + 0.5f * std::cos(2.f * static_cast<float>(std::numbers::pi) * (hue + 2.f / 3.f));

                spots[i] = scene::SpotLight::create(
                    spotPx[i],
                    spotPy[i],
                    spotPz[i],
                    spotDx[i],
                    spotDy[i],
                    spotDz[i],
                    r,
                    g,
                    b,
                    SPOT_INTENSITY,
                    SPOT_INNER_ANGLE,
                    SPOT_OUTER_ANGLE,
                    SPOT_RADIUS,
                    SHADOW_FAR,
                    SHADOW_NEAR);
            }

            math::Mat4 lsm[SPOT_COUNT];
            SpotLightSpaceUBO spotSpaceData{};
            spotSpaceData.count = SPOT_COUNT;
            scene::PunctualLight::GpuData spotLightsData[SPOT_COUNT];
            for (int i = 0; i < SPOT_COUNT; ++i)
            {
                buildSpotLightSpaceMatrix(lsm[i], spotPx[i], spotPy[i], spotPz[i], spotDx[i], spotDy[i], spotDz[i]);
                for (int j = 0; j < 16; ++j)
                {
                    spotSpaceData.lsm[i][j] = lsm[i].data()[j];
                }
                spotLightsData[i] = spots[i].toGpuData();
            }
            scene->spotSpaceUbo.upload(spotSpaceData);
            scene->spotSpaceUbo.bind(gfx::UboBindings::SHADOW_MATRICES_BLOCK);
            scene->spotBlockSsbo.upload(spotLightsData, 0, SPOT_COUNT);
            scene->spotBlockSsbo.bind(gfx::SsboBindings::PUNCTUAL_LIGHTS_BLOCK);

            // Depth passes: render into the shadow array, one layer per spot light
            scene->depthProg.bind();
            funcs.glColorMask(false, false, false, false);
            funcs.glEnable(gl::POLYGON_OFFSET_FILL);
            funcs.glPolygonOffset(2.0f, 4.0f);

            funcs.glBindFramebuffer(gl::FRAMEBUFFER, scene->shadowFboId);
            funcs.glViewport(0, 0, SHADOW_RES, SHADOW_RES);

            for (int i = 0; i < SPOT_COUNT; ++i)
            {
                funcs.glFramebufferTextureLayer(gl::FRAMEBUFFER, gl::DEPTH_ATTACHMENT, scene->shadowArrayId, 0, i);
                funcs.glClear(gl::DEPTH_BUFFER_BIT);

                scene->depthProg.setUniformMat4("uLightSpaceMatrix", lsm[i].data());

                // Cube
                scene->depthProg.setUniformMat4("uModel", cubeModel.data());
                scene->cubeVao.bind();
                funcs.glDrawArrays(gl::TRIANGLES, 0, 36);

                // Floor (no face culling)
                funcs.glDisable(gl::CULL_FACE);
                scene->depthProg.setUniformMat4("uModel", planeModel.data());
                scene->planeVao.bind();
                funcs.glDrawArrays(gl::TRIANGLES, 0, 6);
                funcs.glEnable(gl::CULL_FACE);
            }

            funcs.glBindFramebuffer(gl::FRAMEBUFFER, 0);
            funcs.glDisable(gl::POLYGON_OFFSET_FILL);
            funcs.glColorMask(true, true, true, true);

            // Color pass
            const float aspect = height > 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.f;
            const auto gpuCam = scene->orbitCamera.toGpuData(0.785f, aspect, 0.1f, 100.f);
            scene->cameraUbo.upload(gpuCam);
            scene->cameraUbo.bind(gfx::UboBindings::CAMERA_BLOCK);

            funcs.glViewport(0, 0, width, height);
            funcs.glClearColor(0.05f, 0.06f, 0.10f, 1.0f);
            funcs.glClear(gl::COLOR_BUFFER_BIT | gl::DEPTH_BUFFER_BIT);

            {
                funcs.glActiveTexture(gl::TEXTURE4);
                funcs.glBindTexture(gl::TEXTURE_2D_ARRAY, scene->shadowArrayId);
                scene->shadowSampler.bind(4);
            }

            scene->prog.bind();
            const math::Vec3 specColor{ 1.0f, 1.0f, 1.0f };
            scene->prog.setUniformVec3("uSpecularColor", specColor.data());

            // Cube
            {
                const math::Vec3 diffuse{ 0.95f, 0.55f, 0.25f };
                scene->prog.setUniformVec3("uDiffuseColor", diffuse.data());
                scene->prog.setUniformMat4("uModel", cubeModel.data());
                math::Mat3 n;
                math::mat3InverseTranspose(n, cubeModel);
                scene->prog.setUniformMat3("uNormalMatrix", n.data());
                scene->cubeVao.bind();
                funcs.glDrawArrays(gl::TRIANGLES, 0, 36);
            }

            // Floor
            {
                const math::Vec3 diffuse{ 0.35f, 0.40f, 0.45f };
                scene->prog.setUniformVec3("uDiffuseColor", diffuse.data());
                scene->prog.setUniformVec3("uSpecularColor", specColor.data());
                funcs.glDisable(gl::CULL_FACE);
                scene->planeVao.bind();

                scene->prog.setUniformMat4("uModel", planeModel.data());
                math::Mat3 nf;
                math::mat3InverseTranspose(nf, planeModel);
                scene->prog.setUniformMat3("uNormalMatrix", nf.data());
                funcs.glDrawArrays(gl::TRIANGLES, 0, 6);
                funcs.glEnable(gl::CULL_FACE);
            }

            // Spot light markers (unlit)
            scene->unlitProg.bind();
            for (int i = 0; i < SPOT_COUNT; ++i)
            {
                math::Mat4 markerTrans, markerScale, markerModel;
                math::mat4Translate(markerTrans, spotPx[i], spotPy[i], spotPz[i]);
                math::mat4Scale(markerScale, SPOT_MARKER_SCALE, SPOT_MARKER_SCALE, SPOT_MARKER_SCALE);
                math::mat4Mul(markerModel, markerTrans, markerScale);
                scene->unlitProg.setUniformMat4("uModel", markerModel.data());

                const math::Vec3 emissive{ spots[i].color[0], spots[i].color[1], spots[i].color[2] };
                scene->unlitProg.setUniformVec3("uEmissiveColor", emissive.data());

                scene->markerVao.bind();
                funcs.glDrawArrays(gl::TRIANGLES, 0, 36);
            }
            scene->markerVao.unbind();

            gl::Sampler::unbind(4);
            funcs.glActiveTexture(gl::TEXTURE4);
            funcs.glBindTexture(gl::TEXTURE_2D_ARRAY, 0);
            gl::ShaderProgram::unbind();
        },

        // onShutdown
        [&] {
            if (scene)
            {
                const auto& funcs = gl::Context::current().functions();
                if (scene->shadowFboId != 0)
                {
                    funcs.glDeleteFramebuffers(1, &scene->shadowFboId);
                }
                if (scene->shadowArrayId != 0)
                {
                    funcs.glDeleteTextures(1, &scene->shadowArrayId);
                }
            }
            scene.reset();
        },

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
