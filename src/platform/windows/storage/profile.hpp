#pragma once
#include "presentation/table.hpp"
#include <filesystem>

namespace app {
struct Profile {
    Appearance appearance;
    int wins = 0, bestSeconds = 0;
    bool operator==(const Profile&) const = default;

    static Profile from(const Table& table);
    void restore(Table& table) const;
};

std::filesystem::path profilePath();
Profile loadProfile(const std::filesystem::path& path);
bool saveProfile(const std::filesystem::path& path, Profile profile);
}
