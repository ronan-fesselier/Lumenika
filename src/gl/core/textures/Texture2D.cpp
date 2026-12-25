#include "lumenika/gl/core/textures/Texture2D.h"

#include "lumenika/gl/core/Context.h"

#include "gl/core/Platform.h"

#include <cstdio>

namespace lmnk::gl
{
    namespace
    {
        bool supportsMemoryUpload(Texture2D::InternalFormat fmt) noexcept
        {
            switch (fmt)
            {
                case Texture2D::InternalFormat::RGBA8:
                case Texture2D::InternalFormat::SRGB8_Alpha:
                    return true;
                default:
                    return false;
            }
        }

        bool isValidInternalFormat(Texture2D::InternalFormat fmt) noexcept
        {
            switch (fmt)
            {
                case Texture2D::InternalFormat::RGBA8:
                case Texture2D::InternalFormat::SRGB8_Alpha:
                case Texture2D::InternalFormat::Depth24:
                case Texture2D::InternalFormat::Depth32F:
                case Texture2D::InternalFormat::RGBA16F:
                case Texture2D::InternalFormat::RGBA32F:
                case Texture2D::InternalFormat::Depth24Stencil8:
                    return true;
                default:
                    return false;
            }
        }

        bool isMipmapFilter(Texture2D::Filter filter) noexcept
        {
            switch (filter)
            {
                case Texture2D::Filter::NearestMipmapNearest:
                case Texture2D::Filter::LinearMipmapNearest:
                case Texture2D::Filter::NearestMipmapLinear:
                case Texture2D::Filter::LinearMipmapLinear:
                    return true;
                default:
                    return false;
            }
        }

        bool isNearestFamily(Texture2D::Filter filter) noexcept
        {
            return filter == Texture2D::Filter::Nearest || filter == Texture2D::Filter::NearestMipmapNearest ||
                   filter == Texture2D::Filter::NearestMipmapLinear;
        }

        bool isValidMagFilter(Texture2D::Filter filter) noexcept
        {
            return filter == Texture2D::Filter::Nearest || filter == Texture2D::Filter::Linear;
        }

        unsigned int uploadTexture(const unsigned char* data, int width, int height, Texture2D::Params& params)
        {
            if (!isValidInternalFormat(params.internalFormat))
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: uploadTexture(): invalid internal format\n");
                return 0;
            }

            if (!isValidMagFilter(params.magFilter))
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: uploadTexture(): magFilter must be Nearest or Linear\n");
                return 0;
            }

            const auto& gl = Context::current().functions();

            while (gl.glGetError() != GL_NO_ERROR)
            {
            }

            GLint maxTextureSize = 0;
            gl.glGetIntegerv(MAX_TEXTURE_SIZE, &maxTextureSize);
            if (gl.glGetError() != GL_NO_ERROR || maxTextureSize <= 0)
            {
                maxTextureSize = 1024; // GL 1.3 minimum guarantee
            }

            if (width > maxTextureSize || height > maxTextureSize)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: uploadTexture(): requested size %dx%d exceeds GL_MAX_TEXTURE_SIZE "
                    "(%d)\n",
                    width,
                    height,
                    maxTextureSize);

                while (gl.glGetError() != GL_NO_ERROR)
                {
                }

                return 0;
            }

            unsigned int id = 0;
            gl.glGenTextures(1, &id);
            if (id == 0)
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: uploadTexture(): glGenTextures failed\n");
                while (gl.glGetError() != GL_NO_ERROR)
                {
                }
                return 0;
            }

            const bool isDepthOrStencil = params.internalFormat == Texture2D::InternalFormat::Depth24 ||
                                          params.internalFormat == Texture2D::InternalFormat::Depth32F ||
                                          params.internalFormat == Texture2D::InternalFormat::Depth24Stencil8;

            const bool willGenerateMipmaps = params.generateMipmaps && !isDepthOrStencil;

            Texture2D::Filter effectiveMinFilter = params.minFilter;
            if (willGenerateMipmaps && !isMipmapFilter(params.minFilter))
            {
                effectiveMinFilter = isNearestFamily(params.minFilter) ? Texture2D::Filter::NearestMipmapNearest
                                                                       : Texture2D::Filter::LinearMipmapLinear;
            }
            else if (!willGenerateMipmaps && isMipmapFilter(params.minFilter))
            {
                effectiveMinFilter =
                    isNearestFamily(params.minFilter) ? Texture2D::Filter::Nearest : Texture2D::Filter::Linear;
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: uploadTexture(): minFilter requires mipmaps but mipmaps won't be "
                    "generated (generateMipmaps=false, or internalFormat is a depth/stencil format), falling back "
                    "to %s\n",
                    isNearestFamily(params.minFilter) ? "Nearest" : "Linear");
            }
            params.minFilter = effectiveMinFilter;
            const GLint minFilter = static_cast<GLint>(effectiveMinFilter);

            while (gl.glGetError() != GL_NO_ERROR)
            {
            }

            GLint previousActiveUnit = static_cast<GLint>(TEXTURE0);
            gl.glGetIntegerv(ACTIVE_TEXTURE, &previousActiveUnit);
            if (gl.glGetError() != GL_NO_ERROR)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: uploadTexture(): glGetIntegerv(ACTIVE_TEXTURE) failed, assuming "
                    "TEXTURE0\n");
                previousActiveUnit = static_cast<GLint>(TEXTURE0);
            }
            gl.glActiveTexture(TEXTURE0);
            gl.glBindTexture(TEXTURE_2D, id);

            gl.glTexParameteri(TEXTURE_2D, TEXTURE_MIN_FILTER, minFilter);
            gl.glTexParameteri(TEXTURE_2D, TEXTURE_MAG_FILTER, static_cast<GLint>(params.magFilter));
            gl.glTexParameteri(TEXTURE_2D, TEXTURE_WRAP_S, static_cast<GLint>(params.wrapS));
            gl.glTexParameteri(TEXTURE_2D, TEXTURE_WRAP_T, static_cast<GLint>(params.wrapT));

            GLenum paramErr = gl.glGetError();
            if (paramErr != GL_NO_ERROR)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: uploadTexture(): glTexParameteri failed (0x%04X)\n",
                    static_cast<unsigned>(paramErr));
                gl.glBindTexture(TEXTURE_2D, 0);
                gl.glDeleteTextures(1, &id);
                gl.glActiveTexture(static_cast<GLenum>(previousActiveUnit));
                while (gl.glGetError() != GL_NO_ERROR)
                {
                }
                return 0;
            }

            GLenum format = RGBA;
            GLenum type = UNSIGNED_BYTE;
            switch (params.internalFormat)
            {
                case Texture2D::InternalFormat::Depth24:
                    format = DEPTH_COMPONENT;
                    type = UNSIGNED_INT;
                    break;
                case Texture2D::InternalFormat::Depth32F:
                    format = DEPTH_COMPONENT;
                    type = FLOAT;
                    break;
                case Texture2D::InternalFormat::Depth24Stencil8:
                    format = DEPTH_STENCIL;
                    type = UNSIGNED_INT_24_8;
                    break;
                case Texture2D::InternalFormat::RGBA16F:
                case Texture2D::InternalFormat::RGBA32F:
                    type = FLOAT;
                    break;
                default:
                    break;
            }

            GLint previousUnpackAlignment = 4;
            if (data != nullptr)
            {
                // Avoid row-alignment assumptions for future non-4-byte-aligned formats (e.g. single-channel)
                gl.glGetIntegerv(UNPACK_ALIGNMENT, &previousUnpackAlignment);
                gl.glPixelStorei(UNPACK_ALIGNMENT, 1);
            }

            gl.glTexImage2D(
                TEXTURE_2D, 0, static_cast<GLint>(params.internalFormat), width, height, 0, format, type, data);

            if (data != nullptr)
            {
                gl.glPixelStorei(UNPACK_ALIGNMENT, previousUnpackAlignment);
            }

            GLenum err = gl.glGetError();
            if (err != GL_NO_ERROR)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: uploadTexture(): glTexImage2D failed (0x%04X)\n",
                    static_cast<unsigned>(err));
                gl.glBindTexture(TEXTURE_2D, 0);
                gl.glDeleteTextures(1, &id);
                gl.glActiveTexture(static_cast<GLenum>(previousActiveUnit));
                while (gl.glGetError() != GL_NO_ERROR)
                {
                }
                return 0;
            }

            if (willGenerateMipmaps)
            {
                gl.glGenerateMipmap(TEXTURE_2D);

                err = gl.glGetError();
                if (err != GL_NO_ERROR)
                {
                    std::fprintf(
                        stderr,
                        "[lumenika::gl] WARNING: uploadTexture(): glGenerateMipmap failed (0x%04X)\n",
                        static_cast<unsigned>(err));
                    gl.glBindTexture(TEXTURE_2D, 0);
                    gl.glDeleteTextures(1, &id);
                    gl.glActiveTexture(static_cast<GLenum>(previousActiveUnit));
                    while (gl.glGetError() != GL_NO_ERROR)
                    {
                    }
                    return 0;
                }
            }

            gl.glBindTexture(TEXTURE_2D, 0);
            gl.glActiveTexture(static_cast<GLenum>(previousActiveUnit));

            return id;
        }
    } // namespace

    Texture2D::Texture2D(Texture2D&& other) noexcept
        : m_id{ other.m_id },
          m_width{ other.m_width },
          m_height{ other.m_height },
          m_params{ other.m_params }
    {
        other.m_id = 0;
        other.m_width = 0;
        other.m_height = 0;
        other.m_params = {};
    }

    Texture2D& Texture2D::operator=(Texture2D&& other) noexcept
    {
        if (this != &other)
        {
            release();
            m_id = other.m_id;
            m_width = other.m_width;
            m_height = other.m_height;
            m_params = other.m_params;
            other.m_id = 0;
            other.m_width = 0;
            other.m_height = 0;
            other.m_params = {};
        }
        return *this;
    }

    void Texture2D::release()
    {
        if (m_id != 0 && Context::isInitialized())
        {
            Context::current().functions().glDeleteTextures(1, &m_id);
        }

        m_id = 0;
        m_width = 0;
        m_height = 0;
        m_params = {};
    }

    void Texture2D::bind(GLuint unit) const
    {
        if (m_id == 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Texture2D::bind(): texture is not valid\n");
            return;
        }

        const auto& ctx = Context::current();
        if (unit >= static_cast<GLuint>(ctx.maxCombinedTextureImageUnits()))
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Texture2D::bind(): invalid texture unit %u\n", unit);
            return;
        }
        const auto& gl = ctx.functions();
        gl.glActiveTexture(TEXTURE0 + unit);
        gl.glBindTexture(TEXTURE_2D, m_id);
    }

    void Texture2D::unbind(GLuint unit)
    {
        const auto& ctx = Context::current();
        if (unit >= static_cast<GLuint>(ctx.maxCombinedTextureImageUnits()))
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Texture2D::unbind(): invalid texture unit %u\n", unit);
            return;
        }
        const auto& gl = ctx.functions();
        gl.glActiveTexture(TEXTURE0 + unit);
        gl.glBindTexture(TEXTURE_2D, 0);
    }

    Texture2D Texture2D::fromMemory(const unsigned char* pixels, int width, int height)
    {
        return fromMemory(pixels, width, height, Params{});
    }

    Texture2D Texture2D::fromMemory(const unsigned char* pixels, int width, int height, const Params& params)
    {
        if (!pixels || width <= 0 || height <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Texture2D::fromMemory(): invalid pixel data\n");
            return {};
        }

        if (!supportsMemoryUpload(params.internalFormat))
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Texture2D::fromMemory(): only InternalFormat::RGBA8 and "
                "InternalFormat::SRGB8_Alpha are supported for 8-bit RGBA uploads\n");
            return {};
        }

        Params effectiveParams = params;
        const unsigned int id = uploadTexture(pixels, width, height, effectiveParams);
        if (id == 0)
        {
            return {};
        }
        return Texture2D{ id, width, height, effectiveParams };
    }

    Texture2D Texture2D::allocate(int width, int height, const Params& params)
    {
        if (width <= 0 || height <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Texture2D::allocate(): invalid dimensions\n");
            return {};
        }

        Params effectiveParams = params;
        const unsigned int id = uploadTexture(nullptr, width, height, effectiveParams);
        if (id == 0)
        {
            return {};
        }
        return Texture2D{ id, width, height, effectiveParams };
    }
} // namespace lmnk::gl
