#include "lumenika/gl/pipeline/passes/PresentPass.h"

#include "lumenika/gl/core/Context.h"
#include "lumenika/gl/core/GlDefinitions.h"
#include "lumenika/gl/pipeline/RenderState.h"

#include <embedded_shaders.h>

#include <algorithm>
#include <cstdio>

namespace lmnk::gl
{
    PresentPass::PresentPass(std::string name)
        : RenderPass{ std::move(name) }
    {}

    bool PresentPass::initialize(RenderResources&)
    {
        const auto* vertRes = shaders::find("fullscreen.vert");
        const auto* fragRes = shaders::find("passes/present.frag");
        if (!vertRes || !fragRes)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: PresentPass::initialize(): missing embedded shaders\n");
            return false;
        }

        m_shader.emplace(ShaderProgram::fromSources(
            { { ShaderProgram::Stage::Vertex, vertRes->str() }, { ShaderProgram::Stage::Fragment, fragRes->str() } }));

        if (!m_shader->isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: PresentPass::initialize(): failed to compile shader\n");
            m_shader.reset();
            return false;
        }

        m_vao.emplace();
        return m_vao->isValid();
    }

    void PresentPass::begin(RenderResources&) {}

    void PresentPass::execute(RenderResources& resources)
    {
        if (!m_inputHandle.isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: PresentPass::execute(): no input texture set\n");
            return;
        }
        if (!m_shader.has_value() || !m_vao.has_value())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: PresentPass::execute(): pass was not initialized\n");
            return;
        }

        Texture2D* inputTex = resources.textures2D.get(m_inputHandle);
        if (!inputTex)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: PresentPass::execute(): unresolved input texture (%llu)\n",
                static_cast<unsigned long long>(m_inputHandle.id));
            return;
        }

        gfx::RenderState state;
        state.depthTest = false;
        state.depthWrite = false;
        state.blend = false;
        state.cullFace = false;
        applyRenderState(state);

        inputTex->bind(0);

        m_shader->bind();
        m_shader->setUniform("uColorInput", 0);
        m_shader->setUniform("uExposure", std::max(m_exposure, 0.001f));
        m_shader->setUniform("uGamma", std::max(m_gamma, 0.001f));
        m_shader->setUniform("uTonemapEnabled", m_tonemapEnabled ? 1 : 0);
        m_shader->setUniform("uGammaEnabled", m_gammaEnabled ? 1 : 0);

        m_vao->bind();
        Context::current().functions().glDrawArrays(TRIANGLES, 0, 3);
        m_vao->unbind();

        Texture2D::unbind(0);
        ShaderProgram::unbind();
    }

    void PresentPass::end(RenderResources&)
    {
        applyRenderState(gfx::RenderState::opaque());
    }
} // namespace lmnk::gl
