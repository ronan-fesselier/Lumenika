#include "lumenika/gl/core/functions/Functions_3_3.h"

#include "loader/FunctionLoader.h"
#include "loader/FunctionPointers.h"
#include "Errors.h"

namespace lmnk::gl
{
    Functions_3_3::Functions_3_3()
        : Functions_3_2{}
    {}

    Functions_3_3::~Functions_3_3() {}

    GLvoid Functions_3_3::glBindFragDataLocationIndexed(
        GLuint program, GLuint colorNumber, GLuint index, const GLchar* name, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glBindFragDataLocationIndexed(program, colorNumber, index, name), caller);
    }

    GLvoid Functions_3_3::glBindSampler(GLuint unit, GLuint sampler, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glBindSampler(unit, sampler), caller);
    }

    GLvoid Functions_3_3::glColorP3ui(GLenum type, GLuint color, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glColorP3ui(type, color), caller);
    }

    GLvoid Functions_3_3::glColorP3uiv(GLenum type, const GLuint* color, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glColorP3uiv(type, color), caller);
    }

    GLvoid Functions_3_3::glColorP4ui(GLenum type, GLuint color, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glColorP4ui(type, color), caller);
    }

    GLvoid Functions_3_3::glColorP4uiv(GLenum type, const GLuint* color, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glColorP4uiv(type, color), caller);
    }

    GLvoid Functions_3_3::glDeleteSamplers(
        GLsizei count, const GLuint* samplers, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glDeleteSamplers(count, samplers), caller);
    }

    GLvoid Functions_3_3::glGenSamplers(GLsizei count, GLuint* samplers, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glGenSamplers(count, samplers), caller);
    }

    GLvoid Functions_3_3::glGetQueryObjecti64v(
        GLuint id, GLenum pname, GLint64* params, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glGetQueryObjecti64v(id, pname, params), caller);
    }

    GLvoid Functions_3_3::glGetQueryObjectui64v(
        GLuint id, GLenum pname, GLuint64* params, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glGetQueryObjectui64v(id, pname, params), caller);
    }

    GLvoid Functions_3_3::glGetSamplerParameterfv(
        GLuint sampler, GLenum pname, GLfloat* params, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glGetSamplerParameterfv(sampler, pname, params), caller);
    }

    GLvoid Functions_3_3::glGetSamplerParameteriv(
        GLuint sampler, GLenum pname, GLint* params, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glGetSamplerParameteriv(sampler, pname, params), caller);
    }

    GLvoid Functions_3_3::glGetSamplerParameterIuiv(
        GLuint sampler, GLenum pname, GLuint* params, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glGetSamplerParameterIuiv(sampler, pname, params), caller);
    }

    GLvoid Functions_3_3::glGetSamplerParameterIiv(
        GLuint sampler, GLenum pname, GLint* params, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glGetSamplerParameterIiv(sampler, pname, params), caller);
    }

    GLboolean Functions_3_3::glIsSampler(GLuint sampler, [[maybe_unused]] const char* caller) const
    {
        GLboolean ret{ false };

        LUMENIKA_GL_CHECK_ERROR(ret = _lmnk_glIsSampler(sampler), caller);

        return ret;
    }

    GLvoid Functions_3_3::glMultiTexCoordP1ui(
        GLenum texture, GLenum type, GLuint coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glMultiTexCoordP1ui(texture, type, coords), caller);
    }

    GLvoid Functions_3_3::glMultiTexCoordP1uiv(
        GLenum texture, GLenum type, const GLuint* coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glMultiTexCoordP1uiv(texture, type, coords), caller);
    }

    GLvoid Functions_3_3::glMultiTexCoordP2ui(
        GLenum texture, GLenum type, GLuint coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glMultiTexCoordP2ui(texture, type, coords), caller);
    }

    GLvoid Functions_3_3::glMultiTexCoordP2uiv(
        GLenum texture, GLenum type, const GLuint* coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glMultiTexCoordP2uiv(texture, type, coords), caller);
    }

    GLvoid Functions_3_3::glMultiTexCoordP3ui(
        GLenum texture, GLenum type, GLuint coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glMultiTexCoordP3ui(texture, type, coords), caller);
    }

    GLvoid Functions_3_3::glMultiTexCoordP3uiv(
        GLenum texture, GLenum type, const GLuint* coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glMultiTexCoordP3uiv(texture, type, coords), caller);
    }

    GLvoid Functions_3_3::glMultiTexCoordP4ui(
        GLenum texture, GLenum type, GLuint coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glMultiTexCoordP4ui(texture, type, coords), caller);
    }

    GLvoid Functions_3_3::glMultiTexCoordP4uiv(
        GLenum texture, GLenum type, const GLuint* coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glMultiTexCoordP4uiv(texture, type, coords), caller);
    }

    GLvoid Functions_3_3::glNormalP3ui(GLenum type, GLuint coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glNormalP3ui(type, coords), caller);
    }

    GLvoid Functions_3_3::glNormalP3uiv(GLenum type, const GLuint* coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glNormalP3uiv(type, coords), caller);
    }

    GLvoid Functions_3_3::glQueryCounter(GLuint id, GLenum target, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glQueryCounter(id, target), caller);
    }

    GLvoid Functions_3_3::glSamplerParameterf(
        GLuint sampler, GLenum pname, GLfloat param, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glSamplerParameterf(sampler, pname, param), caller);
    }

    GLvoid Functions_3_3::glSamplerParameterfv(
        GLuint sampler, GLenum pname, const GLfloat* param, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glSamplerParameterfv(sampler, pname, param), caller);
    }

    GLvoid Functions_3_3::glSamplerParameteri(
        GLuint sampler, GLenum pname, GLint param, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glSamplerParameteri(sampler, pname, param), caller);
    }

    GLvoid Functions_3_3::glSamplerParameterIiv(
        GLuint sampler, GLenum pname, const GLint* param, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glSamplerParameterIiv(sampler, pname, param), caller);
    }

    GLvoid Functions_3_3::glSamplerParameterIuiv(
        GLuint sampler, GLenum pname, const GLuint* param, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glSamplerParameterIuiv(sampler, pname, param), caller);
    }

    GLvoid Functions_3_3::glSamplerParameteriv(
        GLuint sampler, GLenum pname, const GLint* param, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glSamplerParameteriv(sampler, pname, param), caller);
    }

    GLvoid Functions_3_3::glSecondaryColorP3ui(GLenum type, GLuint color, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glSecondaryColorP3ui(type, color), caller);
    }

    GLvoid Functions_3_3::glSecondaryColorP3uiv(
        GLenum type, const GLuint* color, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glSecondaryColorP3uiv(type, color), caller);
    }

    GLvoid Functions_3_3::glTexCoordP1ui(GLenum type, GLuint coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glTexCoordP1ui(type, coords), caller);
    }

    GLvoid Functions_3_3::glTexCoordP1uiv(GLenum type, const GLuint* coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glTexCoordP1uiv(type, coords), caller);
    }

    GLvoid Functions_3_3::glTexCoordP2ui(GLenum type, GLuint coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glTexCoordP2ui(type, coords), caller);
    }

    GLvoid Functions_3_3::glTexCoordP2uiv(GLenum type, const GLuint* coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glTexCoordP2uiv(type, coords), caller);
    }

    GLvoid Functions_3_3::glTexCoordP3ui(GLenum type, GLuint coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glTexCoordP3ui(type, coords), caller);
    }

    GLvoid Functions_3_3::glTexCoordP3uiv(GLenum type, const GLuint* coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glTexCoordP3uiv(type, coords), caller);
    }

    GLvoid Functions_3_3::glTexCoordP4ui(GLenum type, GLuint coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glTexCoordP4ui(type, coords), caller);
    }

    GLvoid Functions_3_3::glTexCoordP4uiv(GLenum type, const GLuint* coords, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glTexCoordP4uiv(type, coords), caller);
    }

    GLvoid Functions_3_3::glVertexAttribDivisor(GLuint index, GLuint divisor, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glVertexAttribDivisor(index, divisor), caller);
    }

    GLvoid Functions_3_3::glVertexAttribP1ui(
        GLuint index, GLenum type, GLboolean normalized, GLuint value, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glVertexAttribP1ui(index, type, normalized, value), caller);
    }

    GLvoid Functions_3_3::glVertexAttribP1uiv(
        GLuint index, GLenum type, GLboolean normalized, const GLuint* value, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glVertexAttribP1uiv(index, type, normalized, value), caller);
    }

    GLvoid Functions_3_3::glVertexAttribP2ui(
        GLuint index, GLenum type, GLboolean normalized, GLuint value, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glVertexAttribP2ui(index, type, normalized, value), caller);
    }

    GLvoid Functions_3_3::glVertexAttribP2uiv(
        GLuint index, GLenum type, GLboolean normalized, const GLuint* value, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glVertexAttribP2uiv(index, type, normalized, value), caller);
    }

    GLvoid Functions_3_3::glVertexAttribP3ui(
        GLuint index, GLenum type, GLboolean normalized, GLuint value, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glVertexAttribP3ui(index, type, normalized, value), caller);
    }

    GLvoid Functions_3_3::glVertexAttribP3uiv(
        GLuint index, GLenum type, GLboolean normalized, const GLuint* value, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glVertexAttribP3uiv(index, type, normalized, value), caller);
    }

    GLvoid Functions_3_3::glVertexAttribP4ui(
        GLuint index, GLenum type, GLboolean normalized, GLuint value, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glVertexAttribP4ui(index, type, normalized, value), caller);
    }

    GLvoid Functions_3_3::glVertexAttribP4uiv(
        GLuint index, GLenum type, GLboolean normalized, const GLuint* value, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glVertexAttribP4uiv(index, type, normalized, value), caller);
    }

    GLvoid Functions_3_3::glVertexP2ui(GLenum type, GLuint value, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glVertexP2ui(type, value), caller);
    }

    GLvoid Functions_3_3::glVertexP2uiv(GLenum type, const GLuint* value, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glVertexP2uiv(type, value), caller);
    }

    GLvoid Functions_3_3::glVertexP3ui(GLenum type, GLuint value, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glVertexP3ui(type, value), caller);
    }

    GLvoid Functions_3_3::glVertexP3uiv(GLenum type, const GLuint* value, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glVertexP3uiv(type, value), caller);
    }

    GLvoid Functions_3_3::glVertexP4ui(GLenum type, GLuint value, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glVertexP4ui(type, value), caller);
    }

    GLvoid Functions_3_3::glVertexP4uiv(GLenum type, const GLuint* value, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glVertexP4uiv(type, value), caller);
    }

    bool Functions_3_3::initialize()
    {
        Functions_3_2::initialize();

        if (m_loaded)
        {
            return m_loaded;
        }

        FunctionLoader loader;

        _lmnk_glBindFragDataLocationIndexed = reinterpret_cast<GLvoid (*)(GLuint, GLuint, GLuint, const GLchar*)>(
            loader.loadFunctionPtr("glBindFragDataLocationIndexed"));
        _lmnk_glBindSampler = reinterpret_cast<GLvoid (*)(GLuint, GLuint)>(loader.loadFunctionPtr("glBindSampler"));
        _lmnk_glColorP3ui = reinterpret_cast<GLvoid (*)(GLenum, GLuint)>(loader.loadFunctionPtr("glColorP3ui"));
        _lmnk_glColorP3uiv =
            reinterpret_cast<GLvoid (*)(GLenum, const GLuint*)>(loader.loadFunctionPtr("glColorP3uiv"));
        _lmnk_glColorP4ui = reinterpret_cast<GLvoid (*)(GLenum, GLuint)>(loader.loadFunctionPtr("glColorP4ui"));
        _lmnk_glColorP4uiv =
            reinterpret_cast<GLvoid (*)(GLenum, const GLuint*)>(loader.loadFunctionPtr("glColorP4uiv"));
        _lmnk_glDeleteSamplers =
            reinterpret_cast<GLvoid (*)(GLsizei, const GLuint*)>(loader.loadFunctionPtr("glDeleteSamplers"));
        _lmnk_glGenSamplers = reinterpret_cast<GLvoid (*)(GLsizei, GLuint*)>(loader.loadFunctionPtr("glGenSamplers"));
        _lmnk_glGetQueryObjecti64v =
            reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLint64*)>(loader.loadFunctionPtr("glGetQueryObjecti64v"));
        _lmnk_glGetQueryObjectui64v =
            reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLuint64*)>(loader.loadFunctionPtr("glGetQueryObjectui64v"));
        _lmnk_glGetSamplerParameterfv =
            reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLfloat*)>(loader.loadFunctionPtr("glGetSamplerParameterfv"));
        _lmnk_glGetSamplerParameterIiv =
            reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLint*)>(loader.loadFunctionPtr("glGetSamplerParameterIiv"));
        _lmnk_glGetSamplerParameterIuiv =
            reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLuint*)>(loader.loadFunctionPtr("glGetSamplerParameterIuiv"));
        _lmnk_glGetSamplerParameteriv =
            reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLint*)>(loader.loadFunctionPtr("glGetSamplerParameteriv"));
        _lmnk_glIsSampler = reinterpret_cast<GLboolean (*)(GLuint)>(loader.loadFunctionPtr("glIsSampler"));
        _lmnk_glMultiTexCoordP1ui =
            reinterpret_cast<GLvoid (*)(GLenum, GLenum, GLuint)>(loader.loadFunctionPtr("glMultiTexCoordP1ui"));
        _lmnk_glMultiTexCoordP1uiv =
            reinterpret_cast<GLvoid (*)(GLenum, GLenum, const GLuint*)>(loader.loadFunctionPtr("glMultiTexCoordP1uiv"));
        _lmnk_glMultiTexCoordP2ui =
            reinterpret_cast<GLvoid (*)(GLenum, GLenum, GLuint)>(loader.loadFunctionPtr("glMultiTexCoordP2ui"));
        _lmnk_glMultiTexCoordP2uiv =
            reinterpret_cast<GLvoid (*)(GLenum, GLenum, const GLuint*)>(loader.loadFunctionPtr("glMultiTexCoordP2uiv"));
        _lmnk_glMultiTexCoordP3ui =
            reinterpret_cast<GLvoid (*)(GLenum, GLenum, GLuint)>(loader.loadFunctionPtr("glMultiTexCoordP3ui"));
        _lmnk_glMultiTexCoordP3uiv =
            reinterpret_cast<GLvoid (*)(GLenum, GLenum, const GLuint*)>(loader.loadFunctionPtr("glMultiTexCoordP3uiv"));
        _lmnk_glMultiTexCoordP4ui =
            reinterpret_cast<GLvoid (*)(GLenum, GLenum, GLuint)>(loader.loadFunctionPtr("glMultiTexCoordP4ui"));
        _lmnk_glMultiTexCoordP4uiv =
            reinterpret_cast<GLvoid (*)(GLenum, GLenum, const GLuint*)>(loader.loadFunctionPtr("glMultiTexCoordP4uiv"));
        _lmnk_glNormalP3ui = reinterpret_cast<GLvoid (*)(GLenum, GLuint)>(loader.loadFunctionPtr("glNormalP3ui"));
        _lmnk_glNormalP3uiv =
            reinterpret_cast<GLvoid (*)(GLenum, const GLuint*)>(loader.loadFunctionPtr("glNormalP3uiv"));
        _lmnk_glQueryCounter = reinterpret_cast<GLvoid (*)(GLuint, GLenum)>(loader.loadFunctionPtr("glQueryCounter"));
        _lmnk_glSamplerParameterf =
            reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLfloat)>(loader.loadFunctionPtr("glSamplerParameterf"));
        _lmnk_glSamplerParameterfv = reinterpret_cast<GLvoid (*)(GLuint, GLenum, const GLfloat*)>(
            loader.loadFunctionPtr("glSamplerParameterfv"));
        _lmnk_glSamplerParameteri =
            reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLint)>(loader.loadFunctionPtr("glSamplerParameteri"));
        _lmnk_glSamplerParameterIiv =
            reinterpret_cast<GLvoid (*)(GLuint, GLenum, const GLint*)>(loader.loadFunctionPtr("glSamplerParameterIiv"));
        _lmnk_glSamplerParameterIuiv = reinterpret_cast<GLvoid (*)(GLuint, GLenum, const GLuint*)>(
            loader.loadFunctionPtr("glSamplerParameterIuiv"));
        _lmnk_glSamplerParameteriv =
            reinterpret_cast<GLvoid (*)(GLuint, GLenum, const GLint*)>(loader.loadFunctionPtr("glSamplerParameteriv"));
        _lmnk_glSecondaryColorP3ui =
            reinterpret_cast<GLvoid (*)(GLenum, GLuint)>(loader.loadFunctionPtr("glSecondaryColorP3ui"));
        _lmnk_glSecondaryColorP3uiv =
            reinterpret_cast<GLvoid (*)(GLenum, const GLuint*)>(loader.loadFunctionPtr("glSecondaryColorP3uiv"));
        _lmnk_glTexCoordP1ui = reinterpret_cast<GLvoid (*)(GLenum, GLuint)>(loader.loadFunctionPtr("glTexCoordP1ui"));
        _lmnk_glTexCoordP1uiv =
            reinterpret_cast<GLvoid (*)(GLenum, const GLuint*)>(loader.loadFunctionPtr("glTexCoordP1uiv"));
        _lmnk_glTexCoordP2ui = reinterpret_cast<GLvoid (*)(GLenum, GLuint)>(loader.loadFunctionPtr("glTexCoordP2ui"));
        _lmnk_glTexCoordP2uiv =
            reinterpret_cast<GLvoid (*)(GLenum, const GLuint*)>(loader.loadFunctionPtr("glTexCoordP2uiv"));
        _lmnk_glTexCoordP3ui = reinterpret_cast<GLvoid (*)(GLenum, GLuint)>(loader.loadFunctionPtr("glTexCoordP3ui"));
        _lmnk_glTexCoordP3uiv =
            reinterpret_cast<GLvoid (*)(GLenum, const GLuint*)>(loader.loadFunctionPtr("glTexCoordP3uiv"));
        _lmnk_glTexCoordP4ui = reinterpret_cast<GLvoid (*)(GLenum, GLuint)>(loader.loadFunctionPtr("glTexCoordP4ui"));
        _lmnk_glTexCoordP4uiv =
            reinterpret_cast<GLvoid (*)(GLenum, const GLuint*)>(loader.loadFunctionPtr("glTexCoordP4uiv"));
        _lmnk_glVertexAttribDivisor =
            reinterpret_cast<GLvoid (*)(GLuint, GLuint)>(loader.loadFunctionPtr("glVertexAttribDivisor"));
        _lmnk_glVertexAttribP1ui = reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLboolean, GLuint)>(
            loader.loadFunctionPtr("glVertexAttribP1ui"));
        _lmnk_glVertexAttribP1uiv = reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLboolean, const GLuint*)>(
            loader.loadFunctionPtr("glVertexAttribP1uiv"));
        _lmnk_glVertexAttribP2ui = reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLboolean, GLuint)>(
            loader.loadFunctionPtr("glVertexAttribP2ui"));
        _lmnk_glVertexAttribP2uiv = reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLboolean, const GLuint*)>(
            loader.loadFunctionPtr("glVertexAttribP2uiv"));
        _lmnk_glVertexAttribP3ui = reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLboolean, GLuint)>(
            loader.loadFunctionPtr("glVertexAttribP3ui"));
        _lmnk_glVertexAttribP3uiv = reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLboolean, const GLuint*)>(
            loader.loadFunctionPtr("glVertexAttribP3uiv"));
        _lmnk_glVertexAttribP4ui = reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLboolean, GLuint)>(
            loader.loadFunctionPtr("glVertexAttribP4ui"));
        _lmnk_glVertexAttribP4uiv = reinterpret_cast<GLvoid (*)(GLuint, GLenum, GLboolean, const GLuint*)>(
            loader.loadFunctionPtr("glVertexAttribP4uiv"));
        _lmnk_glVertexP2ui = reinterpret_cast<GLvoid (*)(GLenum, GLuint)>(loader.loadFunctionPtr("glVertexP2ui"));
        _lmnk_glVertexP2uiv =
            reinterpret_cast<GLvoid (*)(GLenum, const GLuint*)>(loader.loadFunctionPtr("glVertexP2uiv"));
        _lmnk_glVertexP3ui = reinterpret_cast<GLvoid (*)(GLenum, GLuint)>(loader.loadFunctionPtr("glVertexP3ui"));
        _lmnk_glVertexP3uiv =
            reinterpret_cast<GLvoid (*)(GLenum, const GLuint*)>(loader.loadFunctionPtr("glVertexP3uiv"));
        _lmnk_glVertexP4ui = reinterpret_cast<GLvoid (*)(GLenum, GLuint)>(loader.loadFunctionPtr("glVertexP4ui"));
        _lmnk_glVertexP4uiv =
            reinterpret_cast<GLvoid (*)(GLenum, const GLuint*)>(loader.loadFunctionPtr("glVertexP4uiv"));

        return m_loaded = true;
    }
} // namespace lmnk::gl
