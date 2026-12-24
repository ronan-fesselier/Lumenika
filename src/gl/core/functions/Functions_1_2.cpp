#include "lumenika/gl/core/functions/Functions_1_2.h"

#include "loader/FunctionLoader.h"
#include "loader/FunctionPointers.h"
#include "Errors.h"

namespace lmnk::gl
{
    Functions_1_2::Functions_1_2()
        : Functions_1_1{}
    {}

    Functions_1_2::~Functions_1_2() {}

    GLvoid Functions_1_2::glBlendColor(
        GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glBlendColor(red, green, blue, alpha), caller);
    }

    GLvoid Functions_1_2::glBlendEquation(GLenum mode, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glBlendEquation(mode), caller);
    }

    GLvoid Functions_1_2::glCopyTexSubImage3D(
        GLenum target,
        GLint level,
        GLint xoffset,
        GLint yoffset,
        GLint zoffset,
        GLint x,
        GLint y,
        GLsizei width,
        GLsizei height,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(
            _lmnk_glCopyTexSubImage3D(target, level, xoffset, yoffset, zoffset, x, y, width, height), caller);
    }

    GLvoid Functions_1_2::glDrawRangeElements(
        GLenum mode,
        GLuint start,
        GLuint end,
        GLsizei count,
        GLenum type,
        const GLvoid* indices,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glDrawRangeElements(mode, start, end, count, type, indices), caller);
    }

    GLvoid Functions_1_2::glTexImage3D(
        GLenum target,
        GLint level,
        GLint internalformat,
        GLsizei width,
        GLsizei height,
        GLsizei depth,
        GLint border,
        GLenum format,
        GLenum type,
        const GLvoid* pixels,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(
            _lmnk_glTexImage3D(target, level, internalformat, width, height, depth, border, format, type, pixels),
            caller);
    }

    GLvoid Functions_1_2::glTexSubImage3D(
        GLenum target,
        GLint level,
        GLint xoffset,
        GLint yoffset,
        GLint zoffset,
        GLsizei width,
        GLsizei height,
        GLsizei depth,
        GLenum format,
        GLenum type,
        const GLvoid* pixels,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(
            _lmnk_glTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, type, pixels),
            caller);
    }

    bool Functions_1_2::initialize()
    {
        if (m_loaded)
        {
            return m_loaded;
        }

        FunctionLoader loader;

        _lmnk_glBlendColor =
            reinterpret_cast<GLvoid (*)(GLfloat, GLfloat, GLfloat, GLfloat)>(loader.loadFunctionPtr("glBlendColor"));
        _lmnk_glBlendEquation = reinterpret_cast<GLvoid (*)(GLenum)>(loader.loadFunctionPtr("glBlendEquation"));
        _lmnk_glCopyTexSubImage3D =
            reinterpret_cast<GLvoid (*)(GLenum, GLint, GLint, GLint, GLint, GLint, GLint, GLsizei, GLsizei)>(
                loader.loadFunctionPtr("glCopyTexSubImage3D"));
        _lmnk_glDrawRangeElements =
            reinterpret_cast<GLvoid (*)(GLenum, GLuint, GLuint, GLsizei, GLenum, const GLvoid*)>(
                loader.loadFunctionPtr("glDrawRangeElements"));
        _lmnk_glTexImage3D = reinterpret_cast<GLvoid (*)(
            GLenum, GLint, GLint, GLsizei, GLsizei, GLsizei, GLint, GLenum, GLenum, const GLvoid*)>(
            loader.loadFunctionPtr("glTexImage3D"));
        _lmnk_glTexSubImage3D = reinterpret_cast<GLvoid (*)(
            GLenum, GLint, GLint, GLint, GLint, GLsizei, GLsizei, GLsizei, GLenum, GLenum, const GLvoid*)>(
            loader.loadFunctionPtr("glTexSubImage3D"));

        return m_loaded = true;
    }
} // namespace lmnk::gl
