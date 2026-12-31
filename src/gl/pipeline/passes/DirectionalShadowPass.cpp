#include "lumenika/gl/pipeline/passes/DirectionalShadowPass.h"

#include "lumenika/gfx/pipeline/Bindings.h"
#include "lumenika/gl/core/Context.h"
#include "lumenika/gl/core/GlDefinitions.h"
#include "lumenika/gl/mesh/Mesh.h"
#include "lumenika/gl/pipeline/RenderState.h"
#include "gl/core/ToGl.h"

#include <embedded_shaders.h>

#include <cstdio>
#include <cstring>

namespace lmnk::gl
{

    DirectionalShadowPass::DirectionalShadowPass(std::string name)
        : RenderPass{ std::move(name) }
    {}

    void DirectionalShadowPass::setLightSpaceMatrix(const float m[16]) noexcept
    {
        std::memcpy(m_lightSpaceData.matrix, m, sizeof(m_lightSpaceData.matrix));
    }

    bool DirectionalShadowPass::initialize(RenderResources&)
    {
        const auto* vert = shaders::find("passes/shadow_depth.vert");
        const auto* frag = shaders::find("passes/shadow_depth.frag");
        if (!vert || !frag)
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: DirectionalShadowPass::initialize(): missing embedded shaders\n");
            return false;
        }

        m_depthShader.emplace(ShaderProgram::fromSources(
            { { ShaderProgram::Stage::Vertex, vert->str() }, { ShaderProgram::Stage::Fragment, frag->str() } }));
        if (!m_depthShader->isValid())
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: DirectionalShadowPass::initialize(): failed to compile shader\n");
            m_depthShader.reset();
            return false;
        }

        m_lightSpaceUbo.emplace();
        return m_lightSpaceUbo->isValid();
    }

    void DirectionalShadowPass::setResolution(Texture2DCache& textures, int width, int height)
    {
        if (width <= 0 || height <= 0)
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: DirectionalShadowPass::setResolution(): invalid dimensions\n");
            return;
        }

        if (!m_framebuffer.has_value())
        {
            m_framebuffer.emplace();
        }
        if (!m_framebuffer->isValid())
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: DirectionalShadowPass::setResolution(): framebuffer is invalid\n");
            return;
        }

        Texture2D depthTex = Texture2D::allocate(
            width,
            height,
            { .generateMipmaps = false,
              .minFilter = Texture2D::Filter::Nearest,
              .magFilter = Texture2D::Filter::Nearest,
              .wrapS = Texture2D::Wrap::ClampToEdge,
              .wrapT = Texture2D::Wrap::ClampToEdge,
              .internalFormat = Texture2D::InternalFormat::Depth32F });
        if (!depthTex.isValid())
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: DirectionalShadowPass::setResolution(): depth texture allocation failed\n");
            return;
        }

        const auto& gl = Context::current().functions();
        GLint previousFramebuffer = 0;
        gl.glGetIntegerv(FRAMEBUFFER_BINDING, &previousFramebuffer);

        m_framebuffer->bind();
        m_framebuffer->attachDepthTexture(depthTex);
        gl.glDrawBuffer(NONE);
        gl.glReadBuffer(NONE);
        const bool complete = m_framebuffer->isComplete();
        const char* status = complete ? nullptr : m_framebuffer->statusString();

        gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));

        if (!complete)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: DirectionalShadowPass::setResolution(): framebuffer incomplete: %s, pass "
                "left unconfigured, call setResolution() again\n",
                status);
            if (m_depthOutput.isValid())
            {
                textures.remove(m_depthOutput);
            }
            m_depthOutput = {};
            m_width = 0;
            m_height = 0;
            return;
        }

        if (m_depthOutput.isValid())
        {
            textures.remove(m_depthOutput);
        }
        m_depthOutput = textures.add(std::move(depthTex));
        m_width = width;
        m_height = height;
    }

    void DirectionalShadowPass::begin(RenderResources&)
    {
        if (m_width <= 0 || m_height <= 0 || !m_framebuffer.has_value())
        {
            m_bound = false;
            return;
        }

        const auto& f = Context::current().functions();
        f.glGetIntegerv(VIEWPORT, m_savedViewport);
        f.glGetIntegerv(FRAMEBUFFER_BINDING, &m_savedFramebuffer);

        m_framebuffer->bind();
        m_bound = true;

        f.glViewport(0, 0, m_width, m_height);
        f.glDepthMask(1);
        f.glClear(DEPTH_BUFFER_BIT);
    }

    void DirectionalShadowPass::execute(RenderResources& resources)
    {
        if (!m_depthShader.has_value() || !m_lightSpaceUbo.has_value())
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: DirectionalShadowPass::execute(): pass was not initialized\n");
            return;
        }
        if (m_width <= 0 || m_height <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: DirectionalShadowPass::execute(): resolution was not set\n");
            return;
        }
        if (m_queue.empty())
        {
            return;
        }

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

        m_lightSpaceUbo->upload(m_lightSpaceData);
        m_lightSpaceUbo->bind(gfx::UboBindings::SHADOW_DEPTH_BLOCK);

        m_depthShader->bind();

        const auto& gl = Context::current().functions();
        for (const auto& command : m_queue.commands())
        {
            Mesh* mesh = resources.meshes.get(command.mesh);
            if (!mesh)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: DirectionalShadowPass::execute(): unresolved mesh (%llu), skipping "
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

    void DirectionalShadowPass::end(RenderResources&)
    {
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
