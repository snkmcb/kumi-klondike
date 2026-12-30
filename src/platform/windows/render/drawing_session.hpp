#pragma once
#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include <stdexcept>

namespace app {
struct DrawingSession {
    ULONG_PTR token{};
    DrawingSession() {
        Gdiplus::GdiplusStartupInput options;
        if (Gdiplus::GdiplusStartup(&token, &options, nullptr) != Gdiplus::Ok)
            throw std::runtime_error("GDI+ startup failed");
    }
    ~DrawingSession() { Gdiplus::GdiplusShutdown(token); }
};
}
