#include "lumenika/gl/pipeline/RenderTarget.h"

#include "lumenika/gl/core/Context.h"

#include "gl/core/Platform.h"

#include <cstdio>

namespace lmnk::gl
{
    namespace
    {
        struct DepthAttachment
        {
            Renderbuffer::Format format;
            bool depthStencil = false;
        };

        void setDrawReadBuffer(const Functions& gl, GLenum buffer)
        {
            while (gl.glGetError() != GL_NO_ERROR)
            {
            }

            gl.glDrawBuffer(buffer);
            gl.glReadBuffer(buffer);

            const GLenum err = gl.glGetError();
            if (err != GL_NO_ERROR)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: RenderTarget::resize(): glDrawBuffer/glReadBuffer failed (0x%04X)\n",
                    static_cast<unsigned>(err));
            }
        }

        bool isDepthTextureFormat(Texture2D::InternalFormat format) noexcept
        {
            switch (format)
            {
                case Texture2D::InternalFormat::Depth24:
                case Texture2D::InternalFormat::Depth32F:
                case Texture2D::InternalFormat::Depth24Stencil8:
                    return true;
                default:
                    return false;
            }
        }

        bool isColorTextureFormat(Texture2D::InternalFormat format) noexcept
        {
            switch (format)
            {
                case Texture2D::InternalFormat::RGBA8:
                case Texture2D::InternalFormat::SRGB8_Alpha:
                case Texture2D::InternalFormat::RGBA16F:
                case Texture2D::InternalFormat::RGBA32F:
                    return true;
                default:
                    return false;
            }
        }

        DepthAttachment toRenderbufferDepth(Texture2D::InternalFormat format)
        {
            switch (format)
            {
                case Texture2D::InternalFormat::Depth24:
                    return { Renderbuffer::Format::Depth24, false };
                case Texture2D::InternalFormat::Depth32F:
                    return { Renderbuffer::Format::Depth32F, false };
                case Texture2D::InternalFormat::Depth24Stencil8:
                    return { Renderbuffer::Format::Depth24Stencil8, true };
                default:
                    std::fprintf(
                        stderr,
                        "[lumenika::gl] WARNING: toRenderbufferDepth(): unsupported prevalidated depth format\n");
                    return { Renderbuffer::Format::Depth24, false };
            }
        }
    } // namespace

    void RenderTarget::resize(const Desc& desc)
    {
        if (desc.width <= 0 || desc.height <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: RenderTarget::resize(): invalid dimensions\n");
            return;
        }

        if (!desc.depthOnly && !isColorTextureFormat(desc.colorFormat))
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: RenderTarget::resize(): colorFormat must be a color texture format\n");
            return;
        }

        if (!isDepthTextureFormat(desc.depthFormat))
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: RenderTarget::resize(): depthFormat must be Depth24, Depth32F, or "
                "Depth24Stencil8\n");
            return;
        }

        m_desc = desc;

        const auto& gl = Context::current().functions();

        GLint previousFramebuffer = 0;
        gl.glGetIntegerv(FRAMEBUFFER_BINDING, &previousFramebuffer);

        m_framebuffer.bind();
        m_framebuffer.attachColorTexture(0);
        m_framebuffer.attachDepthTexture(0);
        m_framebuffer.attachDepthRenderbuffer(0);
        m_framebuffer.attachDepthStencilRenderbuffer(0);

        if (desc.depthOnly)
        {
            m_depthRbo.release();

            // Depth-only: Texture2D depth, no color attachment
            m_texture = Texture2D::allocate(
                desc.width,
                desc.height,
                { .generateMipmaps = false,
                  .minFilter = Texture2D::Filter::Nearest,
                  .magFilter = Texture2D::Filter::Nearest,
                  .wrapS = Texture2D::Wrap::ClampToEdge,
                  .wrapT = Texture2D::Wrap::ClampToEdge,
                  .internalFormat = desc.depthFormat });

            if (!m_texture.isValid())
            {
                std::fprintf(
                    stderr, "[lumenika::gl] WARNING: RenderTarget::resize(): depth texture allocation failed\n");
                gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));
                return;
            }

            m_framebuffer.attachDepthTexture(m_texture);
            setDrawReadBuffer(gl, NONE);

            if (!m_framebuffer.isComplete())
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: RenderTarget::resize(): depth-only framebuffer incomplete: %s\n",
                    m_framebuffer.statusString());
            }
        }
        else
        {
            // Color + depth renderbuffer
            m_texture = Texture2D::allocate(
                desc.width,
                desc.height,
                { .generateMipmaps = false,
                  .minFilter = Texture2D::Filter::Linear,
                  .magFilter = Texture2D::Filter::Linear,
                  .wrapS = Texture2D::Wrap::ClampToEdge,
                  .wrapT = Texture2D::Wrap::ClampToEdge,
                  .internalFormat = desc.colorFormat });

            if (!m_texture.isValid())
            {
                std::fprintf(
                    stderr, "[lumenika::gl] WARNING: RenderTarget::resize(): color texture allocation failed\n");
                gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));
                return;
            }

            const DepthAttachment depth = toRenderbufferDepth(desc.depthFormat);
            m_depthRbo.allocate(depth.format, desc.width, desc.height);

            if (!m_depthRbo.isValid())
            {
                std::fprintf(
                    stderr, "[lumenika::gl] WARNING: RenderTarget::resize(): depth renderbuffer allocation failed\n");
                gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));
                return;
            }

            m_framebuffer.attachColorTexture(m_texture);
            if (depth.depthStencil)
            {
                m_framebuffer.attachDepthStencilRenderbuffer(m_depthRbo);
            }
            else
            {
                m_framebuffer.attachDepthRenderbuffer(m_depthRbo);
            }
            setDrawReadBuffer(gl, COLOR_ATTACHMENT0);

            if (!m_framebuffer.isComplete())
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: RenderTarget::resize(): color framebuffer incomplete: %s\n",
                    m_framebuffer.statusString());
            }
        }

        gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));
    }

    void RenderTarget::resize(int width, int height)
    {
        Desc desc = m_desc;
        desc.width = width;
        desc.height = height;
        resize(desc);
    }

    bool RenderTarget::isComplete() const
    {
        const auto& gl = Context::current().functions();

        GLint previousFramebuffer = 0;
        gl.glGetIntegerv(FRAMEBUFFER_BINDING, &previousFramebuffer);

        m_framebuffer.bind();
        const bool complete = m_framebuffer.isComplete();
        gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));

        return complete;
    }
} // namespace lmnk::gl
