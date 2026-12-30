// Adapted from animu-sphere/kumihimo examples/game-ui/window/main.cpp
// (Apache-2.0). Modified for Klondike input, static sprite atlas, HUD, timing
// and GPU capture.
#pragma once
#include "platform/windows/options.hpp"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <memory>
namespace app {
class WindowsRenderer {
public:
    WindowsRenderer(HWND window, const Options& options);
    ~WindowsRenderer();
    bool render(Table& game, float dpiScale, bool fullscreen, float& scale);
    void invalidateSurface();
    void invalidateFrame();
    void captureNext();
    unsigned captureCount() const;
    SIZE pixelSize() const;
    bool benchmarkFinished() const;
    static bool validationFailed();

private:
    struct State;
    std::unique_ptr<State> state;
};
}
