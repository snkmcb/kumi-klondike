#include "profile.hpp"
#include <windows.h>
#include <fstream>
#include <sstream>

namespace app {
namespace fs = std::filesystem;

Profile Profile::from(const Table& table) { return {table.hud.appearance(), table.wins, table.bestSeconds}; }

void Profile::restore(Table& table) const {
    table.hud.restoreAppearance(appearance);
    table.wins = wins;
    table.bestSeconds = bestSeconds;
    table.hud.records(wins, bestSeconds);
}

fs::path profilePath() {
    wchar_t root[32768];
    const auto length = GetEnvironmentVariableW(L"LOCALAPPDATA", root, 32768);
    if (!length || length >= 32768 || !fs::path(root).is_absolute()) return {};
    return fs::path(root) / "Kumi Klondike" / "profile.txt";
}

Profile loadProfile(const fs::path& path) {
    if (path.empty()) return {};
    std::ifstream file(path, std::ios::binary);
    char bytes[128];
    file.read(bytes, sizeof bytes);
    if (!file.eof() || file.bad()) return {};
    std::istringstream input(std::string(bytes, file.gcount()));
    Profile p;
    auto& a = p.appearance;
    std::string version, end;
    if (!(input >> version >> a.blue >> a.night >> a.large >> p.wins >> p.bestSeconds >> end) ||
        version != "klondike-v1" || end != "end" || p.wins < 0 || p.bestSeconds < 0 || (!p.wins && p.bestSeconds))
        return {};
    input >> std::ws;
    return input.eof() ? p : Profile{};
}

bool saveProfile(const fs::path& path, Profile p) {
    if (path.empty()) return false;
    std::error_code error;
    fs::create_directories(path.parent_path(), error);
    if (error) return false;
    auto temp = path;
    temp += L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    std::ofstream file(temp, std::ios::binary);
    if (!file) return false;
    const auto& a = p.appearance;
    file << "klondike-v1 " << a.blue << ' ' << a.night << ' ' << a.large << ' ' << p.wins << ' ' << p.bestSeconds
         << " end\n";
    file.close();
    if (file && MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
    fs::remove(temp, error);
    return false;
}
}
