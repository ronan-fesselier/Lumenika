#include "lumenika/gl/core/Context.h"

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

        while (::glGetError() != GL_NO_ERROR)
        {
        }

        s_instance.m_initialized = s_instance.m_functions.initialize();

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
