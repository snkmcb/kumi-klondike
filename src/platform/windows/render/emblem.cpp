#include "emblem.hpp"
#include "drawing_session.hpp"
#include "platform/windows/resources/resource.h"
#include "ui/hud.hpp"
#include <shlwapi.h>
#include <wrl/client.h>

namespace app {
std::vector<unsigned> loadEmblem() {
    // The ICO generator stores each size as a PNG. Decode the same small artwork
    // Windows uses, keeping straight alpha for the Vulkan image sampler.
    constexpr int size = Hud::emblemSize;
    auto module = GetModuleHandleW(nullptr);
    auto group = FindResource(module, MAKEINTRESOURCE(IDI_KLONDIKE), RT_GROUP_ICON);
    if (!group) throw std::runtime_error("Missing application icon");
    auto directory = static_cast<BYTE*>(LockResource(LoadResource(module, group)));
    if (!directory) throw std::runtime_error("Missing icon directory");
    int id = LookupIconIdFromDirectoryEx(directory, TRUE, size, size, LR_DEFAULTCOLOR);
    auto resource = FindResource(module, MAKEINTRESOURCE(id), RT_ICON);
    if (!resource) throw std::runtime_error("Missing icon size");
    auto png = static_cast<const BYTE*>(LockResource(LoadResource(module, resource)));
    if (!png) throw std::runtime_error("Missing HUD icon");
    DrawingSession session;
    Microsoft::WRL::ComPtr<IStream> stream;
    stream.Attach(SHCreateMemStream(png, SizeofResource(module, resource)));
    if (!stream) throw std::runtime_error("Cannot open HUD icon");
    Gdiplus::Bitmap source(stream.Get());
    std::vector<unsigned> pixels(size * size);
    Gdiplus::Bitmap target(size, size, size * 4, PixelFormat32bppARGB, reinterpret_cast<BYTE*>(pixels.data()));
    Gdiplus::Graphics graphics(&target);
    if (graphics.DrawImage(&source, 0, 0, size, size) != Gdiplus::Ok)
        throw std::runtime_error("Cannot decode HUD icon");
    return pixels;
}
}
