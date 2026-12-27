#include "app/App.h"
#include "app/Clock.h"

#include <lumenika/Lumenika.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>
#include <vector>

namespace gl = lmnk::gl;
namespace gfx = lmnk::gfx;
namespace scene = lmnk::scene;
namespace math = lmnk::math;

// Blinn-Phong shader driven by per-instance mat4 + color.
//
// Instance data is re-uploaded every frame via setInstanceData (setSubData path, no reallocation)
// since each sphere's height animates with sin(time). See instanced-static.cpp for the case where
// instancing shows its biggest win: a single upload, then draw calls only.
//
// The sphere mesh uses 4 per-vertex attributes (position, normal, uv, tangent):
//   location 0: vec3 position
//   location 1: vec3 normal
//   location 2: vec2 uv        (not used in this shader, VAO still sets it up)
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
    out vec3 vColor;

    void main()
    {
        mat4 model        = mat4(aInstCol0, aInstCol1, aInstCol2, aInstCol3);
        mat3 normalMatrix = mat3(aInstNormCol0, aInstNormCol1, aInstNormCol2);

        vec4 worldPos = model * vec4(aPosition, 1.0);
        gl_Position   = camera.viewProj * worldPos;
        vFragPosWS    = worldPos.xyz;
        vNormalWS     = normalMatrix * aNormal;
        vColor        = aInstColor;
    }
)glsl";

static constexpr const char* FRAG_SRC = R"glsl(
    #version 450 core

    in vec3 vFragPosWS;
    in vec3 vNormalWS;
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

    out vec4 fragColor;

    void main()
    {
        vec3 N = normalize(vNormalWS);
        vec3 L = normalize(-dirLight.direction.xyz);
        vec3 V = normalize(camera.position - vFragPosWS);
        vec3 H = normalize(L + V);

        float diff = max(dot(N, L), 0.0);
        float spec = pow(max(dot(N, H), 0.0), 64.0);

        vec3 ambientColor = ambient.colorIntensity.rgb * ambient.colorIntensity.w;
        vec3 lightColor   = dirLight.colorIntensity.rgb * dirLight.colorIntensity.w;

        vec3 color = ambientColor * vColor
                   + diff * lightColor * vColor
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

static constexpr int GRID_X = 10;
static constexpr int GRID_Z = 10;
static constexpr int INSTANCE_COUNT = GRID_X * GRID_Z;
static constexpr float SPACING = 2.2f;

struct Scene
{
    gl::ShaderProgram prog;
    gl::Mesh sphereMesh;

    gl::UniformBuffer<scene::Camera::GpuData> cameraUbo;
    gl::UniformBuffer<scene::AmbientLight::GpuData> ambientUbo;
    gl::UniformBuffer<scene::DirectionalLight::GpuData> directionalUbo;

    scene::OrbitCamera orbitCamera;

    bool middleDown = false;
    bool rightDown = false;
    bool hasMouse = false;
    int lastMouseX = 0;
    int lastMouseY = 0;

    lmnk::samples::Clock clock;
    float time = 0.f;

    std::vector<InstanceData> instances;
    bool ready = false;
};

int main()
{
    std::optional<Scene> scene;

    return lmnk::samples::run(
        { "Lumenika - instanced (dynamic)", 800, 600, 4, 5 },

        // onInit
        [&] {
            scene.emplace();

            scene->prog = gl::ShaderProgram::fromSources(
                { { gl::ShaderProgram::Stage::Vertex, VERT_SRC }, { gl::ShaderProgram::Stage::Fragment, FRAG_SRC } });
            if (!scene->prog.isValid())
            {
                std::fprintf(
                    stderr, "[lumenika::samples] WARNING: instanced::main(): shader pipeline initialization failed\n");
            }

            scene->sphereMesh = gl::Mesh::create(gfx::Primitive::uvSphere(16, 24));
            if (!scene->sphereMesh.isValid())
            {
                std::fprintf(stderr, "[lumenika::samples] WARNING: instanced::main(): sphere mesh creation failed\n");
            }
            if (scene->sphereMesh.isValid() && !scene->sphereMesh.isIndexed())
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: instanced::main(): sphere mesh must be indexed for this sample\n");
            }

            scene->cameraUbo.bind(0);
            scene->ambientUbo.bind(1);
            scene->directionalUbo.bind(2);

            scene->orbitCamera.target[0] = 0.f;
            scene->orbitCamera.target[1] = 0.f;
            scene->orbitCamera.target[2] = 0.f;
            scene->orbitCamera.distance = 28.f;

            scene->instances.reserve(INSTANCE_COUNT);

            scene->ready = scene->prog.isValid() && scene->sphereMesh.isValid() && scene->sphereMesh.isIndexed();
            if (!scene->ready)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: instanced::main(): initialization incomplete, rendering disabled\n");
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
            funcs.glViewport(0, 0, width, height);
            funcs.glClearColor(0.f, 0.f, 0.f, 1.0f);
            funcs.glClear(gl::COLOR_BUFFER_BIT | gl::DEPTH_BUFFER_BIT);

            const auto gpuCam = scene->orbitCamera.toGpuData(
                0.785f, static_cast<float>(width) / static_cast<float>(height), 0.1f, 200.f);
            scene->cameraUbo.upload(gpuCam);

            scene->time += scene->clock.tick();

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

            // Build per-instance data: one matrix + color per sphere
            scene->instances.clear();

            const float offsetX = (GRID_X - 1) * SPACING * 0.5f;
            const float offsetZ = (GRID_Z - 1) * SPACING * 0.5f;

            for (int z = 0; z < GRID_Z; ++z)
            {
                for (int x = 0; x < GRID_X; ++x)
                {
                    const float px = x * SPACING - offsetX;
                    const float pz = z * SPACING - offsetZ;
                    const float phase = (px + pz) * 0.25f;
                    const float py = 0.5f + std::sin(scene->time * 1.5f + phase) * 0.8f;

                    InstanceData inst{};
                    math::mat4Translate(inst.mat, px, py, pz);

                    math::Mat4 modelMat;
                    std::copy_n(inst.mat, 16, modelMat.data());
                    math::Mat3 nm;
                    math::mat3InverseTranspose(nm, modelMat);
                    std::copy_n(nm.data(), 9, inst.normalMat);

                    // Color: gradient across the grid
                    inst.color[0] = static_cast<float>(x) / (GRID_X - 1);
                    inst.color[1] = static_cast<float>(z) / (GRID_Z - 1);
                    inst.color[2] = 1.f - inst.color[0] * 0.5f;

                    scene->instances.push_back(inst);
                }
            }

            // Stream instance data to GPU: 4 × Float4 (mat4 columns) + Float3 (color)
            // + 3 × Float3 (normal matrix columns), starting at attribute location 4
            scene->sphereMesh.setInstanceData(
                scene->instances.data(),
                scene->instances.size() * sizeof(InstanceData),
                { gfx::VertexLayout::Type::Float4,
                  gfx::VertexLayout::Type::Float4,
                  gfx::VertexLayout::Type::Float4,
                  gfx::VertexLayout::Type::Float4,
                  gfx::VertexLayout::Type::Float3,
                  gfx::VertexLayout::Type::Float3,
                  gfx::VertexLayout::Type::Float3,
                  gfx::VertexLayout::Type::Float3 },
                4); // firstLocation

            // Single draw call for all INSTANCE_COUNT spheres
            scene->prog.bind();
            scene->sphereMesh.bind();
            const auto idxType =
                scene->sphereMesh.indexType() == gfx::MeshIndexType::UInt16 ? gl::UNSIGNED_SHORT : gl::UNSIGNED_INT;
            funcs.glDrawElementsInstanced(
                gl::TRIANGLES,
                static_cast<GLsizei>(scene->sphereMesh.indexCount()),
                idxType,
                nullptr,
                static_cast<GLsizei>(INSTANCE_COUNT));
            scene->sphereMesh.unbind();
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
