#pragma once

#include <functional>

namespace lmnk::samples
{
    struct AppConfig
    {
        const char* title = "Lumenika";
        int width = 800;
        int height = 600;
        int glMajor = 4;
        int glMinor = 5;
    };

    int run(
        const AppConfig& config,
        std::function<void()> onInit,
        std::function<void(int width, int height)> onRender,
        std::function<void()> onShutdown = {},
        std::function<void(int x, int y)> onMouseMove = {},
        std::function<void(int button, bool pressed)> onMouseButton = {},
        std::function<void(float delta)> onScroll = {});
} // namespace lmnk::samples
