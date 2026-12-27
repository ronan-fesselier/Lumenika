#include "lumenika/gl/core/textures/Sampler.h"

#include "lumenika/gl/core/Context.h"

#include "gl/core/Platform.h"

#include <cstdio>

namespace lmnk::gl
{
    namespace
    {
        bool isValidMagFilter(Sampler::Filter filter) noexcept
        {
            return filter == Sampler::Filter::Nearest || filter == Sampler::Filter::Linear;
        }
    } // namespace

    Sampler Sampler::create()
    {
        return create(Params{});
    }

    Sampler Sampler::create(const Params& params)
    {
        if (!isValidMagFilter(params.magFilter))
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Sampler::create(): magFilter must be Nearest or Linear\n");
            return {};
        }

        const auto& gl = Context::current().functions();

        while (gl.glGetError() != GL_NO_ERROR)
        {
        }

        GLuint id = 0;
        gl.glGenSamplers(1, &id);
        if (id == 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Sampler::create(): glGenSamplers failed\n");
            while (gl.glGetError() != GL_NO_ERROR)
            {
            }
            return {};
        }

        gl.glSamplerParameteri(id, TEXTURE_MIN_FILTER, static_cast<GLint>(params.minFilter));
        gl.glSamplerParameteri(id, TEXTURE_MAG_FILTER, static_cast<GLint>(params.magFilter));
        gl.glSamplerParameteri(id, TEXTURE_WRAP_S, static_cast<GLint>(params.wrapS));
        gl.glSamplerParameteri(id, TEXTURE_WRAP_T, static_cast<GLint>(params.wrapT));
        gl.glSamplerParameteri(id, TEXTURE_WRAP_R, static_cast<GLint>(params.wrapR));
        gl.glSamplerParameteri(id, TEXTURE_COMPARE_MODE, static_cast<GLint>(params.compareMode));
        gl.glSamplerParameteri(id, TEXTURE_COMPARE_FUNC, static_cast<GLint>(params.compareFunc));

        const bool usesBorder = params.wrapS == Sampler::Wrap::ClampToBorder ||
                                params.wrapT == Sampler::Wrap::ClampToBorder ||
                                params.wrapR == Sampler::Wrap::ClampToBorder;
        if (usesBorder)
        {
            gl.glSamplerParameterfv(id, TEXTURE_BORDER_COLOR, params.borderColor);
        }

        const GLenum err = gl.glGetError();
        if (err != GL_NO_ERROR)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Sampler::create(): glSamplerParameteri/glSamplerParameterfv failed "
                "(0x%04X)\n",
                static_cast<unsigned>(err));
            gl.glDeleteSamplers(1, &id);
            return {};
        }

        return Sampler{ id, params };
    }

    Sampler::Sampler(Sampler&& other) noexcept
        : m_id{ other.m_id },
          m_params{ other.m_params }
    {
        other.m_id = 0;
    }

    Sampler& Sampler::operator=(Sampler&& other) noexcept
    {
        if (this != &other)
        {
            release();
            m_id = other.m_id;
            m_params = other.m_params;
            other.m_id = 0;
        }
        return *this;
    }

    void Sampler::release()
    {
        if (m_id != 0 && Context::isInitialized())
        {
            Context::current().functions().glDeleteSamplers(1, &m_id);
        }
        m_id = 0;
        m_params = {};
    }

    void Sampler::bind(GLuint unit) const
    {
        if (m_id == 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Sampler::bind(): invalid sampler\n");
            return;
        }

        const auto& ctx = Context::current();
        if (unit >= static_cast<GLuint>(ctx.maxCombinedTextureImageUnits()))
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Sampler::bind(): invalid texture unit %u\n", unit);
            return;
        }
        ctx.functions().glBindSampler(unit, m_id);
    }

    void Sampler::unbind(GLuint unit)
    {
        const auto& ctx = Context::current();
        if (unit >= static_cast<GLuint>(ctx.maxCombinedTextureImageUnits()))
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Sampler::unbind(): invalid texture unit %u\n", unit);
            return;
        }
        ctx.functions().glBindSampler(unit, 0);
    }
} // namespace lmnk::gl
