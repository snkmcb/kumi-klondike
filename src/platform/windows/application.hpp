// Adapted from animu-sphere/kumihimo examples/game-ui/window/main.cpp
// (Apache-2.0). Modified for Klondike input, static sprite atlas, HUD, timing
// and GPU capture.
#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#include "render/vulkan_renderer.hpp"
#include "window/gamepad.hpp"
#include <chrono>
namespace app {
class App {
public:
    explicit App(const Options& options) : options(options) {}
    ~App();
    Table game;
    std::string failure;
    void run();

private:
    static constexpr kumihimo::PointerId mouse{1};
    using Clock = std::chrono::steady_clock;
    const Options options;
    Gamepad controller;
    std::unique_ptr<WindowsRenderer> graphics;
    HWND window = nullptr;
    WINDOWPLACEMENT placement{sizeof(WINDOWPLACEMENT)};
    LONG_PTR windowStyle = 0;
    bool fullscreen = false, switching = false;
    float dpiScale = 1;
    float scale = 1;
    bool quit = false, minimized = false;
    Clock::time_point last_frame_at = Clock::now();
    bool dragging = false, tracking_leave = false;
    unsigned step = 0;
    bool render();
    void simulateDpi(UINT dpi, LONG width, LONG height);
    LPARAM hudPixel(std::string_view id, float expectedScale);
    void clickHud(std::string_view id, float expectedScale);
    void checkFullscreen();
    void script();
    void updateMotion();
    kumihimo::Point point(int x, int y) const;
    kumihimo::Point point(LPARAM at) const;
    void release();
    RECT monitorBounds() const;
    void handleWindowRequest();
    void toggleFullscreen();
    LRESULT message(UINT msg, WPARAM wparam, LPARAM lparam);
    static LRESULT CALLBACK procedure(HWND window, UINT msg, WPARAM wparam, LPARAM lparam);
    void resize(kumihimo::Size size);
    void open_window();
    void fail(std::string message);
    bool turn(double seconds);
    double elapsed();
};
}
