#include "lumenika/gl/core/functions/Functions_4_4.h"

#include "loader/FunctionLoader.h"
#include "loader/FunctionPointers.h"
#include "Errors.h"

namespace lmnk::gl
{
    Functions_4_4::Functions_4_4()
        : Functions_4_3{}
    {}

    Functions_4_4::~Functions_4_4() {}

    GLvoid Functions_4_4::glBindBuffersBase(
        GLenum target, GLuint first, GLsizei count, const GLuint* buffers, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glBindBuffersBase(target, first, count, buffers), caller);
    }

    GLvoid Functions_4_4::glBindBuffersRange(
        GLenum target,
        GLuint first,
        GLsizei count,
        const GLuint* buffers,
        const GLintptr* offsets,
        const GLsizeiptr* sizes,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glBindBuffersRange(target, first, count, buffers, offsets, sizes), caller);
    }

    GLvoid Functions_4_4::glBindImageTextures(
        GLuint first, GLsizei count, const GLuint* textures, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glBindImageTextures(first, count, textures), caller);
    }

    GLvoid Functions_4_4::glBindSamplers(
        GLuint first, GLsizei count, const GLuint* samplers, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glBindSamplers(first, count, samplers), caller);
    }

    GLvoid Functions_4_4::glBindTextures(
        GLuint first, GLsizei count, const GLuint* textures, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glBindTextures(first, count, textures), caller);
    }

    GLvoid Functions_4_4::glBindVertexBuffers(
        GLuint first,
        GLsizei count,
        const GLuint* buffers,
        const GLintptr* offsets,
        const GLsizei* strides,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glBindVertexBuffers(first, count, buffers, offsets, strides), caller);
    }

    GLvoid Functions_4_4::glBufferStorage(
        GLenum target, GLsizeiptr size, const GLvoid* data, GLbitfield flags, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glBufferStorage(target, size, data, flags), caller);
    }

    GLvoid Functions_4_4::glClearTexImage(
        GLuint texture,
        GLint level,
        GLenum format,
        GLenum type,
        const GLvoid* data,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glClearTexImage(texture, level, format, type, data), caller);
    }

    GLvoid Functions_4_4::glClearTexSubImage(
        GLuint texture,
        GLint level,
        GLint xoffset,
        GLint yoffset,
        GLint zoffset,
        GLsizei width,
        GLsizei height,
        GLsizei depth,
        GLenum format,
        GLenum type,
        const GLvoid* data,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(
            _lmnk_glClearTexSubImage(
                texture, level, xoffset, yoffset, zoffset, width, height, depth, format, type, data),
            caller);
    }

    bool Functions_4_4::initialize()
    {
        Functions_4_3::initialize();

        if (m_loaded)
        {
            return m_loaded;
        }

        FunctionLoader loader;

        _lmnk_glBindBuffersBase = reinterpret_cast<GLvoid (*)(GLenum, GLuint, GLsizei, const GLuint*)>(
            loader.loadFunctionPtr("glBindBuffersBase"));
        _lmnk_glBindBuffersRange =
            reinterpret_cast<GLvoid (*)(GLenum, GLuint, GLsizei, const GLuint*, const GLintptr*, const GLsizeiptr*)>(
                loader.loadFunctionPtr("glBindBuffersRange"));
        _lmnk_glBindImageTextures =
            reinterpret_cast<GLvoid (*)(GLuint, GLsizei, const GLuint*)>(loader.loadFunctionPtr("glBindImageTextures"));
        _lmnk_glBindSamplers =
            reinterpret_cast<GLvoid (*)(GLuint, GLsizei, const GLuint*)>(loader.loadFunctionPtr("glBindSamplers"));
        _lmnk_glBindTextures =
            reinterpret_cast<GLvoid (*)(GLuint, GLsizei, const GLuint*)>(loader.loadFunctionPtr("glBindTextures"));
        _lmnk_glBindVertexBuffers =
            reinterpret_cast<GLvoid (*)(GLuint, GLsizei, const GLuint*, const GLintptr*, const GLsizei*)>(
                loader.loadFunctionPtr("glBindVertexBuffers"));
        _lmnk_glBufferStorage = reinterpret_cast<GLvoid (*)(GLenum, GLsizeiptr, const GLvoid*, GLbitfield)>(
            loader.loadFunctionPtr("glBufferStorage"));
        _lmnk_glClearTexImage = reinterpret_cast<GLvoid (*)(GLuint, GLint, GLenum, GLenum, const GLvoid*)>(
            loader.loadFunctionPtr("glClearTexImage"));
        _lmnk_glClearTexSubImage = reinterpret_cast<GLvoid (*)(
            GLuint, GLint, GLint, GLint, GLint, GLsizei, GLsizei, GLsizei, GLenum, GLenum, const GLvoid*)>(
            loader.loadFunctionPtr("glClearTexSubImage"));

        return m_loaded = true;
    }
} // namespace lmnk::gl
