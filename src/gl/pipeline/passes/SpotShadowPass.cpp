#include "lumenika/gl/pipeline/passes/SpotShadowPass.h"

#include "lumenika/gl/core/Context.h"
#include "lumenika/gl/core/GlDefinitions.h"
#include "lumenika/gl/mesh/Mesh.h"
#include "lumenika/gl/pipeline/RenderState.h"
#include "lumenika/math/Mat4.h"
#include "gl/core/ToGl.h"

#include <embedded_shaders.h>

#include <cmath>
#include <cstdio>
#include <cstring>

namespace lmnk::gl
{
    namespace
    {
        void buildSpotLightSpaceMatrix(float out[16], const scene::SpotLight& spot) noexcept
        {
            const auto dir = math::vec3normalize(spot.direction);

            float upx = 0.0f;
            float upy = 1.0f;
            float upz = 0.0f;
            if (std::abs(dir[1]) > 0.999f)
            {
                upx = 1.0f;
                upy = 0.0f;
            }

            float view[16];
            math::mat4LookAt(
                view,
                spot.position[0],
                spot.position[1],
                spot.position[2],
                spot.position[0] + dir[0],
                spot.position[1] + dir[1],
                spot.position[2] + dir[2],
                upx,
                upy,
                upz);

            const float fovY = 2.0f * spot.outerAngle;
            const float zFar = (spot.shadowFarPlane > 0.0f) ? spot.shadowFarPlane : 50.0f;
            const float zNear = (spot.shadowNearPlane > 0.0f) ? spot.shadowNearPlane : 0.05f;

            float proj[16];
            math::mat4Perspective(proj, fovY, 1.0f, zNear, zFar);
            math::mat4Mul(out, proj, view);
        }
    } // namespace

    SpotShadowPass::SpotShadowPass(std::string name)
        : RenderPass{ std::move(name) }
    {}

    void SpotShadowPass::addLight(const scene::SpotLight& spot) noexcept
    {
        if (m_pendingCount >= MAX_SLOTS)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: SpotShadowPass::addLight(): already at MAX_SPOT_SHADOWS (%d), light "
                "rejected\n",
                MAX_SLOTS);
            return;
        }
        m_pendingLights[static_cast<std::size_t>(m_pendingCount)] = spot;
        ++m_pendingCount;
    }

    gfx::Texture2DHandle SpotShadowPass::depthOutput(int index) const noexcept
    {
        if (index < 0 || index >= MAX_SLOTS)
        {
            return {};
        }
        return m_depthHandles[static_cast<std::size_t>(index)];
    }

    const float* SpotShadowPass::lightSpaceMatrix(int index) const noexcept
    {
        if (index < 0 || index >= MAX_SLOTS)
        {
            return nullptr;
        }
        return m_lightSpaceMatrices[static_cast<std::size_t>(index)];
    }

    bool SpotShadowPass::allocateSlot(int index)
    {
        if (!m_textures)
        {
            return false;
        }

        Texture2D depthTex = Texture2D::allocate(
            m_width,
            m_height,
            { .generateMipmaps = false,
              .minFilter = Texture2D::Filter::Nearest,
              .magFilter = Texture2D::Filter::Nearest,
              .wrapS = Texture2D::Wrap::ClampToEdge,
              .wrapT = Texture2D::Wrap::ClampToEdge,
              .internalFormat = Texture2D::InternalFormat::Depth24 });
        if (!depthTex.isValid())
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: SpotShadowPass::allocateSlot(): depth texture allocation failed (slot "
                "%d)\n",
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
                "[lumenika::gl] WARNING: SpotShadowPass::allocateSlot(): framebuffer is invalid (slot %d)\n",
                index);
            return false;
        }

        const auto& gl = Context::current().functions();
        GLint previousFramebuffer = 0;
        gl.glGetIntegerv(FRAMEBUFFER_BINDING, &previousFramebuffer);

        fbo.bind();
        fbo.attachDepthTexture(depthTex);
        gl.glDrawBuffer(NONE);
        gl.glReadBuffer(NONE);
        const bool complete = fbo.isComplete();
        const char* status = complete ? nullptr : fbo.statusString();

        gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));

        if (!complete)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: SpotShadowPass::allocateSlot(): framebuffer incomplete (slot %d): %s\n",
                index,
                status);
            return false;
        }

        auto& handle = m_depthHandles[static_cast<std::size_t>(index)];
        if (handle.isValid())
        {
            m_textures->remove(handle);
        }
        handle = m_textures->add(std::move(depthTex));
        return true;
    }

    void SpotShadowPass::setResolution(Texture2DCache& textures, int width, int height)
    {
        if (width <= 0 || height <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: SpotShadowPass::setResolution(): invalid dimensions\n");
            return;
        }

        m_textures = &textures;
        if (m_width == width && m_height == height)
        {
            return;
        }
        m_width = width;
        m_height = height;
        m_resolutionDirty = true;
    }

    bool SpotShadowPass::initialize(RenderResources&)
    {
        const auto* vert = shaders::find("passes/shadow_depth.vert");
        const auto* frag = shaders::find("passes/shadow_depth.frag");
        if (!vert || !frag)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: SpotShadowPass::initialize(): missing embedded shaders\n");
            return false;
        }

        m_depthShader.emplace(ShaderProgram::fromSources(
            { { ShaderProgram::Stage::Vertex, vert->str() }, { ShaderProgram::Stage::Fragment, frag->str() } }));
        if (!m_depthShader->isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: SpotShadowPass::initialize(): failed to compile shader\n");
            m_depthShader.reset();
            return false;
        }

        m_lightSpaceUbo.emplace();
        if (!m_lightSpaceUbo->isValid())
        {
            return false;
        }

        if (!m_textures)
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: SpotShadowPass::initialize(): setResolution() must be called first\n");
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

    void SpotShadowPass::begin(RenderResources&)
    {
        if (!m_depthShader.has_value() || !m_lightSpaceUbo.has_value() || !m_textures)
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
            buildSpotLightSpaceMatrix(
                m_lightSpaceMatrices[static_cast<std::size_t>(i)], m_pendingLights[static_cast<std::size_t>(i)]);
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

    void SpotShadowPass::execute(RenderResources& resources)
    {
        if (!m_bound || m_queue.empty() || m_lightCount <= 0)
        {
            return;
        }

        const auto& gl = Context::current().functions();

        for (int i = 0; i < m_lightCount; ++i)
        {
            auto& fbo = *m_framebuffers[static_cast<std::size_t>(i)];
            fbo.bind();
            gl.glViewport(0, 0, m_width, m_height);
            gl.glClear(DEPTH_BUFFER_BIT);

            LightSpaceBlock block;
            std::memcpy(block.matrix, m_lightSpaceMatrices[static_cast<std::size_t>(i)], sizeof(block.matrix));
            m_lightSpaceUbo->upload(block);
            m_lightSpaceUbo->bind(gfx::UboBindings::SHADOW_DEPTH_BLOCK);

            for (const auto& command : m_queue.commands())
            {
                Mesh* mesh = resources.meshes.get(command.mesh);
                if (!mesh)
                {
                    std::fprintf(
                        stderr,
                        "[lumenika::gl] WARNING: SpotShadowPass::execute(): unresolved mesh (%llu), skipping "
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

    void SpotShadowPass::end(RenderResources&)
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
