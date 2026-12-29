#include "lumenika/gl/pipeline/passes/GridPass.h"

#include "lumenika/gl/core/Context.h"
#include "lumenika/gl/core/GlDefinitions.h"
#include "lumenika/gl/pipeline/RenderState.h"

#include <embedded_shaders.h>

#include <cstdio>

namespace lmnk::gl
{
    GridPass::GridPass(std::string name)
        : RenderPass{ std::move(name) }
    {}

    bool GridPass::initialize(RenderResources&)
    {
        const auto* vert = shaders::find("passes/grid.vert");
        const auto* frag = shaders::find("passes/grid.frag");
        if (!vert || !frag)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: GridPass::initialize(): missing embedded shaders\n");
            return false;
        }

        m_gridShader.emplace(ShaderProgram::fromSources(
            { { ShaderProgram::Stage::Vertex, vert->str() }, { ShaderProgram::Stage::Fragment, frag->str() } }));
        if (!m_gridShader->isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: GridPass::initialize(): failed to compile shader\n");
            m_gridShader.reset();
            return false;
        }

        m_vao.emplace();
        return m_vao->isValid();
    }

    void GridPass::begin(RenderResources&)
    {
        m_targetBound = false;
    }

    void GridPass::execute(RenderResources& resources)
    {
        if (!m_gridShader.has_value() || !m_vao.has_value())
        {
            return;
        }

        if (!m_targetColor.isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: GridPass::execute(): no target texture set\n");
            return;
        }

        const Texture2D* color = resources.textures2D.get(m_targetColor);
        if (!color)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: GridPass::execute(): target color handle (%llu) not found\n",
                static_cast<unsigned long long>(m_targetColor.id));
            return;
        }

        if (!m_targetFbo.has_value())
        {
            m_targetFbo.emplace();
        }

        const auto& gl = Context::current().functions();
        gl.glGetIntegerv(VIEWPORT, m_savedViewport);
        gl.glGetIntegerv(FRAMEBUFFER_BINDING, &m_savedFramebuffer);

        m_targetFbo->bind();
        m_targetFbo->attachColorTexture(*color);
        if (m_targetDepth.isValid())
        {
            if (const Texture2D* depth = resources.textures2D.get(m_targetDepth))
            {
                m_targetFbo->attachDepthTexture(*depth);
            }
        }

        if (!m_targetFbo->isComplete())
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: GridPass::execute(): target framebuffer incomplete: %s\n",
                m_targetFbo->statusString());
            gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(m_savedFramebuffer));
            return;
        }

        gl.glViewport(0, 0, color->width(), color->height());
        m_targetBound = true;

        gfx::RenderState state = gfx::RenderState::transparent();
        state.depthWrite = false;
        state.cullFace = false;
        applyRenderState(state);

        m_gridShader->bind();
        m_gridShader->setUniform("uGridSize", m_params.gridSize);
        m_gridShader->setUniform("uFadeDistance", m_params.fadeDistance);
        m_gridShader->setUniformVec3("uGridColor", m_params.color);

        m_vao->bind();
        Context::current().functions().glDrawArrays(TRIANGLES, 0, 6);
        m_vao->unbind();
    }

    void GridPass::end(RenderResources&)
    {
        if (!m_targetBound)
        {
            return;
        }

        const auto& gl = Context::current().functions();
        gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(m_savedFramebuffer));
        gl.glViewport(m_savedViewport[0], m_savedViewport[1], m_savedViewport[2], m_savedViewport[3]);
        applyRenderState(gfx::RenderState::opaque());
        m_targetBound = false;
    }
} // namespace lmnk::gl
