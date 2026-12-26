#include "lumenika/gl/core/framebuffers/Renderbuffer.h"

#include "lumenika/gl/core/Context.h"

#include "gl/core/Platform.h"

#include <cstdio>

namespace lmnk::gl
{
    namespace
    {
        bool isValidRenderbufferFormat(Renderbuffer::Format format) noexcept
        {
            switch (format)
            {
                case Renderbuffer::Format::Depth16:
                case Renderbuffer::Format::Depth24:
                case Renderbuffer::Format::Depth32F:
                case Renderbuffer::Format::Depth24Stencil8:
                case Renderbuffer::Format::Depth32FStencil8:
                case Renderbuffer::Format::RGBA8:
                case Renderbuffer::Format::RGBA16F:
                case Renderbuffer::Format::Stencil8:
                    return true;
                default:
                    return false;
            }
        }
    } // namespace

    Renderbuffer::Renderbuffer(Renderbuffer&& other) noexcept
        : m_id{ other.m_id },
          m_width{ other.m_width },
          m_height{ other.m_height },
          m_samples{ other.m_samples },
          m_format{ other.m_format }
    {
        other.m_id = 0;
        other.m_width = 0;
        other.m_height = 0;
        other.m_samples = 0;
        other.m_format = Format::Depth24;
    }

    Renderbuffer& Renderbuffer::operator=(Renderbuffer&& other) noexcept
    {
        if (this != &other)
        {
            release();
            m_id = other.m_id;
            m_width = other.m_width;
            m_height = other.m_height;
            m_samples = other.m_samples;
            m_format = other.m_format;
            other.m_id = 0;
            other.m_width = 0;
            other.m_height = 0;
            other.m_samples = 0;
            other.m_format = Format::Depth24;
        }
        return *this;
    }

    void Renderbuffer::allocate(Format format, int width, int height)
    {
        if (width <= 0 || height <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Renderbuffer::allocate(): invalid dimensions\n");
            return;
        }

        if (!isValidRenderbufferFormat(format))
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Renderbuffer::allocate(): invalid format\n");
            return;
        }

        const auto& gl = Context::current().functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        if (m_id == 0)
        {
            gl.glGenRenderbuffers(1, &m_id);
            if (m_id == 0)
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: Renderbuffer::allocate(): glGenRenderbuffers failed\n");
                while (gl.glGetError() != GL_NO_ERROR)
                {
                }
                return;
            }
        }

        gl.glBindRenderbuffer(RENDERBUFFER, m_id);
        gl.glRenderbufferStorage(RENDERBUFFER, static_cast<GLenum>(format), width, height);

        const GLenum err = gl.glGetError();
        if (err != GL_NO_ERROR)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Renderbuffer::allocate(): glRenderbufferStorage failed (0x%04X)\n",
                static_cast<unsigned>(err));
            gl.glBindRenderbuffer(RENDERBUFFER, 0);
            gl.glDeleteRenderbuffers(1, &m_id);
            m_id = 0;
            m_width = 0;
            m_height = 0;
            m_samples = 0;
            m_format = Format::Depth24;
            return;
        }

        gl.glBindRenderbuffer(RENDERBUFFER, 0);

        m_format = format;
        m_width = width;
        m_height = height;
        m_samples = 0;
    }

    void Renderbuffer::allocateMultisample(Format format, int width, int height, int samples)
    {
        if (width <= 0 || height <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Renderbuffer::allocateMultisample(): invalid dimensions\n");
            return;
        }

        if (samples <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Renderbuffer::allocateMultisample(): invalid sample count\n");
            return;
        }

        if (!isValidRenderbufferFormat(format))
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Renderbuffer::allocateMultisample(): invalid format\n");
            return;
        }

        const auto& gl = Context::current().functions();
        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        if (m_id == 0)
        {
            gl.glGenRenderbuffers(1, &m_id);
            if (m_id == 0)
            {
                std::fprintf(
                    stderr, "[lumenika::gl] WARNING: Renderbuffer::allocateMultisample(): glGenRenderbuffers failed\n");
                while (gl.glGetError() != GL_NO_ERROR)
                {
                }
                return;
            }
        }

        gl.glBindRenderbuffer(RENDERBUFFER, m_id);
        gl.glRenderbufferStorageMultisample(RENDERBUFFER, samples, static_cast<GLenum>(format), width, height);

        const GLenum err = gl.glGetError();
        if (err != GL_NO_ERROR)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Renderbuffer::allocateMultisample(): glRenderbufferStorageMultisample "
                "failed (0x%04X)\n",
                static_cast<unsigned>(err));
            gl.glBindRenderbuffer(RENDERBUFFER, 0);
            gl.glDeleteRenderbuffers(1, &m_id);
            m_id = 0;
            m_width = 0;
            m_height = 0;
            m_samples = 0;
            m_format = Format::Depth24;
            return;
        }

        gl.glBindRenderbuffer(RENDERBUFFER, 0);

        m_format = format;
        m_width = width;
        m_height = height;
        m_samples = samples;
    }

    void Renderbuffer::release()
    {
        if (m_id != 0 && Context::isInitialized())
        {
            Context::current().functions().glDeleteRenderbuffers(1, &m_id);
        }

        m_id = 0;
        m_width = 0;
        m_height = 0;
        m_samples = 0;
        m_format = Format::Depth24;
    }
} // namespace lmnk::gl
