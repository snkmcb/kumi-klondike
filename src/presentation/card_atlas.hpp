#pragma once
#include <kumihimo/style/image_handle.hpp>
#include <vector>

namespace app {
inline constexpr unsigned atlas_size = 2048;
inline constexpr kumihimo::ImageHandle deck_image{64};
inline constexpr int back = 52, recycle = 53, ace = 54;
std::vector<unsigned> make_cards();
}
