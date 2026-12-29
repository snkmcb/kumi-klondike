#include "presentation/table.hpp"
#include "ui/diagnostics.hpp"
#include <cmath>

namespace app {
using namespace kumihimo;
Table::Table() { sync(); }
void Table::sync() { hud.update(game.board().score(), int(elapsed), stopped, game.board().won()); }
void Table::advance(double delta) {
    take(hud.runtime.advance(hud.runtime.time() + delta));
    if (!animation.origins.empty()) {
        animation.age += delta;
        if (animation.age >= Animation::travel + (animation.flip.pile >= 0 ? Animation::reveal : 0)) animation = {};
    }
    if (!stopped && started && !game.board().won()) {
        int prev = int(elapsed);
        elapsed += delta;
        if (prev != int(elapsed)) sync();
    }
}
void Table::setMotion(Motion motion) {
    if (motion == hud.runtime.motion()) return;
    take(hud.runtime.update([&](authoring::Change& change) { change.motion(motion); }));
    if (motion != Motion::full) animation = {};
}
bool Table::move(Pick from, int to, Point release) {
    using namespace klondike;
    const auto& b = game.board();
    if (!b.legal(from, to)) return false;
    // Capture the old layout before the move can change column spacing or card size.
    if (hud.runtime.motion() == Motion::full) {
        animation.destination = {to, b.count(to)};
        if (from.index > 0 && from.index == b.hidden[from.pile]) animation.flip = {from.pile, from.index - 1};
        for (int i = from.index; i < b.count(from.pile); ++i) {
            auto r = area(from.pile, i);
            if (dragging) {
                r.origin.x += release.x - press.x;
                r.origin.y += release.y - press.y;
            }
            animation.origins.push_back(r);
        }
    }
    return game.move(from, to);
}
void Table::cancel() {
    held = selected = {};
    dragging = boardPress = false;
}
void Table::screen(Size s) {
    animation = {};
    cancel();
    size = s;
    take(hud.runtime.resize(s));
}
void Table::act(Action a) {
    if (a == Action::none) return;
    animation = {};
    cancel();
    if (a == Action::deal) {
        game = klondike::Game(klondike::deal(std::random_device{}()));
        stopped = started = false;
        elapsed = 0;
    } else if (!game.board().won()) {
        if (a == Action::pause) stopped = !stopped;
        if (a == Action::undo && !stopped) game.undo();
    }
    sync();
}
void Table::point(decltype(InputEvent::data) data) {
    using namespace klondike;
    if (std::holds_alternative<PointerCancel>(data)) cancel();
    if (!boardPress) {
        bool claimed = hud.dispatch(data);
        if (auto action = hud.consume(); action != Action::none) {
            act(action);
            return;
        }
        if (claimed || stopped || game.board().won()) return;
    }
    if (auto d = std::get_if<PointerDown>(&data)) {
        // A new gesture always picks against the committed board.
        animation = {};
        press = cursor = d->position;
        // End the unclaimed UI press before the board takes exclusive ownership.
        hud.dispatch(PointerCancel{d->pointer});
        boardPress = true;
        auto pick = hit(press);
        held = game.board().movable(pick) ? pick : Pick{};
    } else if (auto m = std::get_if<PointerMove>(&data)) {
        cursor = m->position;
        if (held.pile >= 0 && std::hypot(cursor.x - press.x, cursor.y - press.y) > 4) dragging = true;
    } else if (auto u = std::get_if<PointerUp>(&data); u && boardPress) {
        auto target = hit(u->position);
        bool changed = false;
        if (dragging)
            changed = move(held, target.pile, u->position);
        else if (target == hit(press)) {
            if (target.pile == stock) {
                changed = game.draw();
                if (changed && game.board().count(waste) && hud.runtime.motion() == Motion::full) {
                    animation.destination = {waste, game.board().count(waste) - 1};
                    animation.origins.push_back(area(stock));
                }
            } else if (!(changed = move(selected, target.pile, u->position))) {
                selected = held == selected ? Pick{} : held;
            }
        }
        if (changed || dragging) selected = {};
        if (changed) {
            started = true;
            sync();
        }
        held = {};
        dragging = boardPress = false;
    }
}

}
