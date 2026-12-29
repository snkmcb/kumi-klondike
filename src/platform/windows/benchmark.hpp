#pragma once
#include "presentation/table.hpp"

namespace app::benchmark {
constexpr unsigned seed = 42;
constexpr unsigned cycle = 30;
constexpr unsigned frames = cycle * 6;

inline void prepare(Table& table) {
    table.game = klondike::Game(klondike::deal(seed));
    table.focus = {klondike::stock, 0};
    table.setMotion(kumihimo::Motion::full);
    table.sync();
}

// Frame numbers are the input timestamps. Each cycle returns to the same stock.
inline void advance(Table& table, unsigned frame) {
    using kumihimo::Key;
    switch (frame % cycle) {
        case 0:
            table.key(Key::enter);
            break;
        case 12:
            table.act(Action::hint);
            break;
        case 16:
            table.key(Key::escape);
            break;
        case 24:
            table.key(Key::enter);
            break;
        case 27:
            table.act(Action::undo);
            break;
    }
    table.advance(1.0 / 60);
}
}
