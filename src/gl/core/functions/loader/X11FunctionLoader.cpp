#ifdef __linux__

    #include "FunctionLoader.h"

    #include <GL/glx.h>

namespace lmnk::gl
{
    FunctionLoader::FunctionLoader() {}

    FunctionLoader::~FunctionLoader() {}

    void* FunctionLoader::loadFunctionPtr(const char* p_name) const
    {
        return reinterpret_cast<void*>(::glXGetProcAddress(reinterpret_cast<const GLubyte*>(p_name)));
    }
} // namespace lmnk::gl

#endif //! __linux__
