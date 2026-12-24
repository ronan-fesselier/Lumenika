#ifdef _WIN32

    #include "FunctionLoader.h"

    #include <windows.h>

    #include <cstdint>
    #include <cstdio>

namespace lmnk::gl
{
    FunctionLoader::FunctionLoader() {}

    FunctionLoader::~FunctionLoader() {}

    void* FunctionLoader::loadFunctionPtr(const char* p_name) const
    {
        void* procAddress = reinterpret_cast<void*>(::wglGetProcAddress(p_name));

        std::uintptr_t addrVal = reinterpret_cast<std::uintptr_t>(procAddress);
        if (addrVal == 0 || addrVal == 1 || addrVal == 2 || addrVal == 3 || procAddress == reinterpret_cast<void*>(-1))
        {
            static HMODULE opengl32 = ::GetModuleHandleA("opengl32.dll");
            if (!opengl32)
            {
                opengl32 = ::LoadLibraryA("opengl32.dll");
            }
            procAddress = reinterpret_cast<void*>(::GetProcAddress(opengl32, p_name));
        }

        if (!procAddress)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: FunctionLoader::loadFunctionPtr(): GL function not found: %s\n",
                p_name);
            return nullptr;
        }

        return procAddress;
    }
} // namespace lmnk::gl

#endif //! _WIN32
