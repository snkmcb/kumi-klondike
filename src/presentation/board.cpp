#include "presentation/table.hpp"
#include "presentation/card_atlas.hpp"

namespace app {
using namespace kumihimo;
float Table::width() const {
    // Preserve a readable corner on every exposed card, even in a full K-A run.
    float rows = 4.65f;
    const auto& b = game.board();
    for (int p = klondike::tableau; p < klondike::end; ++p) {
        rows = std::max(rows, 3.03f + .145f * b.hidden[p] + .265f * (b.count(p) - b.hidden[p] - 1));
    }
    return std::min((size.width - 60) / 8.f, (size.height - 172) / rows);
}
Rect Table::area(int p, int index) const {
    using namespace klondike;
    float w = width(), h = w * 1.4f, dx = w * 1.16f;
    int col = p < tableau ? p + (p >= foundation) : p - tableau;
    float x = (size.width - w) * .5f + (col - 3) * dx, y = 88;
    if (p >= tableau) {
        y += h + w * .23f;
        auto& b = game.board();
        int hidden = b.hidden[p];
        float down = w * .145f;
        float up =
            std::min(.33f * w, (size.height - 83 - y - h - hidden * down) / std::max(1, b.count(p) - hidden - 1));
        y += std::min(index, hidden) * down + std::max(0, index - hidden) * up;
    }
    return {{x, y}, {w, h}};
}
Table::Pick Table::hit(Point at) const {
    using namespace klondike;
    for (int p = 0; p < end; ++p) {
        for (int i = std::max(0, game.board().count(p) - 1); i >= 0; --i) {
            auto [o, s] = area(p, i);
            if (at.x >= o.x && at.x < o.x + s.width && at.y >= o.y && at.y < o.y + s.height) return {p, i};
            if (p < tableau) break;
        }
    }
    return {};
}
UiDrawList Table::frame() const {
    using namespace klondike;
    UiDrawList list;
    auto& out = list.commands;
    out.emplace_back(DrawRect{{{}, size}, {.055f, .305f, .278f, 1}});
    auto sprite = [&](Rect r, int n) {
        out.emplace_back(DrawImage{r,
                                   deck_image,
                                   {{(n % 10 * 200 + .5f) / atlas_size, (n / 10 * 280 + .5f) / atlas_size},
                                    {199.f / atlas_size, 279.f / atlas_size}}});
    };
    auto border = [&](Rect r, float t, Color c) {
        out.emplace_back(DrawBorder{r, {t, t, t, t}, c, width() * .075f, true});
    };
    auto& b = game.board();
    Pick active = dragging ? held : selected;
    auto card = [&](int p, int i, bool floating) {
        Rect r = area(p, i);
        if (floating) {
            r.origin.x += cursor.x - press.x;
            r.origin.y += cursor.y - press.y;
        }
        Rect shadow = r;
        shadow.origin.y += 3;
        out.emplace_back(DrawRect{shadow, {0, .05f, .07f, .29f}, width() * .075f});
        sprite(r, p == stock || i < b.hidden[p] ? back : b.piles[p][i].id);
        if (active.pile == p && i >= active.index) border(r, 3, {1, .72f, .21f, 1});
    };
    for (int p = 0; p < end; ++p) {
        auto r = area(p);
        out.emplace_back(DrawRect{r, {0, .15f, .15f, .27f}, width() * .075f});
        border(r, 1, {.73f, .9f, .78f, .29f});
        if (p == stock || (p >= foundation && p < tableau)) sprite(r, p == stock ? recycle : ace);
        int n = dragging && held.pile == p ? held.index : b.count(p);
        for (int i = p < tableau ? std::max(0, n - 1) : 0; i < n; ++i) card(p, i, false);
        if (b.legal(active, p)) border(area(p, std::max(0, n - 1)), 3, {.52f, 1, .74f, 1});
    }
    if (dragging)
        for (int i = held.index; i < b.count(held.pile); ++i) card(held.pile, i, true);
    auto& uiCommands = hud.runtime.frame().commands;
    out.insert(out.end(), uiCommands.begin(), uiCommands.end());
    return list;
}

}
