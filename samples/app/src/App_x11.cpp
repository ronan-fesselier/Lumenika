#if defined(__linux__)
    #include "../App.h"

    #include <lumenika/gl/core/Context.h>
    #include <Version.h>

    #include <X11/Xlib.h>
    #include <X11/keysym.h>
    #include <GL/glx.h>
    #include <GL/glxext.h>
    #include <cstdio>

namespace lmnk::samples
{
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

        const char* title = config.title ? config.title : "Lumenika";

        ::Display* display = ::XOpenDisplay(nullptr);
        if (!display)
        {
            std::fprintf(stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): Cannot open X display\n");
            return 1;
        }

        ::GLXContext ctx = nullptr;
        ::Colormap colormap = 0;
        ::Window win = 0;

        auto cleanup = [&] {
            if (ctx)
            {
                ::glXMakeCurrent(display, None, nullptr);
                ::glXDestroyContext(display, ctx);
                ctx = nullptr;
            }

            if (win)
            {
                ::XDestroyWindow(display, win);
                win = 0;
            }

            if (colormap)
            {
                ::XFreeColormap(display, colormap);
                colormap = 0;
            }

            ::XCloseDisplay(display);
        };

        int screen = DefaultScreen(display);

        // clang-format off
        const int fbAttribs[] = {
            GLX_X_RENDERABLE,  true,
            GLX_DRAWABLE_TYPE, GLX_WINDOW_BIT,
            GLX_RENDER_TYPE,   GLX_RGBA_BIT,
            GLX_X_VISUAL_TYPE, GLX_TRUE_COLOR,
            GLX_RED_SIZE,      8,
            GLX_GREEN_SIZE,    8,
            GLX_BLUE_SIZE,     8,
            GLX_ALPHA_SIZE,    8,
            GLX_DEPTH_SIZE,    24,
            GLX_STENCIL_SIZE,  8,
            GLX_DOUBLEBUFFER,  true,
            None
        };
        // clang-format on

        int fbCount = 0;
        ::GLXFBConfig* fbc = ::glXChooseFBConfig(display, screen, fbAttribs, &fbCount);
        if (!fbc || fbCount == 0)
        {
            std::fprintf(
                stderr,
                "[lumenika::samples] WARNING: lmnk::samples::run(): No matching GLX framebuffer config found\n");
            if (fbc)
            {
                ::XFree(fbc);
            }
            cleanup();
            return 1;
        }
        ::GLXFBConfig bestFbc = fbc[0];
        ::XFree(fbc);

        ::XVisualInfo* vi = ::glXGetVisualFromFBConfig(display, bestFbc);
        if (!vi)
        {
            std::fprintf(
                stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): glXGetVisualFromFBConfig failed\n");
            cleanup();
            return 1;
        }

        ::Window root = DefaultRootWindow(display);
        ::XSetWindowAttributes swa{};
        colormap = ::XCreateColormap(display, root, vi->visual, AllocNone);
        if (!colormap)
        {
            std::fprintf(stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): XCreateColormap failed\n");
            ::XFree(vi);
            cleanup();
            return 1;
        }

        swa.colormap = colormap;
        swa.event_mask =
            ExposureMask | KeyPressMask | StructureNotifyMask | PointerMotionMask | ButtonPressMask | ButtonReleaseMask;

        win = ::XCreateWindow(
            display,
            root,
            0,
            0,
            static_cast<unsigned>(config.width),
            static_cast<unsigned>(config.height),
            0,
            vi->depth,
            InputOutput,
            vi->visual,
            CWColormap | CWEventMask,
            &swa);
        ::XFree(vi);

        if (!win)
        {
            std::fprintf(stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): XCreateWindow failed\n");
            cleanup();
            return 1;
        }

        ::XStoreName(display, win, title);
        ::XMapWindow(display, win);

        ::Atom wmDelete = ::XInternAtom(display, "WM_DELETE_WINDOW", False);
        if (wmDelete == None)
        {
            std::fprintf(
                stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): XInternAtom(WM_DELETE_WINDOW) failed\n");
            cleanup();
            return 1;
        }

        if (!::XSetWMProtocols(display, win, &wmDelete, 1))
        {
            std::fprintf(stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): XSetWMProtocols failed\n");
            cleanup();
            return 1;
        }

        auto glXCreateContextAttribsARB = reinterpret_cast<::PFNGLXCREATECONTEXTATTRIBSARBPROC>(
            ::glXGetProcAddressARB(reinterpret_cast<const GLubyte*>("glXCreateContextAttribsARB")));

        if (!glXCreateContextAttribsARB)
        {
            std::fprintf(
                stderr,
                "[lumenika::samples] WARNING: lmnk::samples::run(): glXCreateContextAttribsARB not available\n");
            cleanup();
            return 1;
        }

        // clang-format off
        int ctxAttribs[] = {
            GLX_CONTEXT_MAJOR_VERSION_ARB, config.glMajor,
            GLX_CONTEXT_MINOR_VERSION_ARB, config.glMinor,
            GLX_CONTEXT_PROFILE_MASK_ARB,  GLX_CONTEXT_CORE_PROFILE_BIT_ARB,
            None
        };
        // clang-format on

        ctx = glXCreateContextAttribsARB(display, bestFbc, nullptr, True, ctxAttribs);
        if (!ctx)
        {
            std::fprintf(
                stderr,
                "[lumenika::samples] WARNING: lmnk::samples::run(): Failed to create OpenGL %d.%d core context\n",
                config.glMajor,
                config.glMinor);
            cleanup();
            return 1;
        }

        if (!::glXMakeCurrent(display, win, ctx))
        {
            std::fprintf(stderr, "[lumenika::samples] WARNING: lmnk::samples::run(): glXMakeCurrent failed\n");
            cleanup();
            return 1;
        }

        // Enable VSync
        auto glXSwapIntervalEXT_ = reinterpret_cast<void (*)(::Display*, ::GLXDrawable, int)>(
            ::glXGetProcAddressARB(reinterpret_cast<const GLubyte*>("glXSwapIntervalEXT")));
        if (glXSwapIntervalEXT_)
        {
            glXSwapIntervalEXT_(display, win, 1);
        }

        if (!lmnk::gl::Context::initialize())
        {
            std::fprintf(
                stderr,
                "[lumenika::samples] WARNING: lmnk::samples::run(): Failed to initialize Lumenika OpenGL function "
                "table\n");
            cleanup();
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

        int winWidth = config.width, winHeight = config.height;
        bool running = true;
        while (running)
        {
            while (::XPending(display))
            {
                ::XEvent ev;
                ::XNextEvent(display, &ev);

                if (ev.type == ClientMessage && static_cast<Atom>(ev.xclient.data.l[0]) == wmDelete)
                {
                    running = false;
                }
                if (ev.type == KeyPress)
                {
                    ::KeySym key = ::XLookupKeysym(&ev.xkey, 0);
                    if (key == XK_Escape)
                    {
                        running = false;
                    }
                }
                if (ev.type == ConfigureNotify)
                {
                    winWidth = ev.xconfigure.width;
                    winHeight = ev.xconfigure.height;
                }
                if (ev.type == MotionNotify && onMouseMove)
                {
                    onMouseMove(ev.xmotion.x, ev.xmotion.y);
                }
                const bool isScrollButton = (ev.type == ButtonPress || ev.type == ButtonRelease) &&
                                            (ev.xbutton.button == 4 || ev.xbutton.button == 5);

                if (isScrollButton)
                {
                    if (ev.type == ButtonPress && onScroll)
                    {
                        onScroll(ev.xbutton.button == 4 ? 1.f : -1.f);
                    }
                }
                else if ((ev.type == ButtonPress || ev.type == ButtonRelease) && onMouseButton)
                {
                    onMouseButton(static_cast<int>(ev.xbutton.button), ev.type == ButtonPress);
                }
            }

            onRender(winWidth, winHeight);

            ::glXSwapBuffers(display, win);
        }

        if (onShutdown)
        {
            onShutdown();
        }

        cleanup();

        return 0;
    }
} // namespace lmnk::samples
#endif
