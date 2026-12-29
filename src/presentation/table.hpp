#pragma once
#include "game/game.hpp"
#include "ui/hud.hpp"

namespace app {
struct Table {
    using Pick = klondike::Pick;
    klondike::Game game{klondike::deal(std::random_device{}())};
    kumihimo::Size size{960, 640};
    Hud hud{size};
    bool stopped = false, started = false;
    double elapsed = 0;
    Pick selected, held;
    kumihimo::Point press{}, cursor{};
    bool dragging = false, boardPress = false;

    Table();
    void sync();
    void advance(double delta);
    void cancel();
    void screen(kumihimo::Size size);
    void act(Action action);
    void point(decltype(kumihimo::InputEvent::data) data);
    kumihimo::Rect area(int pile, int index = 0) const;
    kumihimo::UiDrawList frame() const;

private:
    float width() const;
    Pick hit(kumihimo::Point at) const;
};
}
