// Adapted from animu-sphere/kumihimo examples/game-ui/window/main.cpp
// (Apache-2.0). Modified for Klondike input, static sprite atlas, HUD, timing
// and GPU capture.
#include "platform/windows/application.hpp"
#include "screenshots.hpp"
#include "ui/diagnostics.hpp"
#include <windowsx.h>
#include <cmath>
#include <utility>
using namespace kumihimo;
namespace app {
void App::simulateDpi(UINT dpi, LONG width, LONG height) {
    // Windows still draws the non-client area at the real monitor DPI.
    RECT area{0, 0, width, height}, current{};
    require(AdjustWindowRectExForDpi(&area, WS_OVERLAPPEDWINDOW, FALSE, 0, GetDpiForWindow(window)) &&
                GetWindowRect(window, &current),
            "Cannot prepare simulated DPI change");
    OffsetRect(&area, current.left - area.left, current.top - area.top);
    SendMessageW(window, WM_DPICHANGED, MAKEWPARAM(dpi, dpi), reinterpret_cast<LPARAM>(&area));
}
LPARAM App::hudPixel(std::string_view id, float expectedScale) {
    for (const auto& node : game.hud.runtime.inspection().elements) {
        if (node.id != id || !node.geometry) continue;
        const auto [origin, size] = node.geometry->border_box;
        return MAKELPARAM(int((origin.x + 2) * expectedScale), int((origin.y + size.height / 2) * expectedScale));
    }
    throw std::runtime_error("Missing HUD control: " + std::string(id));
}
void App::clickHud(std::string_view id, float expectedScale) {
    const auto pos = point(hudPixel(id, expectedScale));
    game.point(PointerDown{mouse, pos});
    game.point(PointerUp{mouse, pos});
}
void App::checkFullscreen() {
    const auto toggle = [&] {
        message(WM_KEYDOWN, VK_F11, 0);
        message(WM_KEYDOWN, VK_F11, 1 << 30);
        require(turn(0), "Missing frame after F11");
    };
    const auto board = game.game.board();
    const auto bounds = monitorBounds();
    RECT original{}, actual{};
    require(GetWindowRect(window, &original), "Missing window bounds");
    game.act(Action::hint);
    toggle();
    const auto extent = graphics->pixelSize();
    require(GetWindowRect(window, &actual) && EqualRect(&actual, &bounds) && extent.cx == bounds.right - bounds.left &&
                extent.cy == bounds.bottom - bounds.top,
            "Fullscreen does not cover monitor");
    require(game.hint && game.game.board() == board, "Lost hint or deal on F11");
    // Force a logical desktop smaller than the minimum even on a large display.
    const auto fit = std::min(extent.cx / 800.f, extent.cy / 600.f);
    const auto dpi = unsigned(fit * 96) + 48;
    message(WM_DPICHANGED, MAKEWPARAM(dpi, dpi), reinterpret_cast<LPARAM>(&bounds));
    require(turn(0) && scale == fit && game.size.width >= 799.99f && game.size.height >= 599.99f,
            "Fullscreen layout below minimum");
    clickHud("pause", fit);
    require(game.stopped, "Fullscreen Pause missed");
    message(WM_DPICHANGED, MAKEWPARAM(96, 96), reinterpret_cast<LPARAM>(&bounds));
    require(turn(0), "Missing restored fullscreen frame");
    const auto resume = hudPixel("resume", scale);
    message(WM_LBUTTONDOWN, 0, resume);
    toggle();
    message(WM_LBUTTONUP, 0, resume);
    require(GetWindowRect(window, &actual) && EqualRect(&actual, &original), "Window placement changed");
    require(!dragging && game.stopped && game.hud.runtime.focused() == "resume", "Lost pause on F11");
    require(take(game.hud.runtime.semantic("fullscreen")).name == "Enter fullscreen", "Stale F11 label");
    for (bool entering : {true, false}) {
        const auto button = hudPixel("fullscreen", scale);
        message(WM_LBUTTONDOWN, 0, button);
        message(WM_LBUTTONUP, 0, button);
        handleWindowRequest();
        require(turn(0) && fullscreen == entering && game.stopped, "Pause fullscreen toggle failed");
        const auto control = take(game.hud.runtime.semantic("fullscreen"));
        require(control.focused && control.name == (entering ? "Exit fullscreen" : "Enter fullscreen"),
                "Lost fullscreen button focus or label");
    }
    clickHud("resume", 1.f);
    require(!game.stopped, "Restored Resume missed");

    ShowWindow(window, SW_MAXIMIZE);
    require(turn(0) && IsZoomed(window), "Cannot maximize window");
    const auto center = [&](int pile) {
        const auto [origin, size] = game.area(pile);
        return MAKELPARAM(int((origin.x + size.width / 2) * scale), int((origin.y + size.height / 2) * scale));
    };
    message(WM_LBUTTONDOWN, 0, center(klondike::tableau));
    message(WM_MOUSEMOVE, MK_LBUTTON, center(klondike::tableau + 1));
    require(game.dragging, "Card drag missed");
    toggle();
    message(WM_LBUTTONUP, 0, center(klondike::tableau + 1));
    require(!dragging && GetCapture() != window && !game.boardPress && !game.dragging && game.game.board() == board,
            "Card drag survived F11");
    ShowWindow(window, SW_MINIMIZE);
    require(minimized && !turn(0), "Presented while minimized");
    ShowWindow(window, SW_RESTORE);
    require(turn(0) && GetWindowRect(window, &actual) && EqualRect(&actual, &bounds), "Fullscreen restore failed");
    const auto draw = center(klondike::stock);
    message(WM_LBUTTONDOWN, 0, draw);
    message(WM_LBUTTONUP, 0, draw);
    require(game.game.board() != board, "Fullscreen draw missed");
    toggle();
    require(IsZoomed(window), "Lost maximized placement");
    game.act(Action::undo);
    require(game.game.board() == board, "Lost undo history on F11");
    ShowWindow(window, SW_RESTORE);
    require(GetWindowRect(window, &actual) && EqualRect(&actual, &original), "Lost normal placement");
}
void App::script() {
    if (options.screenshots) {
        if (step == 0) prepareScreenshot(game);
        if (step == 1) preparePauseScreenshot(game);
        if (step == 2) {
            require(graphics->captureCount() == 2 && game.stopped, "Missing pause screenshot");
            game.key(Key::enter);
            game.act(Action::undo);
        }
        if (step == 3) {
            require(graphics->captureCount() == 3 && take(game.hud.runtime.semantic("feedback")).name == "Move undone",
                    "Missing Undo screenshot");
            game.key(Key::down);
            game.context();
        }
        if (step == 4) {
            require(graphics->captureCount() == 4 && game.hud.menuOpen(), "Missing card menu screenshot");
            quit = true;
            return;
        }
        game.advance(0.5);
        graphics->captureNext();
        ++step;
        return;
    }
    if (step == 0) {
        game.key(Key::down);
        graphics->captureNext();
    }
    if (step == 2) resize({1100, 760});
    if (step == 3) game.key(Key::escape);
    if (step == 4) graphics->captureNext();
    if (step == 5) {
        require(graphics->captureCount() == 2 && game.stopped, "Missing paused capture");
        game.key(Key::enter);
        game.act(Action::hint);
        simulateDpi(120, 1100, 760);
    }
    if (step == 6) {
        require(game.size == Size{880, 608}, "Unexpected 125% layout");
        require(game.hint && game.hint->to >= 0, "Lost hint on scale change");
        require(!game.stopped && game.focus.pile == klondike::tableau, "Lost keyboard focus on resize");
        clickHud("pause", 1.25f);
        require(game.stopped && game.hud.runtime.focused() == "resume", "Pause failed at 125%");
        simulateDpi(96, 960, 640);
    }
    if (step == 7) {
        require(game.size == Size{960, 640}, "Unexpected restored layout");
        require(game.stopped && game.hud.runtime.focused() == "resume", "Lost modal focus on DPI change");
        clickHud("resume", 1.f);
        require(!game.stopped, "Resume failed at 100%");
    }
    if (step++ == 8) {
        checkFullscreen();
        quit = true;
    }
}

}
