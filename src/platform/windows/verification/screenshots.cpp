#include "screenshots.hpp"
#include "platform/windows/render/drawing_session.hpp"
#include <algorithm>
#include <utility>

namespace app {
void prepareScreenshot(Table& table) {
    using namespace klondike;
    // Reserve the visible cards explicitly so the scenario survives changes to std::shuffle.
    constexpr int faces[] = {12, 20, 34, 43, 23, 5, 25};
    struct Draw {
        int card, destination;
    };
    constexpr Draw sequence[] = {
        {0, 2},  {1, 2},  {13, 3}, {14, 3}, {15, 3}, {26, 4}, {39, 5},  {40, 5},  {50, 6}, {36, 6},
        {48, 6}, {32, 7}, {44, 7}, {46, 8}, {3, 9},  {9, 10}, {21, 10}, {11, 12}, {17, -1} // Leave the five of hearts selected on the waste.
    };
    Board b;
    std::array<bool, 52> used{};
    auto reserve = [&](int id) {
        if (std::exchange(used.at(id), true)) throw std::runtime_error("Duplicate screenshot card");
        return Card{id};
    };
    for (int i = 0; i < 7; ++i) {
        b.hidden[tableau + i] = i;
        b.piles[tableau + i].push_back(reserve(faces[i]));
    }
    auto& deck = b.piles[stock];
    for (auto draw : sequence) deck.push_back(reserve(draw.card));
    for (int id = 0; id < 52; ++id)
        if (!used[id]) deck.push_back({id});
    for (int p = tableau; p < end; ++p) {
        for (int i = 0; i < b.hidden[p]; ++i) {
            b.piles[p].insert(b.piles[p].begin(), deck.back());
            deck.pop_back();
        }
    }
    std::reverse(deck.begin(), deck.end());
    table.game = Game(std::move(b));
    table.sync();
    auto click = [&](int p) {
        auto [origin, size] = table.area(p, std::max(0, table.game.board().count(p) - 1));
        kumihimo::Point pos{origin.x + size.width / 2, origin.y + size.height / 2};
        table.point(kumihimo::PointerDown{{1}, pos});
        table.point(kumihimo::PointerUp{{1}, pos});
    };
    for (auto [card, destination] : sequence) {
        click(stock);
        click(waste);
        if (destination >= 0) click(destination);
        const auto& pile = table.game.board().piles[destination >= 0 ? destination : waste];
        if (pile.empty() || pile.back().id != card) throw std::runtime_error("Screenshot move failed");
        table.advance(4);
    }
    if (table.selected.pile != waste || !table.game.board().legal(table.selected, 11))
        throw std::runtime_error("Missing screenshot selection");
}

void preparePauseScreenshot(Table& table) {
    using kumihimo::Key;
    table.key(Key::escape);
    table.key(Key::down);
    for (auto id : {"theme", "scale"}) {
        table.key(Key::down);
        if (table.hud.runtime.focused() != id) throw std::runtime_error("Missing appearance switch");
        table.key(Key::enter);
    }
    for (int i = 0; i < 3; ++i) table.key(Key::up);
    if (table.hud.runtime.focused() != "resume") throw std::runtime_error("Missing Resume focus");
}

void writeScreenshot(unsigned index, unsigned width, unsigned height,
                     std::span<const std::array<std::uint8_t, 3>> pixels) {
    if (width != screenshotSize.width || height != screenshotSize.height || pixels.size() != width * height)
        throw std::runtime_error("Unexpected screenshot size");
    DrawingSession session;
    std::vector<Gdiplus::ARGB> bgra;
    bgra.reserve(pixels.size());
    for (auto [r, g, b] : pixels) bgra.push_back(Gdiplus::Color::MakeARGB(255, r, g, b));
    Gdiplus::Bitmap bitmap(width, height, width * 4, PixelFormat32bppRGB, reinterpret_cast<BYTE*>(bgra.data()));
    // Windows GDI+ PNG encoder.
    constexpr CLSID png{0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
    constexpr std::array names{L"gameplay.png", L"paused.png", L"undo.png", L"card-menu.png"};
    if (bitmap.Save(names.at(index), &png, nullptr) != Gdiplus::Ok)
        throw std::runtime_error("Cannot write screenshot PNG");
}
}
