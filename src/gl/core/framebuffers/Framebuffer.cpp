#include "lumenika/gl/core/framebuffers/Framebuffer.h"

#include "lumenika/gl/core/Context.h"

#include "gl/core/Platform.h"

#include <cstdio>

namespace lmnk::gl
{
    Framebuffer::Framebuffer()
    {
        const auto& gl = Context::current().functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        gl.glGenFramebuffers(1, &m_id);
        if (m_id == 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Framebuffer::Framebuffer(): glGenFramebuffers failed\n");
        }
    }

    Framebuffer::~Framebuffer()
    {
        release();
    }

    Framebuffer::Framebuffer(Framebuffer&& other) noexcept
        : m_id{ other.m_id }
    {
        other.m_id = 0;
    }

    Framebuffer& Framebuffer::operator=(Framebuffer&& other) noexcept
    {
        if (this != &other)
        {
            release();
            m_id = other.m_id;
            other.m_id = 0;
        }
        return *this;
    }

    void Framebuffer::bind() const
    {
        if (m_id == 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Framebuffer::bind(): framebuffer is not valid\n");
            return;
        }
        Context::current().functions().glBindFramebuffer(FRAMEBUFFER, m_id);
    }

    void Framebuffer::unbind() const
    {
        Context::current().functions().glBindFramebuffer(FRAMEBUFFER, 0);
    }

    namespace
    {
        void checkFramebufferAttachError(const char* function, GLenum err)
        {
            if (err != GL_NO_ERROR)
            {
                std::fprintf(
                    stderr, "[lumenika::gl] WARNING: %s failed (0x%04X)\n", function, static_cast<unsigned>(err));
            }
        }
    } // namespace

    void Framebuffer::attachColorTexture(GLuint textureId, int attachmentIndex)
    {
        const auto& ctx = Context::current();
        if (attachmentIndex < 0 || attachmentIndex >= ctx.maxColorAttachments())
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Framebuffer::attachColorTexture(): attachmentIndex %d out of "
                "GL_MAX_COLOR_ATTACHMENTS range (%d)\n",
                attachmentIndex,
                ctx.maxColorAttachments());
            return;
        }

        const auto& gl = ctx.functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        gl.glFramebufferTexture2D(
            FRAMEBUFFER,
            static_cast<GLenum>(COLOR_ATTACHMENT0 + static_cast<GLenum>(attachmentIndex)),
            TEXTURE_2D,
            textureId,
            0);

        checkFramebufferAttachError("Framebuffer::attachColorTexture(): glFramebufferTexture2D", gl.glGetError());
    }

    void Framebuffer::attachDepthTexture(GLuint textureId)
    {
        const auto& gl = Context::current().functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        gl.glFramebufferTexture2D(FRAMEBUFFER, DEPTH_ATTACHMENT, TEXTURE_2D, textureId, 0);

        checkFramebufferAttachError("Framebuffer::attachDepthTexture(): glFramebufferTexture2D", gl.glGetError());
    }

    void Framebuffer::attachStencilTexture(GLuint textureId)
    {
        const auto& gl = Context::current().functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        gl.glFramebufferTexture2D(FRAMEBUFFER, STENCIL_ATTACHMENT, TEXTURE_2D, textureId, 0);

        checkFramebufferAttachError("Framebuffer::attachStencilTexture(): glFramebufferTexture2D", gl.glGetError());
    }

    void Framebuffer::attachDepthStencilTexture(GLuint textureId)
    {
        const auto& gl = Context::current().functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        gl.glFramebufferTexture2D(FRAMEBUFFER, DEPTH_STENCIL_ATTACHMENT, TEXTURE_2D, textureId, 0);

        checkFramebufferAttachError(
            "Framebuffer::attachDepthStencilTexture(): glFramebufferTexture2D", gl.glGetError());
    }

    void Framebuffer::attachColorRenderbuffer(GLuint renderbufferId, int attachmentIndex)
    {
        const auto& ctx = Context::current();
        if (attachmentIndex < 0 || attachmentIndex >= ctx.maxColorAttachments())
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Framebuffer::attachColorRenderbuffer(): attachmentIndex %d out of "
                "GL_MAX_COLOR_ATTACHMENTS range (%d)\n",
                attachmentIndex,
                ctx.maxColorAttachments());
            return;
        }

        const auto& gl = ctx.functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        gl.glFramebufferRenderbuffer(
            FRAMEBUFFER,
            static_cast<GLenum>(COLOR_ATTACHMENT0 + static_cast<GLenum>(attachmentIndex)),
            RENDERBUFFER,
            renderbufferId);

        checkFramebufferAttachError(
            "Framebuffer::attachColorRenderbuffer(): glFramebufferRenderbuffer", gl.glGetError());
    }

    void Framebuffer::attachDepthRenderbuffer(GLuint renderbufferId)
    {
        const auto& gl = Context::current().functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        gl.glFramebufferRenderbuffer(FRAMEBUFFER, DEPTH_ATTACHMENT, RENDERBUFFER, renderbufferId);

        checkFramebufferAttachError(
            "Framebuffer::attachDepthRenderbuffer(): glFramebufferRenderbuffer", gl.glGetError());
    }

    void Framebuffer::attachDepthStencilRenderbuffer(GLuint renderbufferId)
    {
        const auto& gl = Context::current().functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        gl.glFramebufferRenderbuffer(FRAMEBUFFER, DEPTH_STENCIL_ATTACHMENT, RENDERBUFFER, renderbufferId);

        checkFramebufferAttachError(
            "Framebuffer::attachDepthStencilRenderbuffer(): glFramebufferRenderbuffer", gl.glGetError());
    }

    void Framebuffer::attachDepthCubeFace(GLuint cubeTexId, int face)
    {
        if (face < 0 || face >= 6)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Framebuffer::attachDepthCubeFace(): face %d must be in [0, 5]\n",
                face);
            return;
        }

        const auto& gl = Context::current().functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        gl.glFramebufferTexture2D(
            FRAMEBUFFER, DEPTH_ATTACHMENT, static_cast<GLenum>(TEXTURE_CUBE_MAP_POSITIVE_X + face), cubeTexId, 0);

        checkFramebufferAttachError("Framebuffer::attachDepthCubeFace(): glFramebufferTexture2D", gl.glGetError());
    }

    void Framebuffer::attachDepthCubemap(GLuint cubeTexId)
    {
        const auto& gl = Context::current().functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        gl.glFramebufferTexture(FRAMEBUFFER, DEPTH_ATTACHMENT, cubeTexId, 0);

        checkFramebufferAttachError("Framebuffer::attachDepthCubemap(): glFramebufferTexture", gl.glGetError());
    }

    void Framebuffer::attachColorTexture(const Texture2D& texture, int attachmentIndex)
    {
        if (!texture.isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Framebuffer::attachColorTexture(): invalid texture\n");
            return;
        }
        attachColorTexture(texture.id(), attachmentIndex);
    }

    void Framebuffer::attachDepthTexture(const Texture2D& texture)
    {
        if (!texture.isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Framebuffer::attachDepthTexture(): invalid texture\n");
            return;
        }
        attachDepthTexture(texture.id());
    }

    void Framebuffer::attachStencilTexture(const Texture2D& texture)
    {
        if (!texture.isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Framebuffer::attachStencilTexture(): invalid texture\n");
            return;
        }
        attachStencilTexture(texture.id());
    }

    void Framebuffer::attachDepthStencilTexture(const Texture2D& texture)
    {
        if (!texture.isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Framebuffer::attachDepthStencilTexture(): invalid texture\n");
            return;
        }
        attachDepthStencilTexture(texture.id());
    }

    void Framebuffer::attachColorRenderbuffer(const Renderbuffer& renderbuffer, int attachmentIndex)
    {
        if (!renderbuffer.isValid())
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: Framebuffer::attachColorRenderbuffer(): invalid renderbuffer\n");
            return;
        }
        attachColorRenderbuffer(renderbuffer.id(), attachmentIndex);
    }

    void Framebuffer::attachDepthRenderbuffer(const Renderbuffer& renderbuffer)
    {
        if (!renderbuffer.isValid())
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: Framebuffer::attachDepthRenderbuffer(): invalid renderbuffer\n");
            return;
        }
        attachDepthRenderbuffer(renderbuffer.id());
    }

    void Framebuffer::attachDepthStencilRenderbuffer(const Renderbuffer& renderbuffer)
    {
        if (!renderbuffer.isValid())
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Framebuffer::attachDepthStencilRenderbuffer(): invalid renderbuffer\n");
            return;
        }
        attachDepthStencilRenderbuffer(renderbuffer.id());
    }

    void Framebuffer::attachDepthCubeFace(const TextureCube& texture, TextureCube::Face face)
    {
        if (!texture.isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Framebuffer::attachDepthCubeFace(): invalid texture\n");
            return;
        }
        attachDepthCubeFace(texture.id(), static_cast<int>(face));
    }

    void Framebuffer::attachDepthCubemap(const TextureCube& texture)
    {
        if (!texture.isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Framebuffer::attachDepthCubemap(): invalid texture\n");
            return;
        }
        attachDepthCubemap(texture.id());
    }

    bool Framebuffer::isComplete() const
    {
        return checkStatus() == FRAMEBUFFER_COMPLETE;
    }

    const char* Framebuffer::statusString() const
    {
        return statusToString(checkStatus());
    }

    const char* Framebuffer::statusString(bool& outIsComplete) const
    {
        const GLenum status = checkStatus();
        outIsComplete = (status == FRAMEBUFFER_COMPLETE);
        return statusToString(status);
    }

    void Framebuffer::release()
    {
        if (m_id != 0 && Context::isInitialized())
        {
            Context::current().functions().glDeleteFramebuffers(1, &m_id);
        }
        m_id = 0;
    }

    GLenum Framebuffer::checkStatus() const
    {
        return Context::current().functions().glCheckFramebufferStatus(FRAMEBUFFER);
    }

    const char* Framebuffer::statusToString(GLenum status)
    {
        switch (status)
        {
            case FRAMEBUFFER_COMPLETE:
                return "Complete";
            case FRAMEBUFFER_INCOMPLETE_ATTACHMENT:
                return "Incomplete attachment";
            case FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT:
                return "Missing attachment";
            case FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER:
                return "Incomplete draw buffer";
            case FRAMEBUFFER_INCOMPLETE_READ_BUFFER:
                return "Incomplete read buffer";
            case FRAMEBUFFER_UNSUPPORTED:
                return "Unsupported";
            case FRAMEBUFFER_INCOMPLETE_MULTISAMPLE:
                return "Incomplete multisample";
            case FRAMEBUFFER_INCOMPLETE_LAYER_TARGETS:
                return "Incomplete layer targets";
            default:
                return "Unknown error";
        }
    }
} // namespace lmnk::gl
