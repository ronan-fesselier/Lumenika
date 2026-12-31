#include "lumenika/gl/pipeline/passes/SkyboxPass.h"

#include "lumenika/gl/core/Context.h"
#include "lumenika/gl/core/GlDefinitions.h"
#include "lumenika/gl/core/textures/TextureCube.h"
#include "lumenika/gl/pipeline/RenderResources.h"
#include "lumenika/gl/pipeline/RenderState.h"

#include <embedded_shaders.h>

#include <cstdio>

namespace lmnk::gl
{
    SkyboxPass::SkyboxPass(std::string name)
        : RenderPass{ std::move(name) }
    {}

    bool SkyboxPass::initialize(RenderResources&)
    {
        const auto* vert = shaders::find("passes/skybox.vert");
        const auto* frag = shaders::find("passes/skybox.frag");
        if (!vert || !frag)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: SkyboxPass::initialize(): missing embedded shaders\n");
            return false;
        }

        m_shader.emplace(ShaderProgram::fromSources(
            { { ShaderProgram::Stage::Vertex, vert->str() }, { ShaderProgram::Stage::Fragment, frag->str() } }));
        if (!m_shader->isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: SkyboxPass::initialize(): failed to compile shader\n");
            m_shader.reset();
            return false;
        }

        m_vao.emplace();
        if (!m_vao->isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: SkyboxPass::initialize(): VAO allocation failed\n");
            return false;
        }

        return true;
    }

    void SkyboxPass::begin(RenderResources&)
    {
        m_targetBound = false;
    }

    void SkyboxPass::execute(RenderResources& resources)
    {
        if (!m_shader.has_value() || !m_vao.has_value())
        {
            return;
        }

        if (!m_targetColor.isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: SkyboxPass::execute(): no target texture set\n");
            return;
        }

        const Texture2D* color = resources.textures2D.get(m_targetColor);
        if (!color)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: SkyboxPass::execute(): target color handle (%llu) not found\n",
                static_cast<unsigned long long>(m_targetColor.id));
            return;
        }

        const TextureCube* cubeMap = resources.texturesCube.get(m_cubeMap);
        if (!cubeMap)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: SkyboxPass::execute(): cube map handle not found\n");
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
                "[lumenika::gl] WARNING: SkyboxPass::execute(): target framebuffer incomplete: %s\n",
                m_targetFbo->statusString());
            gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(m_savedFramebuffer));
            return;
        }

        gl.glViewport(0, 0, color->width(), color->height());
        m_targetBound = true;

        gfx::RenderState state = gfx::RenderState::opaque();
        state.depthWrite = false;
        state.depthFunc = gfx::RenderState::DepthFunc::LessOrEqual;
        state.cullFace = false;
        applyRenderState(state);

        m_shader->bind();
        cubeMap->bind(0);
        m_shader->setUniform("uSkybox", 0);

        m_vao->bind();
        gl.glDrawArrays(TRIANGLES, 0, 36);
        m_vao->unbind();

        TextureCube::unbind(0);
        ShaderProgram::unbind();
    }

    void SkyboxPass::end(RenderResources&)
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
