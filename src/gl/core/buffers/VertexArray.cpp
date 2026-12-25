#include "lumenika/gl/core/buffers/VertexArray.h"

#include "lumenika/gl/core/Context.h"
#include "lumenika/gl/core/GlDefinitions.h"

#include "gl/core/Platform.h"

#include <algorithm>
#include <cstdio>

namespace
{
    bool isNormalized(lmnk::gfx::VertexLayout::Type t) noexcept
    {
        switch (t)
        {
            case lmnk::gfx::VertexLayout::Type::UShort2Norm:
            case lmnk::gfx::VertexLayout::Type::UShort4Norm:
            case lmnk::gfx::VertexLayout::Type::Short2Norm:
            case lmnk::gfx::VertexLayout::Type::Short4Norm:
            case lmnk::gfx::VertexLayout::Type::UByte2Norm:
            case lmnk::gfx::VertexLayout::Type::UByte3Norm:
            case lmnk::gfx::VertexLayout::Type::UByte4Norm:
            case lmnk::gfx::VertexLayout::Type::Byte4Norm:
                return true;
            default:
                return false;
        }
    }
} // namespace

namespace lmnk::gl
{
    namespace
    {
        GLenum toGl(gfx::VertexLayout::Type t) noexcept
        {
            switch (t)
            {
                case gfx::VertexLayout::Type::Float:
                case gfx::VertexLayout::Type::Float2:
                case gfx::VertexLayout::Type::Float3:
                case gfx::VertexLayout::Type::Float4:
                    return FLOAT;
                case gfx::VertexLayout::Type::Half:
                case gfx::VertexLayout::Type::Half2:
                case gfx::VertexLayout::Type::Half3:
                case gfx::VertexLayout::Type::Half4:
                    return HALF_FLOAT;
                case gfx::VertexLayout::Type::Int:
                case gfx::VertexLayout::Type::Int2:
                case gfx::VertexLayout::Type::Int3:
                case gfx::VertexLayout::Type::Int4:
                    return INT;
                case gfx::VertexLayout::Type::UInt:
                    return UNSIGNED_INT;
                case gfx::VertexLayout::Type::Short2:
                case gfx::VertexLayout::Type::Short4:
                case gfx::VertexLayout::Type::Short2Norm:
                case gfx::VertexLayout::Type::Short4Norm:
                    return SHORT;
                case gfx::VertexLayout::Type::UShort2:
                case gfx::VertexLayout::Type::UShort4:
                case gfx::VertexLayout::Type::UShort2Norm:
                case gfx::VertexLayout::Type::UShort4Norm:
                    return UNSIGNED_SHORT;
                case gfx::VertexLayout::Type::Byte4:
                case gfx::VertexLayout::Type::Byte4Norm:
                    return BYTE;
                case gfx::VertexLayout::Type::UByte2:
                case gfx::VertexLayout::Type::UByte3:
                case gfx::VertexLayout::Type::UByte4:
                case gfx::VertexLayout::Type::UByte2Norm:
                case gfx::VertexLayout::Type::UByte3Norm:
                case gfx::VertexLayout::Type::UByte4Norm:
                    return UNSIGNED_BYTE;
            }

            std::fprintf(
                stderr, "[lumenika::gl] WARNING: toGl(gfx::VertexLayout::Type): invalid gfx::VertexLayout::Type\n");
            return FLOAT;
        }
    } // namespace

    VertexArray::VertexArray()
    {
        const auto& gl = Context::current().functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        gl.glGenVertexArrays(1, &m_id);
        if (m_id == 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: VertexArray::VertexArray(): glGenVertexArrays failed\n");
        }
    }

    VertexArray::~VertexArray()
    {
        release();
    }

    VertexArray::VertexArray(VertexArray&& other) noexcept
        : m_id{ other.m_id },
          m_locationsWithDivisor{ std::move(other.m_locationsWithDivisor) }
    {
        other.m_id = 0;
        other.m_locationsWithDivisor.clear();
    }

    VertexArray& VertexArray::operator=(VertexArray&& other) noexcept
    {
        if (this != &other)
        {
            release();
            m_id = other.m_id;
            m_locationsWithDivisor = std::move(other.m_locationsWithDivisor);
            other.m_id = 0;
            other.m_locationsWithDivisor.clear();
        }
        return *this;
    }

    void VertexArray::bind() const
    {
        Context::current().functions().glBindVertexArray(m_id);
    }

    void VertexArray::unbind() const
    {
        Context::current().functions().glBindVertexArray(0);
    }

    void VertexArray::release()
    {
        if (m_id != 0 && Context::isInitialized())
        {
            Context::current().functions().glDeleteVertexArrays(1, &m_id);
        }
        m_id = 0;
        m_locationsWithDivisor.clear();
    }

    void VertexArray::setVertexLayout(const gfx::VertexLayout& layout)
    {
        setVertexLayout(layout, 0, 0);
    }

    void VertexArray::setVertexLayout(const gfx::VertexLayout& layout, GLuint firstLocation, GLuint divisor)
    {
        const auto& ctx = Context::current();
        const auto& gl = ctx.functions();

        if (m_id == 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: VertexArray::setVertexLayout(): invalid VAO\n");
            return;
        }

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        GLint previousVao = 0;
        gl.glGetIntegerv(VERTEX_ARRAY_BINDING, &previousVao);
        gl.glBindVertexArray(m_id);

        GLint arrayBufferBinding = 0;
        gl.glGetIntegerv(ARRAY_BUFFER_BINDING, &arrayBufferBinding);
        if (arrayBufferBinding == 0 && !layout.attributes().empty())
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: VertexArray::setVertexLayout(): no buffer bound to GL_ARRAY_BUFFER; "
                "attribute pointers will reference buffer 0\n");
        }

        for (const auto& attr : layout.attributes())
        {
            const GLuint loc = attr.location + firstLocation;
            if (loc >= static_cast<GLuint>(ctx.maxVertexAttribs()))
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: VertexArray::setVertexLayout(): attribute location %u exceeds "
                    "GL_MAX_VERTEX_ATTRIBS (%d)\n",
                    loc,
                    ctx.maxVertexAttribs());
                gl.glBindVertexArray(static_cast<GLuint>(previousVao));
                return;
            }
        }

        std::vector<GLuint> locationsInLayout;
        locationsInLayout.reserve(layout.attributes().size());
        for (const auto& attr : layout.attributes())
        {
            locationsInLayout.push_back(attr.location + firstLocation);
        }

        for (auto it = m_locationsWithDivisor.begin(); it != m_locationsWithDivisor.end();)
        {
            if (std::find(locationsInLayout.begin(), locationsInLayout.end(), *it) == locationsInLayout.end())
            {
                gl.glVertexAttribDivisor(*it, 0);
                it = m_locationsWithDivisor.erase(it);
            }
            else
            {
                ++it;
            }
        }

        for (const auto& attr : layout.attributes())
        {
            const GLuint loc = attr.location + firstLocation;
            gl.glEnableVertexAttribArray(loc);
            if (gfx::VertexLayout::isInteger(attr.type))
            {
                gl.glVertexAttribIPointer(
                    loc,
                    gfx::VertexLayout::count(attr.type),
                    toGl(attr.type),
                    static_cast<GLsizei>(layout.stride()),
                    reinterpret_cast<void*>(attr.offset));
            }
            else
            {
                gl.glVertexAttribPointer(
                    loc,
                    gfx::VertexLayout::count(attr.type),
                    toGl(attr.type),
                    isNormalized(attr.type),
                    static_cast<GLsizei>(layout.stride()),
                    reinterpret_cast<void*>(attr.offset));
            }
            const auto it = std::find(m_locationsWithDivisor.begin(), m_locationsWithDivisor.end(), loc);
            if (divisor > 0)
            {
                gl.glVertexAttribDivisor(loc, divisor);
                if (it == m_locationsWithDivisor.end())
                {
                    m_locationsWithDivisor.push_back(loc);
                }
            }
            else if (it != m_locationsWithDivisor.end())
            {
                // This location previously had a non-zero divisor on this VAO: reset it explicitly
                gl.glVertexAttribDivisor(loc, 0);
                m_locationsWithDivisor.erase(it);
            }
        }

        const GLenum err = gl.glGetError();
        if (err != GL_NO_ERROR)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: VertexArray::setVertexLayout(): "
                "glVertexAttribPointer/glEnableVertexAttribArray "
                "failed (0x%04X)\n",
                static_cast<unsigned>(err));
            gl.glBindVertexArray(static_cast<GLuint>(previousVao));
            return;
        }

        gl.glBindVertexArray(static_cast<GLuint>(previousVao));
    }
} // namespace lmnk::gl
