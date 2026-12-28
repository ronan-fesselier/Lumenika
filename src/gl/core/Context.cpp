#include "lumenika/gl/core/Context.h"

#include "lumenika/gfx/pipeline/Bindings.h"

#include "Platform.h"

#include <cstdio>
#include <cstdlib>

namespace lmnk::gl
{
    thread_local Context Context::s_instance;

    namespace
    {
        bool parseGlVersion(const char* versionStr, int& major, int& minor)
        {
            char* afterMajor = nullptr;
            const long parsedMajor = std::strtol(versionStr, &afterMajor, 10);
            if (afterMajor == versionStr || *afterMajor != '.')
            {
                return false;
            }

            char* afterMinor = nullptr;
            const long parsedMinor = std::strtol(afterMajor + 1, &afterMinor, 10);
            if (afterMinor == afterMajor + 1)
            {
                return false;
            }

            major = static_cast<int>(parsedMajor);
            minor = static_cast<int>(parsedMinor);
            return true;
        }

        void queryLimit(const Functions& f, GLenum pname, int& out, int fallback, const char* pnameStr)
        {
            while (f.glGetError() != GL_NO_ERROR)
            {
            }

            f.glGetIntegerv(pname, &out);

            const GLenum err = f.glGetError();
            if (err != GL_NO_ERROR || out <= 0)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: Context::initialize(): failed to query %s (error 0x%04X), falling "
                    "back to %d\n",
                    pnameStr,
                    static_cast<unsigned>(err),
                    fallback);
                out = fallback;
            }
        }
    } // namespace

    bool Context::initialize()
    {
        if (s_instance.m_initialized)
        {
            return true;
        }

        const GLubyte* versionStr = ::glGetString(GL_VERSION);
        if (!versionStr ||
            !parseGlVersion(reinterpret_cast<const char*>(versionStr), s_instance.m_major, s_instance.m_minor))
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Context::initialize(): failed to query/parse GL_VERSION (got: %s)\n",
                versionStr ? reinterpret_cast<const char*>(versionStr) : "<null>");
            return false;
        }
        s_instance.m_versionString = reinterpret_cast<const char*>(versionStr);

        while (::glGetError() != GL_NO_ERROR)
        {
        }

        s_instance.m_initialized = s_instance.m_functions.initialize();
        if (s_instance.m_initialized)
        {
            const auto& f = s_instance.m_functions;

            const GLubyte* vendorStr = f.glGetString(GL_VENDOR);
            s_instance.m_vendor = vendorStr ? reinterpret_cast<const char*>(vendorStr) : "";

            const GLubyte* rendererStr = f.glGetString(GL_RENDERER);
            s_instance.m_renderer = rendererStr ? reinterpret_cast<const char*>(rendererStr) : "";

            queryLimit(f, GL_MAX_COLOR_ATTACHMENTS, s_instance.m_maxColorAttachments, 8, "GL_MAX_COLOR_ATTACHMENTS");
            queryLimit(f, GL_MAX_PATCH_VERTICES, s_instance.m_maxPatchVertices, 1, "GL_MAX_PATCH_VERTICES");
            queryLimit(
                f, GL_MAX_TEXTURE_IMAGE_UNITS, s_instance.m_maxTextureImageUnits, 16, "GL_MAX_TEXTURE_IMAGE_UNITS");
            queryLimit(
                f,
                GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS,
                s_instance.m_maxCombinedTextureImageUnits,
                48,
                "GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS");
            queryLimit(f, GL_MAX_VERTEX_ATTRIBS, s_instance.m_maxVertexAttribs, 16, "GL_MAX_VERTEX_ATTRIBS");
            queryLimit(
                f,
                GL_MAX_UNIFORM_BUFFER_BINDINGS,
                s_instance.m_maxUniformBufferBindings,
                36,
                "GL_MAX_UNIFORM_BUFFER_BINDINGS");
            queryLimit(
                f, GL_MAX_UNIFORM_BLOCK_SIZE, s_instance.m_maxUniformBlockSize, 16384, "GL_MAX_UNIFORM_BLOCK_SIZE");
            queryLimit(
                f,
                GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS,
                s_instance.m_maxShaderStorageBufferBindings,
                8,
                "GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS");
            queryLimit(
                f,
                GL_SHADER_STORAGE_BUFFER_OFFSET_ALIGNMENT,
                s_instance.m_shaderStorageBufferOffsetAlignment,
                256,
                "GL_SHADER_STORAGE_BUFFER_OFFSET_ALIGNMENT");
        }

        {
            for (unsigned int binding : { gfx::UboBindings::CAMERA_BLOCK,
                                          gfx::UboBindings::AMBIENT_LIGHT_BLOCK,
                                          gfx::UboBindings::DIRECTIONAL_LIGHT_BLOCK,
                                          gfx::UboBindings::SHADOW_MATRICES_BLOCK,
                                          gfx::UboBindings::SHADOW_DEPTH_BLOCK,
                                          gfx::UboBindings::MATERIAL_BLOCK })
            {
                if (binding >= static_cast<unsigned int>(s_instance.m_maxUniformBufferBindings))
                {
                    std::fprintf(
                        stderr,
                        "[lumenika::gl] WARNING: Context::initialize(): UboBindings constant (%u) exceeds "
                        "GL_MAX_UNIFORM_BUFFER_BINDINGS (%d) on this context\n",
                        binding,
                        s_instance.m_maxUniformBufferBindings);
                }
            }
        }

        {
            for (unsigned int binding : { gfx::SsboBindings::PUNCTUAL_LIGHTS_BLOCK })
            {
                if (binding >= static_cast<unsigned int>(s_instance.m_maxShaderStorageBufferBindings))
                {
                    std::fprintf(
                        stderr,
                        "[lumenika::gl] WARNING: Context::initialize(): SsboBindings constant (%u) exceeds "
                        "GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS (%d) on this context\n",
                        binding,
                        s_instance.m_maxShaderStorageBufferBindings);
                }
            }
        }

        return s_instance.m_initialized;
    }

    bool Context::isInitialized() noexcept
    {
        return s_instance.m_initialized;
    }

    Context& Context::current()
    {
        if (!s_instance.m_initialized)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] FATAL: Context::current(): called before initialize() on this thread. Aborting.\n");
            std::abort();
        }
        return s_instance;
    }
} // namespace lmnk::gl
