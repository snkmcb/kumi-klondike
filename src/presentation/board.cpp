#include "presentation/table.hpp"
#include "presentation/card_atlas.hpp"
#include <cmath>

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
Color Table::feltColor() const { return hud.midnight() ? Color{.09f, .16f, .30f, 1} : Color{.055f, .305f, .278f, 1}; }
UiDrawList Table::frame(Felt felt) const {
    using namespace klondike;
    UiDrawList list;
    auto& out = list.commands;
    if (felt == Felt::included) out.emplace_back(DrawRect{{{}, size}, feltColor()});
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
    Pick active = hint ? hint->from : dragging ? held : selected;
    const Pick moving = animation.age < Animation::travel ? animation.destination : Pick{};
    auto card = [&](int p, int i, bool floating) {
        Rect r = area(p, i);
        int image = p == stock || i < b.hidden[p] ? back : b.piles[p][i].id;
        auto flip = [&](float progress) {
            if (progress < .5f) image = back;
            float width = r.size.width * std::max(.02f, std::abs(1 - 2 * progress));
            r.origin.x += (r.size.width - width) / 2;
            r.size.width = width;
        };
        if (p == moving.pile && i >= moving.index) {
            auto start = animation.origins[i - moving.index];
            float t = float(animation.age / Animation::travel);
            float ease = t * (2 - t);
            r.origin.x = std::lerp(start.origin.x, r.origin.x, ease);
            r.origin.y = std::lerp(start.origin.y, r.origin.y, ease);
            r.size.width = std::lerp(start.size.width, r.size.width, ease);
            r.size.height = std::lerp(start.size.height, r.size.height, ease);
            if (p == waste) flip(t);
        } else if (animation.flip == Pick{p, i}) {
            flip(float(std::max(0., animation.age - Animation::travel) / Animation::reveal));
        }
        if (floating) {
            r.origin.x += cursor.x - press.x;
            r.origin.y += cursor.y - press.y;
        }
        Rect shadow = r;
        shadow.origin.y += 3;
        out.emplace_back(DrawRect{shadow, {0, .05f, .07f, .29f}, width() * .075f});
        sprite(r, image);
        if (active.pile == p && i >= active.index) border(r, 3, {1, .72f, .21f, 1});
    };
    for (int p = 0; p < end; ++p) {
        auto r = area(p);
        out.emplace_back(DrawRect{r, {0, .15f, .15f, .27f}, width() * .075f});
        border(r, 1, {.73f, .9f, .78f, .29f});
        if (p == stock || (p >= foundation && p < tableau)) sprite(r, p == stock ? recycle : ace);
        int n = dragging && held.pile == p ? held.index : b.count(p);
        if (moving.pile == p) n = moving.index;
        for (int i = p < tableau ? std::max(0, n - 1) : 0; i < n; ++i) card(p, i, false);
        if (hint ? hint->to == p : b.legal(active, p)) border(area(p, std::max(0, n - 1)), 3, {.52f, 1, .74f, 1});
    }
    if (dragging)
        for (int i = held.index; i < b.count(held.pile); ++i) card(held.pile, i, true);
    if (moving.pile >= 0)
        for (int i = moving.index; i < b.count(moving.pile); ++i) card(moving.pile, i, false);
    if (focus.pile >= 0 && !stopped && !b.won()) {
        auto r = area(focus.pile, focus.index);
        if (focus.pile >= tableau && focus.index + 1 < b.count(focus.pile))
            r.size.height = area(focus.pile, focus.index + 1).origin.y - r.origin.y;
        r.origin.x -= 4;
        r.origin.y -= 4;
        r.size.width += 8;
        r.size.height += 8;
        border(r, 3, {.42f, .82f, 1, 1});
    }
    auto& uiCommands = hud.runtime.frame().commands;
    out.insert(out.end(), uiCommands.begin(), uiCommands.end());
    return list;
}

}
