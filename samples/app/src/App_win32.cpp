#if defined(_WIN32)
    #include "../App.h"

    #include <lumenika/gl/core/Context.h>
    #include <Version.h>

    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif

    #ifndef NOMINMAX
        #define NOMINMAX
    #endif

    #include <windows.h>
    #include <windowsx.h>

    #include <GL/gl.h>
    #include <GL/wglext.h>

    #include <atomic>
    #include <bit>
    #include <cstdint>
    #include <cstdio>
    #include <memory>
    #include <type_traits>

namespace lmnk::samples
{
    namespace
    {
        template <typename T>
        T loadWglProc(const char* name)
        {
            static_assert(std::is_pointer_v<T>, "T must be a pointer type");
            static_assert(sizeof(T) == sizeof(std::uintptr_t), "Unexpected pointer size mismatch");

            const ::PROC raw = ::wglGetProcAddress(name);
            if (!raw)
            {
                return nullptr;
            }

            const std::uintptr_t addr = reinterpret_cast<std::uintptr_t>(raw);
            return std::bit_cast<T>(addr);
        }

        std::atomic<bool> s_runGuard{ false };
        int s_width = 800;
        int s_height = 600;
        std::function<void(int, int)> s_onMouseMove;
        std::function<void(int, bool)> s_onMouseButton;
        std::function<void(float)> s_onScroll;
        int s_captureCount = 0;
        bool s_buttonDown[4] = {}; ///< Indexed by button id (1=left, 2=middle, 3=right)

        void pressMouseButton(::HWND hwnd, int button)
        {
            s_buttonDown[button] = true;
            if (s_captureCount == 0)
            {
                ::SetCapture(hwnd);
            }
            ++s_captureCount;
            if (s_onMouseButton)
            {
                s_onMouseButton(button, true);
            }
        }

        void releaseMouseButton(int button)
        {
            if (s_buttonDown[button])
            {
                s_buttonDown[button] = false;
                if (s_onMouseButton)
                {
                    s_onMouseButton(button, false);
                }
            }
            if (s_captureCount > 0)
            {
                --s_captureCount;
                if (s_captureCount == 0)
                {
                    ::ReleaseCapture();
                }
            }
        }

        void onCaptureLost()
        {
            for (int button = 1; button <= 3; ++button)
            {
                if (s_buttonDown[button])
                {
                    s_buttonDown[button] = false;
                    if (s_onMouseButton)
                    {
                        s_onMouseButton(button, false);
                    }
                }
            }
            s_captureCount = 0;
        }

        ::LRESULT CALLBACK wndProc(::HWND hwnd, ::UINT msg, ::WPARAM wParam, ::LPARAM lParam)
        {
            switch (msg)
            {
                case WM_CLOSE:
                    ::PostQuitMessage(0);
                    return 0;
                case WM_DESTROY:
                    ::PostQuitMessage(0);
                    return 0;
                case WM_KEYDOWN:
                    if (wParam == VK_ESCAPE)
                    {
                        ::PostQuitMessage(0);
                    }
                    return 0;
                case WM_SIZE:
                    s_width = LOWORD(lParam);
                    s_height = HIWORD(lParam);
                    return 0;
                case WM_MOUSEMOVE:
                    if (s_onMouseMove)
                    {
                        s_onMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
                    }
                    return 0;
                case WM_LBUTTONDOWN:
                    pressMouseButton(hwnd, 1);
                    return 0;
                case WM_LBUTTONUP:
                    releaseMouseButton(1);
                    return 0;
                case WM_RBUTTONDOWN:
                    pressMouseButton(hwnd, 3);
                    return 0;
                case WM_RBUTTONUP:
                    releaseMouseButton(3);
                    return 0;
                case WM_MBUTTONDOWN:
                    pressMouseButton(hwnd, 2);
                    return 0;
                case WM_MBUTTONUP:
                    releaseMouseButton(2);
                    return 0;
                case WM_CAPTURECHANGED:
                    onCaptureLost();
                    return 0;
                case WM_MOUSEWHEEL:
                    if (s_onScroll)
                    {
                        s_onScroll(static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / WHEEL_DELTA);
                    }
                    return 0;
                default:
                    return ::DefWindowProcA(hwnd, msg, wParam, lParam);
            }
        }
    } // namespace

    int run(
        const AppConfig& config,
        std::function<void()> onInit,
        std::function<void(int width, int height)> onRender,
        std::function<void()> onShutdown,
        std::function<void(int x, int y)> onMouseMove,
        std::function<void(int button, bool pressed)> onMouseButton,
        std::function<void(float delta)> onScroll)
    {
        if (!onRender)
        {
            std::fprintf(stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): onRender callback is required\n");
            return 1;
        }

        bool expected = false;
        if (!s_runGuard.compare_exchange_strong(expected, true))
        {
            std::fprintf(
                stderr,
                "[lumenika::samples] WARNING: lmnk::samples::run(): a run() call is already in progress on this "
                "process\n");
            return 1;
        }
        const auto releaseRunGuard = [](void*) { s_runGuard.store(false); };
        std::unique_ptr<void, decltype(releaseRunGuard)> runGuardScope(&s_runGuard, releaseRunGuard);

        const char* title = config.title ? config.title : "Lumenika";

        s_width = config.width;
        s_height = config.height;
        s_onMouseMove = onMouseMove;
        s_onMouseButton = onMouseButton;
        s_onScroll = onScroll;
        s_captureCount = 0;
        for (bool& down : s_buttonDown)
        {
            down = false;
        }

        ::HINSTANCE hInstance = ::GetModuleHandle(nullptr);
        if (!hInstance)
        {
            std::fprintf(stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): GetModuleHandle failed\n");
            return 1;
        }

        constexpr const char* TMP_CLASS_NAME = "lumenika_tmp";
        constexpr const char* APP_CLASS_NAME = "lumenika_app";

        ::ATOM tmpClassAtom = 0;
        ::HWND hwndTmp = nullptr;
        ::HDC hdcTmp = nullptr;
        ::HGLRC hrcTmp = nullptr;

        auto cleanupTmp = [&] {
            if (hrcTmp)
            {
                if (::wglGetCurrentContext() == hrcTmp)
                {
                    ::wglMakeCurrent(nullptr, nullptr);
                }
                ::wglDeleteContext(hrcTmp);
                hrcTmp = nullptr;
            }

            if (hdcTmp && hwndTmp)
            {
                ::ReleaseDC(hwndTmp, hdcTmp);
                hdcTmp = nullptr;
            }

            if (hwndTmp)
            {
                ::DestroyWindow(hwndTmp);
                hwndTmp = nullptr;
            }

            if (tmpClassAtom)
            {
                ::UnregisterClassA(TMP_CLASS_NAME, hInstance);
                tmpClassAtom = 0;
            }
        };

        // Temporary window to load WGL extensions
        ::WNDCLASSEXA wcTmp{};
        wcTmp.cbSize = sizeof(wcTmp);
        wcTmp.style = CS_OWNDC;
        wcTmp.lpfnWndProc = ::DefWindowProcA;
        wcTmp.hInstance = hInstance;
        wcTmp.lpszClassName = TMP_CLASS_NAME;
        tmpClassAtom = ::RegisterClassExA(&wcTmp);
        if (!tmpClassAtom)
        {
            std::fprintf(
                stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): RegisterClassExA(lumenika_tmp) failed\n");
            return 1;
        }

        hwndTmp = ::CreateWindowExA(
            0, TMP_CLASS_NAME, "", WS_OVERLAPPEDWINDOW, 0, 0, 1, 1, nullptr, nullptr, hInstance, nullptr);
        if (!hwndTmp)
        {
            std::fprintf(
                stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): CreateWindowExA(lumenika_tmp) failed\n");
            cleanupTmp();
            return 1;
        }

        hdcTmp = ::GetDC(hwndTmp);
        if (!hdcTmp)
        {
            std::fprintf(stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): GetDC(lumenika_tmp) failed\n");
            cleanupTmp();
            return 1;
        }

        ::PIXELFORMATDESCRIPTOR pfdTmp{};
        pfdTmp.nSize = sizeof(pfdTmp);
        pfdTmp.nVersion = 1;
        pfdTmp.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
        pfdTmp.iPixelType = PFD_TYPE_RGBA;
        pfdTmp.cColorBits = 32;
        pfdTmp.cDepthBits = 24;
        int pixelFormatTmp = ::ChoosePixelFormat(hdcTmp, &pfdTmp);
        if (pixelFormatTmp <= 0 || !::SetPixelFormat(hdcTmp, pixelFormatTmp, &pfdTmp))
        {
            std::fprintf(
                stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): SetPixelFormat(lumenika_tmp) failed\n");
            cleanupTmp();
            return 1;
        }

        hrcTmp = ::wglCreateContext(hdcTmp);
        if (!hrcTmp || !::wglMakeCurrent(hdcTmp, hrcTmp))
        {
            std::fprintf(
                stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): Temporary WGL context creation failed\n");
            cleanupTmp();
            return 1;
        }

        auto wglCreateContextAttribsARB =
            loadWglProc<::PFNWGLCREATECONTEXTATTRIBSARBPROC>("wglCreateContextAttribsARB");
        auto wglChoosePixelFormatARB = loadWglProc<::PFNWGLCHOOSEPIXELFORMATARBPROC>("wglChoosePixelFormatARB");

        if (!wglCreateContextAttribsARB || !wglChoosePixelFormatARB)
        {
            ::MessageBoxA(nullptr, "WGL extensions not available", "Error", MB_ICONERROR);
            cleanupTmp();
            return 1;
        }

        ::ATOM appClassAtom = 0;
        ::HWND hwnd = nullptr;
        ::HDC hdc = nullptr;
        ::HGLRC hrc = nullptr;

        auto cleanupApp = [&] {
            if (hrc)
            {
                ::wglMakeCurrent(nullptr, nullptr);
                ::wglDeleteContext(hrc);
                hrc = nullptr;
            }

            if (hdc && hwnd)
            {
                ::ReleaseDC(hwnd, hdc);
                hdc = nullptr;
            }

            if (hwnd)
            {
                ::DestroyWindow(hwnd);
                hwnd = nullptr;
            }

            if (appClassAtom)
            {
                ::UnregisterClassA(APP_CLASS_NAME, hInstance);
                appClassAtom = 0;
            }
        };

        // Real window
        ::WNDCLASSEXA wc{};
        wc.cbSize = sizeof(wc);
        wc.style = CS_OWNDC;
        wc.lpfnWndProc = wndProc;
        wc.hInstance = hInstance;
        wc.hCursor = ::LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = APP_CLASS_NAME;
        appClassAtom = ::RegisterClassExA(&wc);
        if (!appClassAtom)
        {
            std::fprintf(
                stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): RegisterClassExA(lumenika_app) failed\n");
            return 1;
        }

        hwnd = ::CreateWindowExA(
            0,
            APP_CLASS_NAME,
            title,
            WS_OVERLAPPEDWINDOW | WS_VISIBLE,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            config.width,
            config.height,
            nullptr,
            nullptr,
            hInstance,
            nullptr);
        if (!hwnd)
        {
            std::fprintf(
                stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): CreateWindowExA(lumenika_app) failed\n");
            cleanupApp();
            return 1;
        }

        hdc = ::GetDC(hwnd);
        if (!hdc)
        {
            std::fprintf(stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): GetDC(lumenika_app) failed\n");
            cleanupApp();
            return 1;
        }

        // clang-format off
        const int pfAttribs[] = {
            WGL_DRAW_TO_WINDOW_ARB, true,
            WGL_SUPPORT_OPENGL_ARB, true,
            WGL_DOUBLE_BUFFER_ARB,  true,
            WGL_ACCELERATION_ARB,   WGL_FULL_ACCELERATION_ARB,
            WGL_PIXEL_TYPE_ARB,     WGL_TYPE_RGBA_ARB,
            WGL_COLOR_BITS_ARB,     32,
            WGL_DEPTH_BITS_ARB,     24,
            WGL_STENCIL_BITS_ARB,   8,
            0
        };
        // clang-format on

        int pixelFormat = 0;
        ::UINT numFormats = 0;
        if (!wglChoosePixelFormatARB(hdc, pfAttribs, nullptr, 1, &pixelFormat, &numFormats) || numFormats == 0)
        {
            std::fprintf(stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): wglChoosePixelFormatARB failed\n");
            cleanupTmp();
            cleanupApp();
            return 1;
        }

        ::PIXELFORMATDESCRIPTOR pfd{};
        if (::DescribePixelFormat(hdc, pixelFormat, sizeof(pfd), &pfd) == 0 ||
            !::SetPixelFormat(hdc, pixelFormat, &pfd))
        {
            std::fprintf(
                stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): SetPixelFormat(lumenika_app) failed\n");
            cleanupTmp();
            cleanupApp();
            return 1;
        }

        // clang-format off
        int ctxAttribs[] = {
            WGL_CONTEXT_MAJOR_VERSION_ARB, config.glMajor,
            WGL_CONTEXT_MINOR_VERSION_ARB, config.glMinor,
            WGL_CONTEXT_PROFILE_MASK_ARB,  WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
            0
        };
        // clang-format on

        hrc = wglCreateContextAttribsARB(hdc, nullptr, ctxAttribs);
        if (!hrc)
        {
            ::MessageBoxA(nullptr, "Failed to create OpenGL core context", "Error", MB_ICONERROR);
            cleanupTmp();
            cleanupApp();
            return 1;
        }

        if (!::wglMakeCurrent(hdc, hrc))
        {
            std::fprintf(stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): wglMakeCurrent failed\n");
            cleanupTmp();
            cleanupApp();
            return 1;
        }

        // The temporary one can be torn down safely.
        cleanupTmp();

        // Enable VSync
        auto wglSwapIntervalEXT_ = loadWglProc<::PFNWGLSWAPINTERVALEXTPROC>("wglSwapIntervalEXT");
        if (wglSwapIntervalEXT_)
        {
            wglSwapIntervalEXT_(1);
        }

        if (!lmnk::gl::Context::initialize())
        {
            std::fprintf(
                stderr,
                "[lumenika::samples] WARNING: lmnk::samples::run(): Failed to initialize Lumenika OpenGL function "
                "table\n");
            cleanupApp();
            return 1;
        }

        const auto& ctxInfo = lmnk::gl::Context::current();

        std::fprintf(stdout, "Lumenika version          : %s\n", lmnk::version());
        std::fprintf(stdout, "OpenGL vendor             : %s\n", ctxInfo.vendor().c_str());
        std::fprintf(stdout, "OpenGL renderer           : %s\n", ctxInfo.renderer().c_str());
        std::fprintf(stdout, "OpenGL version            : %s\n", ctxInfo.versionString().c_str());
        std::fprintf(stdout, "Max texture units         : %d\n", ctxInfo.maxTextureImageUnits());
        std::fprintf(stdout, "Max combined texture units: %d\n", ctxInfo.maxCombinedTextureImageUnits());
        std::fprintf(stdout, "Max vertex attribs        : %d\n", ctxInfo.maxVertexAttribs());
        std::fprintf(stdout, "Max color attachments     : %d\n", ctxInfo.maxColorAttachments());
        std::fprintf(stdout, "Max patch vertices        : %d\n", ctxInfo.maxPatchVertices());
        std::fprintf(stdout, "Max UBO bindings          : %d\n", ctxInfo.maxUniformBufferBindings());
        std::fprintf(stdout, "Max uniform block size    : %d\n", ctxInfo.maxUniformBlockSize());
        std::fprintf(stdout, "Max SSBO bindings         : %d\n", ctxInfo.maxShaderStorageBufferBindings());
        std::fprintf(stdout, "SSBO offset alignment     : %d\n", ctxInfo.shaderStorageBufferOffsetAlignment());

        if (onInit)
        {
            onInit();
        }

        bool quit{ false };
        while (!quit)
        {
            ::MSG msg{};
            while (::PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE))
            {
                if (msg.message == WM_QUIT)
                {
                    quit = true;
                    break;
                }

                ::TranslateMessage(&msg);
                ::DispatchMessageA(&msg);
            }

            if (quit)
            {
                break;
            }

            onRender(s_width, s_height);

            if (!::SwapBuffers(hdc))
            {
                std::fprintf(stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): SwapBuffers failed\n");
                break;
            }
        }

        if (onShutdown)
        {
            onShutdown();
        }

        cleanupApp();

        return 0;
    }
} // namespace lmnk::samples
#endif
