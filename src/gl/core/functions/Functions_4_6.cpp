#include "lumenika/gl/core/functions/Functions_4_6.h"

#include "loader/FunctionLoader.h"
#include "loader/FunctionPointers.h"
#include "Errors.h"

namespace lmnk::gl
{
    Functions_4_6::Functions_4_6()
        : Functions_4_5{}
    {}

    Functions_4_6::~Functions_4_6() {}

    GLvoid Functions_4_6::glMultiDrawArraysIndirectCount(
        GLenum mode,
        const GLvoid* indirect,
        GLintptr drawcount,
        GLsizei maxdrawcount,
        GLsizei stride,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(
            _lmnk_glMultiDrawArraysIndirectCount(mode, indirect, drawcount, maxdrawcount, stride), caller);
    }

    GLvoid Functions_4_6::glMultiDrawElementsIndirectCount(
        GLenum mode,
        GLenum type,
        const GLvoid* indirect,
        GLintptr drawcount,
        GLsizei maxdrawcount,
        GLsizei stride,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(
            _lmnk_glMultiDrawElementsIndirectCount(mode, type, indirect, drawcount, maxdrawcount, stride), caller);
    }

    GLvoid Functions_4_6::glPolygonOffsetClamp(
        GLfloat factor, GLfloat units, GLfloat clamp, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glPolygonOffsetClamp(factor, units, clamp), caller);
    }

    GLvoid Functions_4_6::glSpecializeShader(
        GLuint shader,
        const GLchar* pEntryPoint,
        GLuint numSpecializationConstants,
        const GLuint* pConstantIndex,
        const GLuint* pConstantValue,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(
            _lmnk_glSpecializeShader(shader, pEntryPoint, numSpecializationConstants, pConstantIndex, pConstantValue),
            caller);
    }

    bool Functions_4_6::initialize()
    {
        Functions_4_5::initialize();

        if (m_loaded)
        {
            return m_loaded;
        }

        FunctionLoader loader;

        _lmnk_glMultiDrawArraysIndirectCount =
            reinterpret_cast<GLvoid (*)(GLenum, const GLvoid*, GLintptr, GLsizei, GLsizei)>(
                loader.loadFunctionPtr("glMultiDrawArraysIndirectCount"));
        _lmnk_glMultiDrawElementsIndirectCount =
            reinterpret_cast<GLvoid (*)(GLenum mode, GLenum, const GLvoid*, GLintptr, GLsizei, GLsizei)>(
                loader.loadFunctionPtr("glMultiDrawElementsIndirectCount"));
        _lmnk_glPolygonOffsetClamp =
            reinterpret_cast<GLvoid (*)(GLfloat, GLfloat, GLfloat)>(loader.loadFunctionPtr("glPolygonOffsetClamp"));
        _lmnk_glSpecializeShader =
            reinterpret_cast<GLvoid (*)(GLuint, const GLchar*, GLuint, const GLuint*, const GLuint*)>(
                loader.loadFunctionPtr("glSpecializeShader"));

        return m_loaded = true;
    }
} // namespace lmnk::gl
