#include "lumenika/gl/pipeline/passes/AxesPass.h"

#include "lumenika/gfx/buffers/VertexLayout.h"
#include "lumenika/gl/core/Context.h"
#include "lumenika/gl/core/GlDefinitions.h"
#include "lumenika/gl/pipeline/RenderState.h"

#include <embedded_shaders.h>

#include <cstdio>

namespace lmnk::gl
{
    AxesPass::AxesPass(std::string name)
        : RenderPass{ std::move(name) }
    {}

    void AxesPass::rebuildGeometry()
    {
        constexpr float GRID_BIAS_Y = 0.001f;
        const float len = m_params.axisLength;

        // clang-format off
        const float vertices[] = {
            // X axis                Red                sign
            -len, GRID_BIAS_Y, 0.0f, 1.0f, 0.0f, 0.0f, -1.0f,
            0.0f, GRID_BIAS_Y, 0.0f, 1.0f, 0.0f, 0.0f, -1.0f,
            0.0f, GRID_BIAS_Y, 0.0f, 1.0f, 0.0f, 0.0f,  1.0f,
             len, GRID_BIAS_Y, 0.0f, 1.0f, 0.0f, 0.0f,  1.0f,

            // Y axis                Green
            0.0f,        -len, 0.0f, 0.0f, 1.0f, 0.0f, -1.0f,
            0.0f,        0.0f, 0.0f, 0.0f, 1.0f, 0.0f, -1.0f,
            0.0f,        0.0f, 0.0f, 0.0f, 1.0f, 0.0f,  1.0f,
            0.0f,         len, 0.0f, 0.0f, 1.0f, 0.0f,  1.0f,

            // Z axis                Blue
            0.0f, GRID_BIAS_Y, -len, 0.0f, 0.0f, 1.0f, -1.0f,
            0.0f, GRID_BIAS_Y, 0.0f, 0.0f, 0.0f, 1.0f, -1.0f,
            0.0f, GRID_BIAS_Y, 0.0f, 0.0f, 0.0f, 1.0f,  1.0f,
            0.0f, GRID_BIAS_Y,  len, 0.0f, 0.0f, 1.0f,  1.0f
        };
        // clang-format on

        m_vbo->bind();
        m_vbo->setData(vertices, sizeof(vertices));

        m_vao->bind();
        m_vao->setVertexLayout({
            gfx::VertexLayout::Type::Float3, // location 0: position
            gfx::VertexLayout::Type::Float3, // location 1: color
            gfx::VertexLayout::Type::Float   // location 2: sign
        });
        m_vao->unbind();
        m_vbo->unbind();

        m_dirty = false;
    }

    bool AxesPass::initialize(RenderResources&)
    {
        const auto* vert = shaders::find("passes/axes.vert");
        const auto* frag = shaders::find("passes/axes.frag");
        if (!vert || !frag)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: AxesPass::initialize(): missing embedded shaders\n");
            return false;
        }

        m_axesShader.emplace(ShaderProgram::fromSources(
            { { ShaderProgram::Stage::Vertex, vert->str() }, { ShaderProgram::Stage::Fragment, frag->str() } }));
        if (!m_axesShader->isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: AxesPass::initialize(): failed to compile shader\n");
            m_axesShader.reset();
            return false;
        }

        m_vao.emplace();
        m_vbo.emplace(Buffer::Target::VertexAttributesArray);
        if (!m_vao->isValid() || !m_vbo->isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: AxesPass::initialize(): VAO/VBO allocation failed\n");
            return false;
        }

        rebuildGeometry();
        return true;
    }

    void AxesPass::begin(RenderResources&)
    {
        m_targetBound = false;
    }

    void AxesPass::execute(RenderResources& resources)
    {
        if (!m_axesShader.has_value() || !m_vao.has_value() || !m_vbo.has_value())
        {
            return;
        }

        if (!m_targetColor.isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: AxesPass::execute(): no target texture set\n");
            return;
        }

        const Texture2D* color = resources.textures2D.get(m_targetColor);
        if (!color)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: AxesPass::execute(): target color handle (%llu) not found\n",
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
                "[lumenika::gl] WARNING: AxesPass::execute(): target framebuffer incomplete: %s\n",
                m_targetFbo->statusString());
            gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(m_savedFramebuffer));
            return;
        }

        gl.glViewport(0, 0, color->width(), color->height());
        m_targetBound = true;

        if (m_dirty)
        {
            rebuildGeometry();
        }

        gfx::RenderState state = gfx::RenderState::transparent();
        state.depthWrite = false;
        state.depthFunc = gfx::RenderState::DepthFunc::LessOrEqual;
        applyRenderState(state);

        m_axesShader->bind();
        m_axesShader->setUniform("uFadeDistance", m_params.fadeDistance);

        m_vao->bind();
        Context::current().functions().glDrawArrays(LINES, 0, 12);
        m_vao->unbind();
    }

    void AxesPass::end(RenderResources&)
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
