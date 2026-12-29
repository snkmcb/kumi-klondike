#include "presentation/table.hpp"
#include "ui/diagnostics.hpp"
#include <cmath>

namespace app {
using namespace kumihimo;
Table::Table() { sync(); }
void Table::sync() { hud.update(game.board().score(), int(elapsed), stopped, game.board().won()); }
void Table::advance(double delta) {
    take(hud.runtime.advance(hud.runtime.time() + delta));
    if (!stopped && started && !game.board().won()) {
        int prev = int(elapsed);
        elapsed += delta;
        if (prev != int(elapsed)) sync();
    }
}
void Table::cancel() {
    held = selected = {};
    dragging = boardPress = false;
}
void Table::screen(Size s) {
    cancel();
    size = s;
    take(hud.runtime.resize(s));
}
void Table::act(Action a) {
    if (a == Action::none) return;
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
            changed = game.move(held, target.pile);
        else if (target == hit(press)) {
            if (target.pile == stock)
                changed = game.draw();
            else if (!(changed = game.move(selected, target.pile))) {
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
