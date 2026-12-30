// Adapted from animu-sphere/kumihimo examples/game-ui/window/main.cpp
// (Apache-2.0). Modified for Klondike input, static sprite atlas, HUD, timing
// and GPU capture.
#include "application.hpp"
#include <utility>
namespace app {
App::~App() {
    graphics.reset();
    if (window) DestroyWindow(std::exchange(window, nullptr));
}
bool App::render() { return !minimized && graphics->render(game, dpiScale, fullscreen, scale); }
void App::fail(std::string message) {
    if (failure.empty()) failure = std::move(message);
    quit = true;
}
bool App::turn(double seconds) {
    game.advance(seconds);
    return render();
}
double App::elapsed() {
    const auto now = Clock::now();
    return std::chrono::duration<double>(now - std::exchange(last_frame_at, now)).count();
}
void App::run() {
    open_window();
    if (options.scripted() && !options.screenshots) benchmark::prepare(game);

    last_frame_at = Clock::now();
    while (!quit) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (quit) break;
        if (options.profiling) {
            require(render(), "Benchmark frame was not presented");
            if (graphics->benchmarkFinished()) break;
            continue;
        }
        if (options.smoke) {
            if (!turn(0)) throw std::runtime_error("Scripted frame was not presented");
            script();
            continue;
        }
        if (minimized) {
            // The game waits as well.
            WaitMessage();
            last_frame_at = Clock::now();
            continue;
        }
        controller.poll(game, window);
        handleWindowRequest();
        // Without a new frame, which waits for the display, look again after
        // about a frame.
        if (!turn(elapsed())) MsgWaitForMultipleObjectsEx(0, nullptr, 8, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    }
    if (options.profiling) require(graphics->benchmarkFinished(), "Benchmark interrupted");
}

}
