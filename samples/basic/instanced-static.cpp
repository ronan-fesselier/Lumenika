#include "app/App.h"
#include "app/ObjLoader.h"
#include "app/TextureLoader.h"

#include <lumenika/Lumenika.h>

#include <embedded_objects.h>

#include <algorithm>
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

// Blinn-Phong shader driven by per-instance mat4 + color, with an optional diffuse texture.
//
// Instance transforms are fixed at init time: one StaticDraw upload, then only draw calls per
// frame. This is where instancing shows its biggest win over per-object draw calls. See
// instanced-dynamic.cpp for the per-frame update case (setSubData path).
//
// Meshes use 4 per-vertex attributes (position, normal, uv, tangent):
//   location 0: vec3 position
//   location 1: vec3 normal
//   location 2: vec2 uv
//   location 3: vec4 tangent   (not used in this shader, VAO still sets it up)
//
// Per-instance data starts at location 4, past the mesh's own attribute count:
//   locations 4-7 : mat4 columns (4 × vec4, divisor = 1)
//   location  8   : vec3 color   (divisor = 1)
//   locations 9-11: normal matrix columns (3 × vec3, divisor = 1)

static constexpr const char* VERT_SRC = R"glsl(
    #version 450 core

    layout(location = 0) in vec3 aPosition;
    layout(location = 1) in vec3 aNormal;
    layout(location = 2) in vec2 aUV;

    layout(location = 4)  in vec4 aInstCol0;
    layout(location = 5)  in vec4 aInstCol1;
    layout(location = 6)  in vec4 aInstCol2;
    layout(location = 7)  in vec4 aInstCol3;
    layout(location = 8)  in vec3 aInstColor;
    layout(location = 9)  in vec3 aInstNormCol0;
    layout(location = 10) in vec3 aInstNormCol1;
    layout(location = 11) in vec3 aInstNormCol2;

    layout(std140, binding = 0) uniform CameraBlock {
        mat4 view;
        mat4 proj;
        mat4 viewProj;
        vec3 position;
        float _pad0;
        vec3 direction;
        float _pad1;
    } camera;

    out vec3 vFragPosWS;
    out vec3 vNormalWS;
    out vec2 vUV;
    out vec3 vColor;

    void main()
    {
        mat4 model        = mat4(aInstCol0, aInstCol1, aInstCol2, aInstCol3);
        mat3 normalMatrix = mat3(aInstNormCol0, aInstNormCol1, aInstNormCol2);

        vec4 worldPos = model * vec4(aPosition, 1.0);
        gl_Position   = camera.viewProj * worldPos;
        vFragPosWS    = worldPos.xyz;
        vNormalWS     = normalMatrix * aNormal;
        vUV           = aUV;
        vColor        = aInstColor;
    }
)glsl";

static constexpr const char* FRAG_SRC = R"glsl(
    #version 450 core

    in vec3 vFragPosWS;
    in vec3 vNormalWS;
    in vec2 vUV;
    in vec3 vColor;

    layout(std140, binding = 0) uniform CameraBlock {
        mat4 view;
        mat4 proj;
        mat4 viewProj;
        vec3 position;
        float _pad0;
        vec3 direction;
        float _pad1;
    } camera;

    layout(std140, binding = 1) uniform AmbientLightBlock {
        vec4 colorIntensity;
    } ambient;

    layout(std140, binding = 2) uniform DirectionalLightBlock {
        vec4 direction;
        vec4 colorIntensity;
    } dirLight;

    uniform sampler2D uDiffuseMap;
    uniform int uHasTexture;

    out vec4 fragColor;

    void main()
    {
        vec3 N = normalize(vNormalWS);
        vec3 L = normalize(-dirLight.direction.xyz);
        vec3 V = normalize(camera.position - vFragPosWS);
        vec3 H = normalize(L + V);

        float diff = max(dot(N, L), 0.0);
        float spec = pow(max(dot(N, H), 0.0), 64.0);

        vec3 baseColor = (uHasTexture != 0) ? texture(uDiffuseMap, vUV).rgb : vColor;

        vec3 ambientColor = ambient.colorIntensity.rgb * ambient.colorIntensity.w;
        vec3 lightColor   = dirLight.colorIntensity.rgb * dirLight.colorIntensity.w;

        vec3 color = ambientColor * baseColor
                   + diff * lightColor * baseColor
                   + spec * lightColor * vec3(1.0);

        fragColor = vec4(color, 1.0);
    }
)glsl";

// Per-instance data uploaded as a flat struct into the instance VBO
// Layout: mat4 (4 × Float4 = 64 bytes) + vec3 color (Float3 = 12 bytes)
//       + mat3 normal matrix (3 × Float3 = 36 bytes) = 112 bytes/instance
// Must match the VertexLayout passed to setInstanceData
struct InstanceData
{
    float mat[16]; // column-major model matrix
    float color[3];
    float normalMat[9]; // column-major inverse-transpose of upper-left 3x3
};
static_assert(sizeof(InstanceData) == 112, "InstanceData must be 112 bytes");

static constexpr int INSTANCE_COUNT = 100000;
static constexpr float RING_RADIUS = 150.0f;
static constexpr float RING_OFFSET = 25.0f;
static constexpr float ASTEROID_SCALE_MIN = 0.05f;
static constexpr float ASTEROID_SCALE_MAX = 0.25f;
static constexpr float PLANET_RADIUS = 8.0f;

struct Scene
{
    gl::ShaderProgram prog;
    gl::Mesh rockMesh;
    gl::Mesh planetMesh;
    gl::Texture2D rockTexture;

    gl::UniformBuffer<scene::Camera::GpuData> cameraUbo;
    gl::UniformBuffer<scene::AmbientLight::GpuData> ambientUbo;
    gl::UniformBuffer<scene::DirectionalLight::GpuData> directionalUbo;

    scene::OrbitCamera orbitCamera;

    bool middleDown = false;
    bool rightDown = false;
    bool hasMouse = false;
    int lastMouseX = 0;
    int lastMouseY = 0;

    bool ready = false;
};

int main()
{
    std::optional<Scene> scene;

    return lmnk::samples::run(
        { "Lumenika - instanced (static)", 800, 600, 4, 5 },

        // onInit
        [&] {
            scene.emplace();

            scene->prog = gl::ShaderProgram::fromSources(
                { { gl::ShaderProgram::Stage::Vertex, VERT_SRC }, { gl::ShaderProgram::Stage::Fragment, FRAG_SRC } });
            if (!scene->prog.isValid())
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: instanced-static::main(): shader pipeline initialization failed\n");
            }

            if (const auto* objRes = smp::models::find("obj/rock/rock.obj"))
            {
                const std::string_view objText = objRes->str();
                if (const auto meshData = smp::ObjLoader::fromSource(objText))
                {
                    scene->rockMesh = gl::Mesh::create(*meshData);
                }
            }
            if (!scene->rockMesh.isValid())
            {
                std::fprintf(stderr, "[lumenika::samples] WARNING: instanced-static::main(): rock.obj load failed\n");
            }

            scene->rockTexture = smp::loadEmbeddedTexture("obj/rock/rock.png", true, true);
            if (!scene->rockTexture.isValid())
            {
                std::fprintf(stderr, "[lumenika::samples] WARNING: instanced-static::main(): rock.png load failed\n");
            }

            scene->planetMesh = gl::Mesh::create(gfx::Primitive::uvSphere(32, 48));
            if (!scene->planetMesh.isValid())
            {
                std::fprintf(
                    stderr, "[lumenika::samples] WARNING: instanced-static::main(): planet mesh creation failed\n");
            }
            if ((scene->rockMesh.isValid() && !scene->rockMesh.isIndexed()) ||
                (scene->planetMesh.isValid() && !scene->planetMesh.isIndexed()))
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: instanced-static::main(): meshes must be indexed for this "
                    "sample\n");
            }

            scene->cameraUbo.bind(0);
            scene->ambientUbo.bind(1);
            scene->directionalUbo.bind(2);

            scene->orbitCamera.target[0] = 0.f;
            scene->orbitCamera.target[1] = 0.f;
            scene->orbitCamera.target[2] = 0.f;
            scene->orbitCamera.distance = 110.f;

            scene->ready = scene->prog.isValid() && scene->rockMesh.isValid() && scene->rockMesh.isIndexed() &&
                           scene->rockTexture.isValid() && scene->planetMesh.isValid() && scene->planetMesh.isIndexed();
            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: instanced-static::main(): initialization incomplete, rendering "
                    "disabled\n");
                return;
            }

            // Build per-instance data once: fixed transform + color per asteroid, no further
            // per-frame updates. This is the single StaticDraw upload instancing is meant for.
            std::vector<InstanceData> instances;
            instances.reserve(INSTANCE_COUNT);

            std::mt19937 rng{ 1337u };
            std::uniform_real_distribution<float> offsetDist(-RING_OFFSET, RING_OFFSET);
            std::uniform_real_distribution<float> scaleDist(ASTEROID_SCALE_MIN, ASTEROID_SCALE_MAX);
            std::uniform_real_distribution<float> rotationDist(0.0f, 2.0f * std::numbers::pi_v<float>);

            for (int i = 0; i < INSTANCE_COUNT; ++i)
            {
                const float angle =
                    static_cast<float>(i) / static_cast<float>(INSTANCE_COUNT) * 2.0f * std::numbers::pi_v<float>;
                const float px = std::sin(angle) * RING_RADIUS + offsetDist(rng);
                const float py = offsetDist(rng) * 0.4f;
                const float pz = std::cos(angle) * RING_RADIUS + offsetDist(rng);
                const float scaleAmount = scaleDist(rng);
                const float rotationX = rotationDist(rng);
                const float rotationY = rotationDist(rng);
                const float rotationZ = rotationDist(rng);

                math::Mat4 t;
                math::Mat4 rx;
                math::Mat4 ry;
                math::Mat4 rz;
                math::Mat4 s;
                math::mat4Translate(t, px, py, pz);
                math::mat4RotateX(rx, rotationX);
                math::mat4RotateY(ry, rotationY);
                math::mat4RotateZ(rz, rotationZ);
                math::mat4Scale(s, scaleAmount, scaleAmount, scaleAmount);

                math::Mat4 rxy;
                math::mat4Mul(rxy, rx, ry);
                math::Mat4 r;
                math::mat4Mul(r, rxy, rz);
                math::Mat4 rs;
                math::mat4Mul(rs, r, s);
                math::Mat4 modelMat;
                math::mat4Mul(modelMat, t, rs);

                InstanceData inst{};
                std::copy_n(modelMat.data(), 16, inst.mat);

                math::Mat3 nm;
                math::mat3InverseTranspose(nm, modelMat);
                std::copy_n(nm.data(), 9, inst.normalMat);

                // color left zero-initialized: the rock mesh always samples uDiffuseMap, vColor is unused
                instances.push_back(inst);
            }

            scene->rockMesh.setInstanceData(
                instances.data(),
                instances.size() * sizeof(InstanceData),
                { gfx::VertexLayout::Type::Float4,
                  gfx::VertexLayout::Type::Float4,
                  gfx::VertexLayout::Type::Float4,
                  gfx::VertexLayout::Type::Float4,
                  gfx::VertexLayout::Type::Float3,
                  gfx::VertexLayout::Type::Float3,
                  gfx::VertexLayout::Type::Float3,
                  gfx::VertexLayout::Type::Float3 },
                4, // firstLocation
                gl::Buffer::Usage::StaticDraw);

            // Planet: a single instance drawn through the same instanced mesh/shader path
            InstanceData planetInst{};
            math::Mat4 planetMat;
            math::mat4Scale(planetMat, PLANET_RADIUS, PLANET_RADIUS, PLANET_RADIUS);
            std::copy_n(planetMat.data(), 16, planetInst.mat);
            math::Mat3 planetNormalMat;
            math::mat3InverseTranspose(planetNormalMat, planetMat);
            std::copy_n(planetNormalMat.data(), 9, planetInst.normalMat);
            planetInst.color[0] = 0.35f;
            planetInst.color[1] = 0.45f;
            planetInst.color[2] = 0.55f;

            scene->planetMesh.setInstanceData(
                &planetInst,
                sizeof(InstanceData),
                { gfx::VertexLayout::Type::Float4,
                  gfx::VertexLayout::Type::Float4,
                  gfx::VertexLayout::Type::Float4,
                  gfx::VertexLayout::Type::Float4,
                  gfx::VertexLayout::Type::Float3,
                  gfx::VertexLayout::Type::Float3,
                  gfx::VertexLayout::Type::Float3,
                  gfx::VertexLayout::Type::Float3 },
                4, // firstLocation
                gl::Buffer::Usage::StaticDraw);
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
            funcs.glViewport(0, 0, width, height);
            funcs.glClearColor(0.f, 0.f, 0.f, 1.0f);
            funcs.glClear(gl::COLOR_BUFFER_BIT | gl::DEPTH_BUFFER_BIT);

            const auto gpuCam = scene->orbitCamera.toGpuData(
                0.785f, static_cast<float>(width) / static_cast<float>(height), 0.01f, 5000.f);
            scene->cameraUbo.upload(gpuCam);

            scene::AmbientLight ambient;
            ambient.color[0] = ambient.color[1] = ambient.color[2] = 0.15f;
            ambient.intensity = 1.f;
            scene::DirectionalLight dirLight;
            dirLight.direction[0] = -0.5f;
            dirLight.direction[1] = -1.0f;
            dirLight.direction[2] = -0.3f;
            dirLight.color[0] = dirLight.color[1] = dirLight.color[2] = 1.f;
            dirLight.intensity = 1.f;

            scene->ambientUbo.upload(ambient.toGpuData());
            scene->directionalUbo.upload(dirLight.toGpuData());

            scene->prog.bind();

            // Planet: one regular draw through the same instanced attribute layout (a single
            // instance uploaded at init time), solid color, no texture.
            scene->prog.setUniform("uHasTexture", 0);
            scene->planetMesh.bind();
            const auto planetIdxType =
                scene->planetMesh.indexType() == gfx::MeshIndexType::UInt16 ? gl::UNSIGNED_SHORT : gl::UNSIGNED_INT;
            funcs.glDrawElementsInstanced(
                gl::TRIANGLES, static_cast<GLsizei>(scene->planetMesh.indexCount()), planetIdxType, nullptr, 1);
            scene->planetMesh.unbind();

            // Single draw call for all INSTANCE_COUNT asteroids. No per-frame instance upload
            scene->prog.setUniform("uHasTexture", 1);
            scene->prog.setUniform("uDiffuseMap", 0);
            scene->rockTexture.bind(0);
            scene->rockMesh.bind();
            const auto idxType =
                scene->rockMesh.indexType() == gfx::MeshIndexType::UInt16 ? gl::UNSIGNED_SHORT : gl::UNSIGNED_INT;
            funcs.glDrawElementsInstanced(
                gl::TRIANGLES,
                static_cast<GLsizei>(scene->rockMesh.indexCount()),
                idxType,
                nullptr,
                static_cast<GLsizei>(INSTANCE_COUNT));
            scene->rockMesh.unbind();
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
