#include "presentation/table.hpp"
#include "ui/diagnostics.hpp"
#include <cmath>
#include <limits>

namespace app {
using namespace kumihimo;
Table::Table() { sync(); }
void Table::sync() {
    hud.update(game.board().score(), int(elapsed), stopped, game.board().won(), autoDelay.has_value());
}
void Table::advance(double delta) {
    hud.advance(delta);
    if (!animation.origins.empty()) {
        animation.age += delta;
        if (animation.age >= Animation::travel + (animation.flip.pile >= 0 ? Animation::reveal : 0)) animation = {};
    }
    if (!stopped && started && !game.board().won()) {
        int prev = int(elapsed);
        elapsed += delta;
        if (prev != int(elapsed)) sync();
    }
    if (autoDelay && !hudPress && (*autoDelay -= delta) <= 0) playStep();
}
void Table::stopAuto() {
    if (!autoDelay) return;
    autoDelay.reset();
    sync();
}
void Table::playStep() {
    auto next = game.recommendation();
    if (next.to < 0) {
        stopAuto();
        hud.notify("No hint available");
        return;
    }
    if (next.to == klondike::stock)
        activate({klondike::stock, 0});
    else
        move(next.from, next.to, {});
    started = true;
    if (focus.pile >= 0) focus = top(focus.pile);
    if (game.board().won()) autoDelay.reset();
    if (autoDelay) autoDelay = .55;
    sync();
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
    if (!game.move(from, to)) return false;
    if (game.board().won()) {
        if (!wins || int(elapsed) < bestSeconds) bestSeconds = int(elapsed);
        if (wins < std::numeric_limits<int>::max()) ++wins;
        hud.records(wins, bestSeconds);
    }
    return true;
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
    if (hud.menuOpen()) positionMenu();
}
void Table::clearHint() {
    if (!hint) return;
    hint.reset();
    hud.guidance("DRAW 1");
}
int Table::foundationForFocus() const {
    for (int p = klondike::foundation; p < klondike::tableau; ++p)
        if (game.board().legal(focus, p)) return p;
    return -1;
}
void Table::positionMenu() {
    auto [o, s] = area(focus.pile, focus.index);
    // Leave the rank visible when the viewport shifts the menu over the rightmost column.
    if (focus.pile == klondike::end - 1 || focus.pile == klondike::tableau - 1) o.y += .33f * s.width;
    hud.cardMenu({o.x + s.width, o.y}, foundationForFocus() >= 0);
}
void Table::context(std::optional<Point> at) {
    stopAuto();
    if (boardPress || stopped || game.board().won()) return;
    if (hud.menuOpen()) return hud.closeMenu();
    auto target = at ? hit(*at) : focus;
    if (!game.board().movable(target)) return;
    animation = {};
    clearHint();
    focus = target;
    positionMenu();
}
void Table::act(Action a) {
    if (a == Action::none) return;
    if (autoDelay) {
        stopAuto();
        if (a == Action::autoplay) return;
    }
    if (a == Action::dismiss || a == Action::selectCard || a == Action::toFoundation) {
        if (!hud.menuOpen()) return;
        hud.closeMenu();
        if (a == Action::selectCard) selected = focus;
        if (a == Action::toFoundation && move(focus, foundationForFocus(), {})) {
            selected = {};
            started = true;
            focus = top(focus.pile);
            sync();
        }
        return;
    }
    if (hud.menuOpen()) return;
    if (a == Action::step || a == Action::autoplay) {
        if (stopped || game.board().won() || boardPress || hudPress) return;
        clearHint();
        hud.clearNotice();
        selected = {};
        animation = {};
        if (a == Action::autoplay) autoDelay = 0;
        return playStep();
    }
    if (a == Action::hint) {
        if (stopped || game.board().won() || boardPress) return;
        if (hint) return clearHint();
        animation = {};
        selected = {};
        hint = game.recommendation();
        if (hint->to < 0)
            hud.guidance("No hint available");
        else if (hint->to == klondike::stock)
            hud.guidance(game.board().count(klondike::stock) ? "Draw a card" : "Recycle the waste");
        else
            hud.guidance("Move gold to mint");
        return;
    }
    clearHint();
    animation = {};
    cancel();
    if (a == Action::deal) {
        hud.clearNotice();
        if (focus.pile >= 0) focus = {klondike::stock, 0};
        game = klondike::Game(klondike::deal(std::random_device{}()));
        stopped = started = false;
        elapsed = 0;
    } else if (!game.board().won()) {
        if (a == Action::pause) stopped = !stopped;
        if (a == Action::undo && !stopped) {
            const bool restored = game.undo();
            if (restored && focus.pile >= 0) focus = top(focus.pile);
            hud.notify(restored ? "Move undone" : "Nothing to undo");
        }
    }
    sync();
}
Table::Pick Table::top(int pile) const { return {pile, std::max(0, game.board().count(pile) - 1)}; }
bool Table::activate(Pick target) {
    using namespace klondike;
    if (target.pile == stock) {
        if (!game.draw()) return false;
        if (game.board().count(waste) && hud.runtime.motion() == Motion::full) {
            animation.destination = top(waste);
            animation.origins.push_back(area(stock));
        }
    } else if (!move(selected, target.pile, {})) {
        selected = target != selected && game.board().movable(target) ? target : Pick{};
        return false;
    }
    return true;
}
void Table::key(Key k, CommandSource source) {
    using namespace klondike;
    stopAuto();
    bool confirm = k == Key::enter || k == Key::space;
    if (hud.menuOpen() || stopped || game.board().won()) {
        if (confirm)
            hud.dispatch(Activate{}, source);
        else if (k == Key::escape)
            hud.dispatch(Cancel{}, source);
        else if (k == Key::down)
            hud.dispatch(Navigate{Direction::down}, source);
        else if (k == Key::up)
            hud.dispatch(Navigate{Direction::up}, source);
        act(hud.consume());
        return;
    }
    if (k == Key::escape) return act(Action::pause);
    if (boardPress) return;
    if (focus.pile < 0) focus = top(stock);
    int p = focus.pile;
    if (confirm) {
        clearHint();
        animation = {};
        if (activate(focus)) {
            selected = {};
            started = true;
            focus = top(p);
            sync();
        }
    } else if (k == Key::left || k == Key::right) {
        int first = p < tableau ? stock : tableau;
        int last = p < tableau ? tableau - 1 : end - 1;
        if (k == Key::left)
            focus = top(p == first ? last : p - 1);
        else
            focus = top(p == last ? first : p + 1);
    } else if (k == Key::down) {
        if (p < tableau)
            focus = top(tableau + p + (p >= foundation));
        else if (focus.index < top(p).index)
            ++focus.index;
    } else if (k == Key::up && p >= tableau) {
        if (focus.index > game.board().hidden[p])
            --focus.index;
        else {
            int column = p - tableau;
            focus = top(column - (column >= foundation));
        }
    }
}
void Table::point(decltype(InputEvent::data) data) {
    using namespace klondike;
    if (std::holds_alternative<PointerCancel>(data) && boardPress) cancel();
    if (!boardPress) {
        const bool menu = hud.menuOpen();
        bool claimed = hud.dispatch(data);
        // Freeze the timer while a HUD press awaits activation, including a held Stop.
        if (std::holds_alternative<PointerDown>(data)) hudPress = claimed;
        auto action = hud.consume();
        if (std::holds_alternative<PointerUp>(data) || std::holds_alternative<PointerCancel>(data)) {
            if (hudPress && action == Action::none) stopAuto();
            hudPress = false;
        }
        if (action != Action::none) {
            act(action);
            return;
        }
        if (menu || claimed || stopped || game.board().won()) return;
    }
    if (auto d = std::get_if<PointerDown>(&data)) {
        stopAuto();
        // A new gesture always picks against the committed board.
        clearHint();
        focus = {};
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
        else if (target == hit(press))
            changed = activate(target);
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
