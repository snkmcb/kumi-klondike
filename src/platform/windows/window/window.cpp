// Adapted from animu-sphere/kumihimo examples/game-ui/window/main.cpp
// (Apache-2.0). Modified for Klondike input, static sprite atlas, HUD, timing
// and GPU capture.
#include "platform/windows/application.hpp"
#include "platform/windows/verification/screenshots.hpp"
#include "platform/windows/resources/resource.h"
#include <windowsx.h>
#include <cmath>
#include <utility>
using namespace kumihimo;
namespace app {

void App::updateMotion() {
    BOOL enabled = TRUE;
    if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0))
        game.setMotion(enabled ? Motion::full : Motion::reduced);
}
// -----------------------------------------------------------------------------
Point App::point(int x, int y) const { return {(x + .5f) / scale, (y + .5f) / scale}; }
Point App::point(LPARAM at) const { return point(GET_X_LPARAM(at), GET_Y_LPARAM(at)); }
void App::release() {
    if (std::exchange(dragging, false)) ReleaseCapture();
}
RECT App::monitorBounds() const {
    MONITORINFO info{sizeof(MONITORINFO)};
    require(GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &info), "Cannot locate display");
    return info.rcMonitor;
}
// Finish dispatch and release pointer capture before resizing the runtime.
void App::handleWindowRequest() {
    if (game.hud.consumeFullscreenRequest()) toggleFullscreen();
}
void App::toggleFullscreen() {
    if (dragging) {
        game.point(PointerCancel{mouse});
        release();
    }
    // Style and placement changes synchronously send intermediate WM_SIZE messages.
    switching = true;
    constexpr UINT flags = SWP_FRAMECHANGED | SWP_NOACTIVATE | SWP_NOZORDER;
    if (!fullscreen) {
        const auto bounds = monitorBounds();
        require(GetWindowPlacement(window, &placement), "Cannot save window placement");
        windowStyle = GetWindowLongPtrW(window, GWL_STYLE);
        fullscreen = true;
        const auto style = (windowStyle & ~(WS_OVERLAPPEDWINDOW | WS_MAXIMIZE)) | WS_POPUP;
        require(SetWindowLongPtrW(window, GWL_STYLE, style) != 0, "Cannot remove window frame");
        require(SetWindowPos(window, nullptr, bounds.left, bounds.top, bounds.right - bounds.left,
                             bounds.bottom - bounds.top, flags),
                "Cannot enter fullscreen");
    } else {
        fullscreen = false;
        require(SetWindowLongPtrW(window, GWL_STYLE, windowStyle & ~WS_MAXIMIZE) != 0, "Cannot restore window frame");
        require(SetWindowPlacement(window, &placement) &&
                    SetWindowPos(window, nullptr, 0, 0, 0, 0, flags | SWP_NOMOVE | SWP_NOSIZE),
                "Cannot restore window placement");
    }
    switching = false;
    game.hud.setFullscreen(fullscreen);
    if (graphics) graphics->invalidateSurface();
    if (!options.scripted()) (void)turn(elapsed());
}
LRESULT App::message(UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
        case WM_KILLFOCUS:
            controller.reset();
            game.stopAuto();
            if (!options.scripted()) game.hud.closeMenu();
            break;
        case WM_SETTINGCHANGE:
            if (!options.profiling) updateMotion();
            break;
        case WM_MOUSEMOVE:
            if (!tracking_leave) {
                TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, window, 0};
                tracking_leave = TrackMouseEvent(&track) != FALSE;
            }
            game.point(PointerMove{mouse, point(lparam)});
            return 0;
        case WM_RBUTTONDOWN:
            if (!dragging) game.context(point(lparam));
            return 0;
        case WM_LBUTTONDOWN:
            SetCapture(window);
            dragging = true;
            game.point(PointerDown{mouse, point(lparam)});
            return 0;
        case WM_LBUTTONUP:
            if (!dragging) return 0;
            game.point(PointerUp{mouse, point(lparam)});
            release();
            return 0;
        case WM_MOUSELEAVE:
            tracking_leave = false;
            if (!dragging) game.point(PointerCancel{mouse});
            return 0;
        case WM_CAPTURECHANGED:
            if (std::exchange(dragging, false)) game.point(PointerCancel{mouse});
            return 0;
        case WM_KEYDOWN: {
            bool repeat = lparam & (1 << 30);
            if (wparam == VK_F11) {
                if (!repeat) toggleFullscreen();
            } else if (GetKeyState(VK_CONTROL) < 0) {
                if (!repeat && !game.stopped && !game.game.board().won()) {
                    if (wparam == 'Z') game.act(Action::undo);
                    if (wparam == 'N') game.act(Action::deal);
                }
            } else if (wparam == VK_LEFT)
                game.key(Key::left);
            else if (wparam == VK_RIGHT)
                game.key(Key::right);
            else if (wparam == VK_UP)
                game.key(Key::up);
            else if (wparam == VK_DOWN)
                game.key(Key::down);
            else if (!repeat) {
                if (!dragging && (wparam == VK_APPS || (wparam == VK_F10 && GetKeyState(VK_SHIFT) < 0))) game.context();
                if (wparam == VK_ESCAPE) game.key(Key::escape);
                if (wparam == VK_RETURN) game.key(Key::enter);
                if (wparam == VK_SPACE) game.key(Key::space);
                if (!dragging && wparam == 'S') game.act(Action::step);
                if (!dragging && wparam == 'A') game.act(Action::autoplay);
                if (wparam == 'H') game.act(Action::hint);
            }
            return 0;
        }
        case WM_GETMINMAXINFO: {
            if (fullscreen) break;
            RECT smallest{0, 0, static_cast<LONG>(800 * dpiScale), static_cast<LONG>(600 * dpiScale)};
            AdjustWindowRectExForDpi(&smallest, WS_OVERLAPPEDWINDOW, FALSE, 0, GetDpiForWindow(window));
            reinterpret_cast<MINMAXINFO*>(lparam)->ptMinTrackSize = {smallest.right - smallest.left,
                                                                     smallest.bottom - smallest.top};
            return 0;
        }
        case WM_SIZE:
            if (minimized) last_frame_at = Clock::now();
            minimized = wparam == SIZE_MINIMIZED;
            if (graphics) graphics->invalidateSurface();
            if (graphics && !options.scripted() && !switching) (void)turn(elapsed());
            return 0;
        case WM_DPICHANGED: {
            if (options.screenshots) return 0;
            dpiScale = LOWORD(wparam) / 96.f;
            if (graphics) graphics->invalidateSurface();
            if (fullscreen) return 0;
            const auto* place = reinterpret_cast<const RECT*>(lparam);
            SetWindowPos(window, nullptr, place->left, place->top, place->right - place->left,
                         place->bottom - place->top, SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        case WM_PAINT:
            ValidateRect(window, nullptr);
            if (graphics) graphics->invalidateFrame();
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_CLOSE:
            quit = true;
            return 0;
    }
    return DefWindowProcW(window, msg, wparam, lparam);
}
LRESULT CALLBACK App::procedure(HWND window, UINT msg, WPARAM wparam, LPARAM lparam) {
    if (msg == WM_NCCREATE) {
        auto* app = static_cast<App*>(reinterpret_cast<CREATESTRUCTW*>(lparam)->lpCreateParams);
        app->window = window;
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
    }
    auto* app = reinterpret_cast<App*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (!app || !app->window) return DefWindowProcW(window, msg, wparam, lparam);
    // Scripted runs inject their own input directly into message().
    const bool input = (msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST) || (msg >= WM_KEYFIRST && msg <= WM_KEYLAST);
    if (app->options.scripted() && (input || msg == WM_MOUSELEAVE || msg == WM_CAPTURECHANGED)) return 0;
    try {
        return app->message(msg, wparam, lparam);
    } catch (const std::exception& error) {
        app->fail(error.what()); // Never unwind through Win32.
        return 0;
    }
}
void App::resize(Size size) {
    const auto dpi = GetDpiForWindow(window);
    RECT area{0, 0, std::lround(size.width * scale), std::lround(size.height * scale)};
    AdjustWindowRectExForDpi(&area, WS_OVERLAPPEDWINDOW, FALSE, 0, dpi);
    SetWindowPos(window, nullptr, 0, 0, area.right - area.left, area.bottom - area.top,
                 SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER);
}
void App::open_window() {
    updateMotion();
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSEXW type{sizeof(type)};
    type.lpfnWndProc = procedure;
    type.hInstance = GetModuleHandleW(nullptr);
    type.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    const auto icon = [&](int width, int height) {
        auto handle = LoadImageW(type.hInstance, MAKEINTRESOURCEW(IDI_KLONDIKE), IMAGE_ICON, GetSystemMetrics(width),
                                 GetSystemMetrics(height), LR_SHARED);
        require(handle != nullptr, "Cannot load the application icon");
        return static_cast<HICON>(handle);
    };
    type.hIcon = icon(SM_CXICON, SM_CYICON);
    type.hIconSm = icon(SM_CXSMICON, SM_CYSMICON);
    type.lpszClassName = L"KumiKlondike";
    if (!RegisterClassExW(&type)) throw std::runtime_error("Cannot register the window class");
    if (!CreateWindowExW(0, type.lpszClassName, L"Kumi Klondike", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                         CW_USEDEFAULT, CW_USEDEFAULT, nullptr, nullptr, type.hInstance, this))
        throw std::runtime_error("Cannot create the window");
    scale = dpiScale = options.scripted() ? 1.f : GetDpiForWindow(window) / 96.f;
    resize(options.screenshots ? screenshotSize : options.scripted() ? options.replaySize : Size{1180, 800});
    graphics = std::make_unique<WindowsRenderer>(window, options);
    ShowWindow(window, options.scripted() ? SW_SHOWNOACTIVATE : SW_SHOWNORMAL);
}

}
