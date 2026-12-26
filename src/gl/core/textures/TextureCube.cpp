#include "lumenika/gl/core/textures/TextureCube.h"

#include "lumenika/gl/core/Context.h"

#include "gl/core/Platform.h"

#include <cstdio>

namespace lmnk::gl
{
    namespace
    {
        bool supportsFaceUpload(TextureCube::InternalFormat internalFormat) noexcept
        {
            return internalFormat == TextureCube::InternalFormat::RGBA8 ||
                   internalFormat == TextureCube::InternalFormat::SRGB8_Alpha;
        }

        bool isValidInternalFormat(TextureCube::InternalFormat fmt) noexcept
        {
            switch (fmt)
            {
                case TextureCube::InternalFormat::RGBA8:
                case TextureCube::InternalFormat::SRGB8_Alpha:
                case TextureCube::InternalFormat::RGBA16F:
                case TextureCube::InternalFormat::RGBA32F:
                case TextureCube::InternalFormat::Depth24:
                case TextureCube::InternalFormat::Depth32F:
                    return true;
                default:
                    return false;
            }
        }

        bool isMipmapFilter(TextureCube::Filter filter) noexcept
        {
            switch (filter)
            {
                case TextureCube::Filter::NearestMipmapNearest:
                case TextureCube::Filter::LinearMipmapNearest:
                case TextureCube::Filter::NearestMipmapLinear:
                case TextureCube::Filter::LinearMipmapLinear:
                    return true;
                default:
                    return false;
            }
        }

        bool isNearestFamily(TextureCube::Filter filter) noexcept
        {
            return filter == TextureCube::Filter::Nearest || filter == TextureCube::Filter::NearestMipmapNearest ||
                   filter == TextureCube::Filter::NearestMipmapLinear;
        }

        bool isValidMagFilter(TextureCube::Filter filter) noexcept
        {
            return filter == TextureCube::Filter::Nearest || filter == TextureCube::Filter::Linear;
        }

        void selectUploadFormat(TextureCube::InternalFormat internalFormat, GLenum& format, GLenum& type)
        {
            format = RGBA;
            type = UNSIGNED_BYTE;

            switch (internalFormat)
            {
                case TextureCube::InternalFormat::Depth24:
                    format = DEPTH_COMPONENT;
                    type = UNSIGNED_INT;
                    break;
                case TextureCube::InternalFormat::Depth32F:
                    format = DEPTH_COMPONENT;
                    type = FLOAT;
                    break;
                case TextureCube::InternalFormat::RGBA16F:
                case TextureCube::InternalFormat::RGBA32F:
                    type = FLOAT;
                    break;
                default:
                    break;
            }
        }

        unsigned int uploadCubeTexture(
            const TextureCube::FaceData* faces, int allocateSize, const TextureCube::Params& params, const char* caller)
        {
            if (!isValidInternalFormat(params.internalFormat))
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: %s: invalid internal format\n", caller);
                return 0;
            }

            if (!isValidMagFilter(params.magFilter))
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: %s: magFilter must be Nearest or Linear\n", caller);
                return 0;
            }

            const auto& gl = Context::current().functions();

            while (gl.glGetError() != GL_NO_ERROR)
            {
            }

            GLint maxCubeMapTextureSize = 0;
            gl.glGetIntegerv(MAX_CUBE_MAP_TEXTURE_SIZE, &maxCubeMapTextureSize);
            if (gl.glGetError() != GL_NO_ERROR || maxCubeMapTextureSize <= 0)
            {
                maxCubeMapTextureSize = 1024; // GL 1.3 minimum guarantee
            }

            const int faceSize = faces != nullptr ? faces[0].width : allocateSize;
            if (faceSize > maxCubeMapTextureSize)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: %s: requested face size %d exceeds GL_MAX_CUBE_MAP_TEXTURE_SIZE "
                    "(%d)\n",
                    caller,
                    faceSize,
                    maxCubeMapTextureSize);

                while (gl.glGetError() != GL_NO_ERROR)
                {
                }

                return 0;
            }

            const bool isDepth =
                (params.internalFormat == TextureCube::InternalFormat::Depth24 ||
                 params.internalFormat == TextureCube::InternalFormat::Depth32F);

            const bool willGenerateMipmaps = params.generateMipmaps && !isDepth;

            TextureCube::Filter effectiveMinFilter = params.minFilter;
            if (willGenerateMipmaps && !isMipmapFilter(params.minFilter))
            {
                effectiveMinFilter = isNearestFamily(params.minFilter) ? TextureCube::Filter::NearestMipmapNearest
                                                                       : TextureCube::Filter::LinearMipmapLinear;
            }
            else if (!willGenerateMipmaps && isMipmapFilter(params.minFilter))
            {
                effectiveMinFilter =
                    isNearestFamily(params.minFilter) ? TextureCube::Filter::Nearest : TextureCube::Filter::Linear;
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: %s: minFilter requires mipmaps but mipmaps won't be generated "
                    "(generateMipmaps=false, or internalFormat is a depth format), falling back to %s\n",
                    caller,
                    isNearestFamily(params.minFilter) ? "Nearest" : "Linear");
            }
            const GLint minFilter = static_cast<GLint>(effectiveMinFilter);

            GLuint id = 0;
            gl.glGenTextures(1, &id);
            if (id == 0)
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: %s: glGenTextures failed\n", caller);
                while (gl.glGetError() != GL_NO_ERROR)
                {
                }
                return 0;
            }

            while (gl.glGetError() != GL_NO_ERROR)
            {
            }

            GLint previousActiveUnit = static_cast<GLint>(TEXTURE0);
            gl.glGetIntegerv(ACTIVE_TEXTURE, &previousActiveUnit);
            if (gl.glGetError() != GL_NO_ERROR)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: %s: glGetIntegerv(ACTIVE_TEXTURE) failed, assuming TEXTURE0\n",
                    caller);
                previousActiveUnit = static_cast<GLint>(TEXTURE0);
            }
            gl.glActiveTexture(TEXTURE0);
            gl.glBindTexture(TEXTURE_CUBE_MAP, id);

            gl.glTexParameteri(TEXTURE_CUBE_MAP, TEXTURE_MIN_FILTER, minFilter);
            gl.glTexParameteri(TEXTURE_CUBE_MAP, TEXTURE_MAG_FILTER, static_cast<GLint>(params.magFilter));
            gl.glTexParameteri(TEXTURE_CUBE_MAP, TEXTURE_WRAP_S, static_cast<GLint>(params.wrapS));
            gl.glTexParameteri(TEXTURE_CUBE_MAP, TEXTURE_WRAP_T, static_cast<GLint>(params.wrapT));
            gl.glTexParameteri(TEXTURE_CUBE_MAP, TEXTURE_WRAP_R, static_cast<GLint>(params.wrapR));

            const GLenum paramErr = gl.glGetError();
            if (paramErr != GL_NO_ERROR)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: %s: glTexParameteri failed (0x%04X)\n",
                    caller,
                    static_cast<unsigned>(paramErr));
                gl.glBindTexture(TEXTURE_CUBE_MAP, 0);
                gl.glDeleteTextures(1, &id);
                gl.glActiveTexture(static_cast<GLenum>(previousActiveUnit));
                while (gl.glGetError() != GL_NO_ERROR)
                {
                }
                return 0;
            }

            GLenum format = RGBA;
            GLenum type = UNSIGNED_BYTE;
            selectUploadFormat(params.internalFormat, format, type);

            GLint previousUnpackAlignment = 4;
            if (faces != nullptr)
            {
                // Avoid row-alignment assumptions for future non-4-byte-aligned formats (e.g. single-channel)
                gl.glGetIntegerv(UNPACK_ALIGNMENT, &previousUnpackAlignment);
                gl.glPixelStorei(UNPACK_ALIGNMENT, 1);
            }

            for (int face = 0; face < 6; ++face)
            {
                const void* pixels = faces != nullptr ? faces[face].pixels : nullptr;
                const int faceWidth = faces != nullptr ? faces[face].width : allocateSize;
                const int faceHeight = faces != nullptr ? faces[face].height : allocateSize;

                gl.glTexImage2D(
                    TEXTURE_CUBE_MAP_POSITIVE_X + face,
                    0,
                    static_cast<GLint>(params.internalFormat),
                    faceWidth,
                    faceHeight,
                    0,
                    format,
                    type,
                    pixels);

                const GLenum err = gl.glGetError();
                if (err != GL_NO_ERROR)
                {
                    std::fprintf(
                        stderr,
                        "[lumenika::gl] WARNING: %s: glTexImage2D failed for face %d (0x%04X)\n",
                        caller,
                        face,
                        static_cast<unsigned>(err));
                    if (faces != nullptr)
                    {
                        gl.glPixelStorei(UNPACK_ALIGNMENT, previousUnpackAlignment);
                    }
                    gl.glBindTexture(TEXTURE_CUBE_MAP, 0);
                    gl.glDeleteTextures(1, &id);
                    gl.glActiveTexture(static_cast<GLenum>(previousActiveUnit));
                    while (gl.glGetError() != GL_NO_ERROR)
                    {
                    }
                    return 0;
                }
            }

            if (faces != nullptr)
            {
                gl.glPixelStorei(UNPACK_ALIGNMENT, previousUnpackAlignment);
            }

            if (willGenerateMipmaps)
            {
                gl.glGenerateMipmap(TEXTURE_CUBE_MAP);

                const GLenum err = gl.glGetError();
                if (err != GL_NO_ERROR)
                {
                    std::fprintf(
                        stderr,
                        "[lumenika::gl] WARNING: %s: glGenerateMipmap failed (0x%04X)\n",
                        caller,
                        static_cast<unsigned>(err));
                    gl.glBindTexture(TEXTURE_CUBE_MAP, 0);
                    gl.glDeleteTextures(1, &id);
                    gl.glActiveTexture(static_cast<GLenum>(previousActiveUnit));
                    while (gl.glGetError() != GL_NO_ERROR)
                    {
                    }
                    return 0;
                }
            }

            gl.glBindTexture(TEXTURE_CUBE_MAP, 0);
            gl.glActiveTexture(static_cast<GLenum>(previousActiveUnit));

            return id;
        }
    } // namespace

    TextureCube::TextureCube(TextureCube&& other) noexcept
        : m_id{ other.m_id },
          m_size{ other.m_size },
          m_params{ other.m_params }
    {
        other.m_id = 0;
        other.m_size = 0;
        other.m_params = {};
    }

    TextureCube& TextureCube::operator=(TextureCube&& other) noexcept
    {
        if (this != &other)
        {
            release();
            m_id = other.m_id;
            m_size = other.m_size;
            m_params = other.m_params;
            other.m_id = 0;
            other.m_size = 0;
            other.m_params = {};
        }
        return *this;
    }

    void TextureCube::release()
    {
        if (m_id != 0 && Context::isInitialized())
        {
            Context::current().functions().glDeleteTextures(1, &m_id);
        }
        m_id = 0;
        m_size = 0;
        m_params = {};
    }

    TextureCube TextureCube::allocate(int size, const Params& params)
    {
        if (size <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: TextureCube::allocate(): invalid size\n");
            return {};
        }

        const unsigned int id = uploadCubeTexture(nullptr, size, params, "TextureCube::allocate()");
        if (id == 0)
        {
            return {};
        }
        return TextureCube{ id, size, params };
    }

    TextureCube TextureCube::fromMemory(const FaceData faces[6])
    {
        return fromMemory(faces, Params{});
    }

    TextureCube TextureCube::fromMemory(const FaceData faces[6], const Params& params)
    {
        if (faces == nullptr)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: TextureCube::fromMemory(): null faces pointer\n");
            return {};
        }

        const int expectedWidth = faces[0].width;
        const int expectedHeight = faces[0].height;
        if (expectedWidth <= 0 || expectedHeight <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: TextureCube::fromMemory(): invalid face dimensions\n");
            return {};
        }

        if (expectedWidth != expectedHeight)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: TextureCube::fromMemory(): cube faces must be square\n");
            return {};
        }

        if (!supportsFaceUpload(params.internalFormat))
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: TextureCube::fromMemory(): supported upload formats are "
                "InternalFormat::RGBA8 and InternalFormat::SRGB8_Alpha\n");
            return {};
        }

        for (int face = 0; face < 6; ++face)
        {
            if (faces[face].width != expectedWidth || faces[face].height != expectedHeight)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: TextureCube::fromMemory(): all faces must share identical dimensions\n");
                return {};
            }
            if (faces[face].width != faces[face].height)
            {
                std::fprintf(
                    stderr, "[lumenika::gl] WARNING: TextureCube::fromMemory(): face %d is not square\n", face);
                return {};
            }
            if (faces[face].pixels == nullptr)
            {
                std::fprintf(
                    stderr, "[lumenika::gl] WARNING: TextureCube::fromMemory(): face %d has null pixels\n", face);
                return {};
            }
        }

        const unsigned int id = uploadCubeTexture(faces, 0, params, "TextureCube::fromMemory()");
        if (id == 0)
        {
            return {};
        }

        // Use first face's width as the cube size
        return TextureCube{ id, expectedWidth, params };
    }

    void TextureCube::bind(GLuint unit) const
    {
        if (m_id == 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: TextureCube::bind(): texture is not valid\n");
            return;
        }

        const auto& ctx = Context::current();
        if (unit >= static_cast<GLuint>(ctx.maxCombinedTextureImageUnits()))
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: TextureCube::bind(): invalid texture unit %u\n", unit);
            return;
        }
        const auto& gl = ctx.functions();
        gl.glActiveTexture(TEXTURE0 + unit);
        gl.glBindTexture(TEXTURE_CUBE_MAP, m_id);
    }

    void TextureCube::unbind(GLuint unit)
    {
        const auto& ctx = Context::current();
        if (unit >= static_cast<GLuint>(ctx.maxCombinedTextureImageUnits()))
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: TextureCube::unbind(): invalid texture unit %u\n", unit);
            return;
        }
        const auto& gl = ctx.functions();
        gl.glActiveTexture(TEXTURE0 + unit);
        gl.glBindTexture(TEXTURE_CUBE_MAP, 0);
    }
} // namespace lmnk::gl
