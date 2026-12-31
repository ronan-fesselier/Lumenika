#include "lumenika/gl/pipeline/passes/PointShadowPass.h"

#include "lumenika/gl/core/Context.h"
#include "lumenika/gl/core/GlDefinitions.h"
#include "lumenika/gl/mesh/Mesh.h"
#include "lumenika/gl/pipeline/RenderState.h"
#include "lumenika/math/Mat4.h"
#include "gl/core/ToGl.h"

#include <embedded_shaders.h>

#include <cstdio>
#include <cstring>

namespace lmnk::gl
{
    namespace
    {
        constexpr float FACE_TARGETS[6][3] = { { 1.f, 0.f, 0.f },  { -1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f },
                                               { 0.f, -1.f, 0.f }, { 0.f, 0.f, 1.f },  { 0.f, 0.f, -1.f } };
        constexpr float FACE_UPS[6][3] = { { 0.f, -1.f, 0.f }, { 0.f, -1.f, 0.f }, { 0.f, 0.f, 1.f },
                                           { 0.f, 0.f, -1.f }, { 0.f, -1.f, 0.f }, { 0.f, -1.f, 0.f } };

        void buildFaceMatrix(float out[16], const float pos[3], int face, float zNear, float zFar)
        {
            float view[16];
            math::mat4LookAt(
                view,
                pos[0],
                pos[1],
                pos[2],
                pos[0] + FACE_TARGETS[face][0],
                pos[1] + FACE_TARGETS[face][1],
                pos[2] + FACE_TARGETS[face][2],
                FACE_UPS[face][0],
                FACE_UPS[face][1],
                FACE_UPS[face][2]);

            float proj[16];
            math::mat4Perspective(proj, 1.5707963f, 1.0f, zNear, zFar);
            math::mat4Mul(out, proj, view);
        }
    } // namespace

    PointShadowPass::PointShadowPass(std::string name)
        : RenderPass{ std::move(name) }
    {}

    void PointShadowPass::addLight(const scene::PointLight& point) noexcept
    {
        if (m_pendingCount >= MAX_SLOTS)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: PointShadowPass::addLight(): already at MAX_POINT_SHADOWS (%d), light "
                "rejected\n",
                MAX_SLOTS);
            return;
        }
        m_pendingLights[static_cast<std::size_t>(m_pendingCount)] = point;
        ++m_pendingCount;
    }

    gfx::TextureCubeHandle PointShadowPass::depthOutput(int index) const noexcept
    {
        if (index < 0 || index >= MAX_SLOTS)
        {
            return {};
        }
        return m_cubeHandles[static_cast<std::size_t>(index)];
    }

    float PointShadowPass::farPlane(int index) const noexcept
    {
        if (index < 0 || index >= MAX_SLOTS)
        {
            return 0.0f;
        }
        return m_farPlanes[static_cast<std::size_t>(index)];
    }

    bool PointShadowPass::allocateSlot(int index)
    {
        if (!m_textures)
        {
            return false;
        }

        TextureCube cubeTex = TextureCube::allocate(
            m_size,
            { .generateMipmaps = false,
              .minFilter = TextureCube::Filter::Nearest,
              .magFilter = TextureCube::Filter::Nearest,
              .wrapS = TextureCube::Wrap::ClampToEdge,
              .wrapT = TextureCube::Wrap::ClampToEdge,
              .wrapR = TextureCube::Wrap::ClampToEdge,
              .internalFormat = TextureCube::InternalFormat::Depth24 });
        if (!cubeTex.isValid())
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: PointShadowPass::allocateSlot(): cube map allocation failed (slot %d)\n",
                index);
            return false;
        }

        if (!m_framebuffers[static_cast<std::size_t>(index)].has_value())
        {
            m_framebuffers[static_cast<std::size_t>(index)].emplace();
        }
        auto& fbo = *m_framebuffers[static_cast<std::size_t>(index)];
        if (!fbo.isValid())
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: PointShadowPass::allocateSlot(): framebuffer is invalid (slot %d)\n",
                index);
            return false;
        }

        const auto& gl = Context::current().functions();
        GLint previousFramebuffer = 0;
        gl.glGetIntegerv(FRAMEBUFFER_BINDING, &previousFramebuffer);

        fbo.bind();
        fbo.attachDepthCubemap(cubeTex);
        gl.glDrawBuffer(NONE);
        gl.glReadBuffer(NONE);
        const bool complete = fbo.isComplete();
        const char* status = complete ? nullptr : fbo.statusString();

        gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));

        if (!complete)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: PointShadowPass::allocateSlot(): framebuffer incomplete (slot %d): %s\n",
                index,
                status);
            return false;
        }

        auto& handle = m_cubeHandles[static_cast<std::size_t>(index)];
        if (handle.isValid())
        {
            m_textures->remove(handle);
        }
        handle = m_textures->add(std::move(cubeTex));
        return true;
    }

    void PointShadowPass::setResolution(TextureCubeCache& textures, int size)
    {
        if (size <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: PointShadowPass::setResolution(): invalid size\n");
            return;
        }

        m_textures = &textures;
        if (m_size == size)
        {
            return;
        }
        m_size = size;
        m_resolutionDirty = true;
    }

    bool PointShadowPass::initialize(RenderResources&)
    {
        const auto* vert = shaders::find("passes/point_shadow_depth.vert");
        const auto* geom = shaders::find("passes/point_shadow_depth.geom");
        const auto* frag = shaders::find("passes/point_shadow_depth.frag");
        if (!vert || !geom || !frag)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: PointShadowPass::initialize(): missing embedded shaders\n");
            return false;
        }

        m_depthShader.emplace(ShaderProgram::fromSources({ { ShaderProgram::Stage::Vertex, vert->str() },
                                                           { ShaderProgram::Stage::Geometry, geom->str() },
                                                           { ShaderProgram::Stage::Fragment, frag->str() } }));
        if (!m_depthShader->isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: PointShadowPass::initialize(): failed to compile shader\n");
            m_depthShader.reset();
            return false;
        }

        m_shadowDepthUbo.emplace();
        if (!m_shadowDepthUbo->isValid())
        {
            return false;
        }

        if (!m_textures)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: PointShadowPass::initialize(): setResolution() must be called first\n");
            return false;
        }

        bool allOk = true;
        for (int i = 0; i < MAX_SLOTS; ++i)
        {
            allOk = allocateSlot(i) && allOk;
        }
        m_resolutionDirty = false;
        return allOk;
    }

    void PointShadowPass::begin(RenderResources&)
    {
        if (!m_depthShader.has_value() || !m_shadowDepthUbo.has_value() || !m_textures)
        {
            m_bound = false;
            m_lightCount = 0;
            m_pendingCount = 0;
            return;
        }

        if (m_resolutionDirty)
        {
            bool allOk = true;
            for (int i = 0; i < MAX_SLOTS; ++i)
            {
                allOk = allocateSlot(i) && allOk;
            }
            m_resolutionDirty = false;
            if (!allOk)
            {
                m_lightCount = 0;
                m_pendingCount = 0;
                m_bound = false;
                return;
            }
        }

        m_lightCount = m_pendingCount;
        m_pendingCount = 0;

        for (int i = 0; i < m_lightCount; ++i)
        {
            const auto& light = m_pendingLights[static_cast<std::size_t>(i)];
            m_farPlanes[static_cast<std::size_t>(i)] =
                (light.shadowFarPlane > 0.0f) ? light.shadowFarPlane : ((light.radius > 0.0f) ? light.radius : 25.0f);
        }

        const auto& f = Context::current().functions();
        f.glGetIntegerv(VIEWPORT, m_savedViewport);
        f.glGetIntegerv(FRAMEBUFFER_BINDING, &m_savedFramebuffer);
        m_bound = true;

        gfx::RenderState state;
        state.depthTest = true;
        state.depthWrite = true;
        state.cullFace = false;
        state.polygonOffset = true;
        state.polygonOffsetFactor = 2.0f;
        state.polygonOffsetUnits = 4.0f;
        state.colorWriteR = false;
        state.colorWriteG = false;
        state.colorWriteB = false;
        state.colorWriteA = false;
        applyRenderState(state);

        m_depthShader->bind();
    }

    void PointShadowPass::execute(RenderResources& resources)
    {
        if (!m_bound || m_queue.empty() || m_lightCount <= 0)
        {
            return;
        }

        const auto& gl = Context::current().functions();

        for (int i = 0; i < m_lightCount; ++i)
        {
            auto& fbo = *m_framebuffers[static_cast<std::size_t>(i)];
            const auto& light = m_pendingLights[static_cast<std::size_t>(i)];
            const float zNear = (light.shadowNearPlane > 0.0f) ? light.shadowNearPlane : 0.05f;
            const float zFar = m_farPlanes[static_cast<std::size_t>(i)];

            ShadowDepthBlock block{};
            for (int face = 0; face < 6; ++face)
            {
                buildFaceMatrix(block.lightSpaceMatrix[face], light.position, face, zNear, zFar);
            }
            block.lightPosAndFar[0] = light.position[0];
            block.lightPosAndFar[1] = light.position[1];
            block.lightPosAndFar[2] = light.position[2];
            block.lightPosAndFar[3] = zFar;
            m_shadowDepthUbo->upload(block);
            m_shadowDepthUbo->bind(gfx::UboBindings::SHADOW_DEPTH_BLOCK);

            fbo.bind();
            gl.glViewport(0, 0, m_size, m_size);
            gl.glClear(DEPTH_BUFFER_BIT);

            for (const auto& command : m_queue.commands())
            {
                Mesh* mesh = resources.meshes.get(command.mesh);
                if (!mesh)
                {
                    std::fprintf(
                        stderr,
                        "[lumenika::gl] WARNING: PointShadowPass::execute(): unresolved mesh (%llu), skipping "
                        "command\n",
                        static_cast<unsigned long long>(command.mesh.id));
                    continue;
                }

                m_depthShader->setUniformMat4("uModel", command.transform.data());

                mesh->bind();
                const auto idxType = mesh->indexType() == gfx::MeshIndexType::UInt16 ? UNSIGNED_SHORT : UNSIGNED_INT;
                gl.glDrawElements(
                    detail::renderModeToGl(command.mode), static_cast<GLsizei>(mesh->indexCount()), idxType, nullptr);
                mesh->unbind();
            }
        }
    }

    void PointShadowPass::end(RenderResources&)
    {
        m_queue.clear();

        if (!m_bound)
        {
            return;
        }

        const auto& f = Context::current().functions();
        f.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(m_savedFramebuffer));
        f.glViewport(m_savedViewport[0], m_savedViewport[1], m_savedViewport[2], m_savedViewport[3]);
        applyRenderState(gfx::RenderState::opaque());
        m_bound = false;
    }
} // namespace lmnk::gl
