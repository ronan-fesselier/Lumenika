#include "lumenika/gl/core/functions/Functions_3_2.h"

#include "loader/FunctionLoader.h"
#include "loader/FunctionPointers.h"
#include "Errors.h"

namespace lmnk::gl
{
    Functions_3_2::Functions_3_2()
        : Functions_3_1{}
    {}

    Functions_3_2::~Functions_3_2() {}

    GLenum Functions_3_2::glClientWaitSync(
        GLsync sync, GLbitfield flags, GLuint64 timeout, [[maybe_unused]] const char* caller) const
    {
        GLenum ret{ 0 };

        LUMENIKA_GL_CHECK_ERROR(ret = _lmnk_glClientWaitSync(sync, flags, timeout), caller);

        return ret;
    }

    GLvoid Functions_3_2::glDeleteSync(GLsync sync, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glDeleteSync(sync), caller);
    }

    GLvoid Functions_3_2::glDrawElementsBaseVertex(
        GLenum mode,
        GLsizei count,
        GLenum type,
        const GLvoid* indices,
        GLint basevertex,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glDrawElementsBaseVertex(mode, count, type, indices, basevertex), caller);
    }

    GLvoid Functions_3_2::glDrawElementsInstancedBaseVertex(
        GLenum mode,
        GLsizei count,
        GLenum type,
        const GLvoid* indices,
        GLsizei instancecount,
        GLint basevertex,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(
            _lmnk_glDrawElementsInstancedBaseVertex(mode, count, type, indices, instancecount, basevertex), caller);
    }

    GLvoid Functions_3_2::glDrawRangeElementsBaseVertex(
        GLenum mode,
        GLuint start,
        GLuint end,
        GLsizei count,
        GLenum type,
        const GLvoid* indices,
        GLint basevertex,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(
            _lmnk_glDrawRangeElementsBaseVertex(mode, start, end, count, type, indices, basevertex), caller);
    }

    GLsync Functions_3_2::glFenceSync(GLenum condition, GLbitfield flags, [[maybe_unused]] const char* caller) const
    {
        GLsync ret{ nullptr };

        LUMENIKA_GL_CHECK_ERROR(ret = _lmnk_glFenceSync(condition, flags), caller);

        return ret;
    }

    GLint Functions_3_2::glGetFragDataIndex(
        GLuint program, const GLchar* name, [[maybe_unused]] const char* caller) const
    {
        GLint ret{ 0 };

        LUMENIKA_GL_CHECK_ERROR(ret = _lmnk_glGetFragDataIndex(program, name), caller);

        return ret;
    }

    GLvoid Functions_3_2::glFramebufferTexture(
        GLenum target, GLenum attachment, GLuint texture, GLint level, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glFramebufferTexture(target, attachment, texture, level), caller);
    }

    GLvoid Functions_3_2::glGetBufferParameteri64v(
        GLenum target, GLenum pname, GLint64* params, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glGetBufferParameteri64v(target, pname, params), caller);
    }

    GLvoid Functions_3_2::glGetInteger64i_v(
        GLenum target, GLuint index, GLint64* data, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glGetInteger64i_v(target, index, data), caller);
    }

    GLvoid Functions_3_2::glGetInteger64v(GLenum pname, GLint64* data, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glGetInteger64v(pname, data), caller);
    }

    GLvoid Functions_3_2::glGetMultisamplefv(
        GLenum pname, GLuint index, GLfloat* val, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glGetMultisamplefv(pname, index, val), caller);
    }

    GLvoid Functions_3_2::glGetSynciv(
        GLsync sync, GLenum pname, GLsizei count, GLsizei* length, GLint* values, [[maybe_unused]] const char* caller)
        const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glGetSynciv(sync, pname, count, length, values), caller);
    }

    GLboolean Functions_3_2::glIsSync(GLsync sync, [[maybe_unused]] const char* caller) const
    {
        GLboolean ret{ false };

        LUMENIKA_GL_CHECK_ERROR(ret = _lmnk_glIsSync(sync), caller);

        return ret;
    }

    GLvoid Functions_3_2::glMultiDrawElementsBaseVertex(
        GLenum mode,
        const GLsizei* count,
        GLenum type,
        const GLvoid* const* indices,
        GLsizei drawcount,
        const GLint* basevertex,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(
            _lmnk_glMultiDrawElementsBaseVertex(mode, count, type, indices, drawcount, basevertex), caller);
    }

    GLvoid Functions_3_2::glProvokingVertex(GLenum mode, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glProvokingVertex(mode), caller);
    }

    GLvoid Functions_3_2::glSampleMaski(GLuint maskNumber, GLbitfield mask, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glSampleMaski(maskNumber, mask), caller);
    }

    GLvoid Functions_3_2::glTexImage2DMultisample(
        GLenum target,
        GLsizei samples,
        GLenum internalformat,
        GLsizei width,
        GLsizei height,
        GLboolean fixedsamplelocations,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(
            _lmnk_glTexImage2DMultisample(target, samples, internalformat, width, height, fixedsamplelocations),
            caller);
    }

    GLvoid Functions_3_2::glTexImage3DMultisample(
        GLenum target,
        GLsizei samples,
        GLenum internalformat,
        GLsizei width,
        GLsizei height,
        GLsizei depth,
        GLboolean fixedsamplelocations,
        [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(
            _lmnk_glTexImage3DMultisample(target, samples, internalformat, width, height, depth, fixedsamplelocations),
            caller);
    }

    GLvoid Functions_3_2::glWaitSync(
        GLsync sync, GLbitfield flags, GLuint64 timeout, [[maybe_unused]] const char* caller) const
    {
        LUMENIKA_GL_CHECK_ERROR(_lmnk_glWaitSync(sync, flags, timeout), caller);
    }

    bool Functions_3_2::initialize()
    {
        Functions_3_1::initialize();

        if (m_loaded)
        {
            return m_loaded;
        }

        FunctionLoader loader;

        _lmnk_glClientWaitSync =
            reinterpret_cast<GLenum (*)(GLsync, GLbitfield, GLuint64)>(loader.loadFunctionPtr("glClientWaitSync"));
        _lmnk_glDeleteSync = reinterpret_cast<GLvoid (*)(GLsync)>(loader.loadFunctionPtr("glDeleteSync"));
        _lmnk_glDrawElementsBaseVertex = reinterpret_cast<GLvoid (*)(GLenum, GLsizei, GLenum, const GLvoid*, GLint)>(
            loader.loadFunctionPtr("glDrawElementsBaseVertex"));
        _lmnk_glDrawElementsInstancedBaseVertex =
            reinterpret_cast<GLvoid (*)(GLenum, GLsizei, GLenum, const GLvoid*, GLsizei, GLint)>(
                loader.loadFunctionPtr("glDrawElementsInstancedBaseVertex"));
        _lmnk_glDrawRangeElementsBaseVertex =
            reinterpret_cast<GLvoid (*)(GLenum, GLuint, GLuint, GLsizei, GLenum, const GLvoid*, GLint)>(
                loader.loadFunctionPtr("glDrawRangeElementsBaseVertex"));
        _lmnk_glFenceSync = reinterpret_cast<GLsync (*)(GLenum, GLbitfield)>(loader.loadFunctionPtr("glFenceSync"));
        _lmnk_glFramebufferTexture =
            reinterpret_cast<GLvoid (*)(GLenum, GLenum, GLuint, GLint)>(loader.loadFunctionPtr("glFramebufferTexture"));
        _lmnk_glGetBufferParameteri64v =
            reinterpret_cast<GLvoid (*)(GLenum, GLenum, GLint64*)>(loader.loadFunctionPtr("glGetBufferParameteri64v"));
        _lmnk_glGetFragDataIndex =
            reinterpret_cast<GLint (*)(GLuint, const GLchar*)>(loader.loadFunctionPtr("glGetFragDataIndex"));
        _lmnk_glGetInteger64i_v =
            reinterpret_cast<GLvoid (*)(GLenum, GLuint, GLint64*)>(loader.loadFunctionPtr("glGetInteger64i_v"));
        _lmnk_glGetInteger64v =
            reinterpret_cast<GLvoid (*)(GLenum, GLint64*)>(loader.loadFunctionPtr("glGetInteger64v"));
        _lmnk_glGetMultisamplefv =
            reinterpret_cast<GLvoid (*)(GLenum, GLuint, GLfloat*)>(loader.loadFunctionPtr("glGetMultisamplefv"));
        _lmnk_glGetSynciv = reinterpret_cast<GLvoid (*)(GLsync, GLenum, GLsizei, GLsizei*, GLint*)>(
            loader.loadFunctionPtr("glGetSynciv"));
        _lmnk_glIsSync = reinterpret_cast<GLboolean (*)(GLsync)>(loader.loadFunctionPtr("glIsSync"));
        _lmnk_glMultiDrawElementsBaseVertex =
            reinterpret_cast<GLvoid (*)(GLenum, const GLsizei*, GLenum, const GLvoid* const*, GLsizei, const GLint*)>(
                loader.loadFunctionPtr("glMultiDrawElementsBaseVertex"));
        _lmnk_glProvokingVertex = reinterpret_cast<GLvoid (*)(GLenum)>(loader.loadFunctionPtr("glProvokingVertex"));
        _lmnk_glSampleMaski =
            reinterpret_cast<GLvoid (*)(GLuint maskNumber, GLbitfield)>(loader.loadFunctionPtr("glSampleMaski"));
        _lmnk_glTexImage2DMultisample =
            reinterpret_cast<GLvoid (*)(GLenum, GLsizei, GLenum, GLsizei, GLsizei, GLboolean)>(
                loader.loadFunctionPtr("glTexImage2DMultisample"));
        _lmnk_glTexImage3DMultisample =
            reinterpret_cast<GLvoid (*)(GLenum, GLsizei, GLenum, GLsizei, GLsizei, GLsizei, GLboolean)>(
                loader.loadFunctionPtr("glTexImage3DMultisample"));
        _lmnk_glWaitSync =
            reinterpret_cast<GLvoid (*)(GLsync, GLbitfield, GLuint64)>(loader.loadFunctionPtr("glWaitSync"));

        return m_loaded = true;
    }
} // namespace lmnk::gl
