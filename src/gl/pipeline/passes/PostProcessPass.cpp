#include "lumenika/gl/pipeline/passes/PostProcessPass.h"

#include "lumenika/gl/core/Context.h"
#include "lumenika/gl/core/GlDefinitions.h"
#include "lumenika/gl/pipeline/RenderState.h"

#include <embedded_shaders.h>

#include <cstdio>

namespace lmnk::gl
{
    PostProcessPass::PostProcessPass(std::string name)
        : RenderPass{ std::move(name) }
    {}

    void PostProcessPass::setOutputSize(Texture2DCache& textures, int width, int height)
    {
        if (width <= 0 || height <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: PostProcessPass::setOutputSize(): invalid dimensions\n");
            return;
        }

        m_textures = &textures;

        if (!m_framebuffer.has_value())
        {
            m_framebuffer.emplace();
        }
        if (!m_framebuffer->isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: PostProcessPass::setOutputSize(): framebuffer is invalid\n");
            return;
        }

        Texture2D colorTex = Texture2D::allocate(
            width,
            height,
            { .generateMipmaps = false,
              .minFilter = Texture2D::Filter::Linear,
              .magFilter = Texture2D::Filter::Linear,
              .wrapS = Texture2D::Wrap::ClampToEdge,
              .wrapT = Texture2D::Wrap::ClampToEdge,
              .internalFormat = Texture2D::InternalFormat::RGBA8 });
        if (!colorTex.isValid())
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: PostProcessPass::setOutputSize(): color texture allocation failed\n");
            return;
        }

        const auto& gl = Context::current().functions();
        GLint previousFramebuffer = 0;
        gl.glGetIntegerv(FRAMEBUFFER_BINDING, &previousFramebuffer);

        m_framebuffer->bind();
        m_framebuffer->attachColorTexture(colorTex);
        gl.glDrawBuffer(COLOR_ATTACHMENT0);
        gl.glReadBuffer(NONE);
        const bool complete = m_framebuffer->isComplete();
        const char* status = complete ? nullptr : m_framebuffer->statusString();

        gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));

        if (!complete)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: PostProcessPass::setOutputSize(): framebuffer incomplete: %s, pass left "
                "unconfigured, call setOutputSize() again\n",
                status);
            if (m_outputHandle.isValid())
            {
                textures.remove(m_outputHandle);
            }
            m_outputHandle = {};
            m_width = 0;
            m_height = 0;
            return;
        }

        if (m_outputHandle.isValid())
        {
            textures.remove(m_outputHandle);
        }
        m_outputHandle = textures.add(std::move(colorTex));
        m_width = width;
        m_height = height;
    }

    void PostProcessPass::setEffectSource(std::string fragSrc)
    {
        m_pendingFragSrc = std::move(fragSrc);
        m_shaderDirty = true;
    }

    void PostProcessPass::setUniformFloat(std::string_view name, float value)
    {
        m_floatUniforms[std::string{ name }] = value;
    }

    void PostProcessPass::setUniformVec3(std::string_view name, const float v[3])
    {
        m_vec3Uniforms[std::string{ name }] = { v[0], v[1], v[2] };
    }

    bool PostProcessPass::initialize(RenderResources&)
    {
        m_vao.emplace();
        return m_vao->isValid();
    }

    void PostProcessPass::begin(RenderResources&)
    {
        if (m_shaderDirty)
        {
            const auto* vertRes = shaders::find("fullscreen.vert");
            if (!vertRes || m_pendingFragSrc.empty())
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: PostProcessPass::begin(): missing fullscreen.vert or effect source, "
                    "call setEffectSource() with a valid fragment shader\n");
                m_bound = false;
                return;
            }

            m_shader.emplace(ShaderProgram::fromSources({ { ShaderProgram::Stage::Vertex, vertRes->str() },
                                                          { ShaderProgram::Stage::Fragment, m_pendingFragSrc } }));
            if (!m_shader->isValid())
            {
                std::fprintf(
                    stderr, "[lumenika::gl] WARNING: PostProcessPass::begin(): failed to compile effect shader\n");
                m_shader.reset();
                m_bound = false;
                return;
            }

            m_shaderDirty = false;
            m_pendingFragSrc.clear();
            m_pendingFragSrc.shrink_to_fit();
        }

        if (!m_shader.has_value() || !m_vao.has_value() || !m_framebuffer.has_value() || m_width <= 0 || m_height <= 0)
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
    }

    void PostProcessPass::execute(RenderResources& resources)
    {
        if (!m_bound)
        {
            return;
        }
        if (!m_inputHandle.isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: PostProcessPass::execute(): no input texture set\n");
            return;
        }

        Texture2D* inputTex = resources.textures2D.get(m_inputHandle);
        if (!inputTex)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: PostProcessPass::execute(): unresolved input texture (%llu)\n",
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
        for (const auto& [name, value] : m_floatUniforms)
        {
            m_shader->setUniform(name, value);
        }
        for (const auto& [name, value] : m_vec3Uniforms)
        {
            m_shader->setUniformVec3(name, value.data());
        }

        m_vao->bind();
        Context::current().functions().glDrawArrays(TRIANGLES, 0, 3);
        m_vao->unbind();

        Texture2D::unbind(0);
        ShaderProgram::unbind();
    }

    void PostProcessPass::end(RenderResources&)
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
