#include "platform/assets.hpp"
#include <windows.h>
#include <stdexcept>
#include <string>

namespace app {
std::filesystem::path executableDirectory() {
    std::wstring path(32768, L'\0');
    const auto length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (!length || length == path.size()) throw std::runtime_error("Cannot locate executable");
    path.resize(length);
    return std::filesystem::path(path).parent_path();
}
}
