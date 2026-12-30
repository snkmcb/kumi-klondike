#pragma once
#include "presentation/table.hpp"
#include <array>
#include <cstdint>
#include <span>

namespace app {
inline constexpr kumihimo::Size screenshotSize{1200, 800};
void prepareScreenshot(Table& table);
void preparePauseScreenshot(Table& table);
void writeScreenshot(unsigned index, unsigned width, unsigned height,
                     std::span<const std::array<std::uint8_t, 3>> pixels);
}
