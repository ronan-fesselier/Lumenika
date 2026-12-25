#include "lumenika/gl/core/buffers/Buffer.h"

#include "lumenika/gl/core/Context.h"

#include "gl/core/Platform.h"

#include <cstdio>

namespace lmnk::gl
{
    namespace
    {
        bool supportsIndexedBindingTarget(Buffer::Target target) noexcept
        {
            switch (target)
            {
                case Buffer::Target::UniformBuffer:
                case Buffer::Target::ShaderStorage:
                case Buffer::Target::TransformFeedback:
                case Buffer::Target::AtomicCounter:
                    return true;
                default:
                    return false;
            }
        }
    } // namespace

    Buffer::Buffer(Target target)
        : m_target{ target }
    {
        const auto& gl = Context::current().functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        gl.glGenBuffers(1, &m_id);
        if (m_id == 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Buffer::Buffer(): glGenBuffers failed\n");
        }
    }

    Buffer::~Buffer()
    {
        release();
    }

    Buffer::Buffer(Buffer&& other) noexcept
        : m_target{ other.m_target },
          m_id{ other.m_id },
          m_size{ other.m_size }
    {
        other.m_id = 0;
        other.m_size = 0;
    }

    Buffer& Buffer::operator=(Buffer&& other) noexcept
    {
        if (this != &other)
        {
            release();
            m_target = other.m_target;
            m_id = other.m_id;
            m_size = other.m_size;
            other.m_id = 0;
            other.m_size = 0;
        }
        return *this;
    }

    void Buffer::bind() const
    {
        Context::current().functions().glBindBuffer(static_cast<GLenum>(m_target), m_id);
    }

    void Buffer::unbind() const
    {
        Context::current().functions().glBindBuffer(static_cast<GLenum>(m_target), 0);
    }

    void Buffer::setData(const void* data, std::size_t size, Usage usage)
    {
        const auto& gl = Context::current().functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        if (m_id == 0)
        {
            gl.glGenBuffers(1, &m_id);
            if (m_id == 0)
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: Buffer::setData(): glGenBuffers failed\n");
                while (gl.glGetError() != GL_NO_ERROR)
                {
                }
                return;
            }
        }

        bind();
        gl.glBufferData(static_cast<GLenum>(m_target), static_cast<GLsizeiptr>(size), data, static_cast<GLenum>(usage));

        const GLenum err = gl.glGetError();
        if (err != GL_NO_ERROR)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Buffer::setData(): glBufferData failed (0x%04X)\n",
                static_cast<unsigned>(err));
            if (m_id != 0)
            {
                gl.glDeleteBuffers(1, &m_id);
                m_id = 0;
            }
            m_size = 0;
            return;
        }

        m_size = size;
    }

    void Buffer::setSubData(const void* data, std::size_t offset, std::size_t size)
    {
        if (size > 0 && data == nullptr)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Buffer::setSubData(): data must be non-null when size > 0\n");
            return;
        }

        if (offset > m_size || size > (m_size - offset))
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: Buffer::setSubData(): range exceeds current buffer storage\n");
            return;
        }

        const auto& gl = Context::current().functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        bind();
        gl.glBufferSubData(
            static_cast<GLenum>(m_target), static_cast<GLintptr>(offset), static_cast<GLsizeiptr>(size), data);

        const GLenum err = gl.glGetError();
        if (err != GL_NO_ERROR)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Buffer::setSubData(): glBufferSubData failed (0x%04X)\n",
                static_cast<unsigned>(err));
        }
    }

    void Buffer::bind(GLuint bindingPoint) const
    {
        if (!supportsIndexedBindingTarget(m_target))
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Buffer::bind(bindingPoint): target does not support indexed binding\n");
            return;
        }

        if (m_id == 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Buffer::bind(bindingPoint): buffer is not valid\n");
            return;
        }

        Context::current().functions().glBindBufferBase(static_cast<GLenum>(m_target), bindingPoint, m_id);
    }

    void Buffer::bind(GLuint bindingPoint, std::size_t offset, std::size_t size) const
    {
        if (!supportsIndexedBindingTarget(m_target))
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Buffer::bind(bindingPoint, offset, size): target does not support indexed "
                "binding\n");
            return;
        }

        if (size == 0)
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: Buffer::bind(bindingPoint, offset, size): size must be > 0\n");
            return;
        }

        if (offset > m_size || size > (m_size - offset))
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Buffer::bind(bindingPoint, offset, size): range exceeds buffer size\n");
            return;
        }

        Context::current().functions().glBindBufferRange(
            static_cast<GLenum>(m_target),
            bindingPoint,
            m_id,
            static_cast<GLintptr>(offset),
            static_cast<GLsizeiptr>(size));
    }

    void Buffer::release()
    {
        if (m_id != 0 && Context::isInitialized())
        {
            Context::current().functions().glDeleteBuffers(1, &m_id);
            m_id = 0;
            m_size = 0;
        }
    }
} // namespace lmnk::gl
