#pragma once
#include "game/game.hpp"
#include "ui/hud.hpp"
#include <optional>

namespace app {
struct Table {
    using Pick = klondike::Pick;
    klondike::Game game{klondike::deal(std::random_device{}())};
    kumihimo::Size size{960, 640};
    Hud hud{size};
    bool stopped = false, started = false;
    double elapsed = 0;
    int wins = 0, bestSeconds = 0;
    Pick selected, held, focus;
    std::optional<klondike::Hint> hint;
    kumihimo::Point press{}, cursor{};
    bool dragging = false, boardPress = false;

    Table();
    void sync();
    void stopAuto();
    void advance(double delta);
    void setMotion(kumihimo::Motion motion);
    void cancel();
    void screen(kumihimo::Size size);
    void context(std::optional<kumihimo::Point> at = {});
    void act(Action action);
    void key(kumihimo::Key key, kumihimo::CommandSource source = kumihimo::CommandSource::keyboard);
    void point(decltype(kumihimo::InputEvent::data) data);
    kumihimo::Rect area(int pile, int index = 0) const;
    enum class Felt { included, external };
    kumihimo::Color feltColor() const;
    kumihimo::UiDrawList frame(Felt felt = Felt::included) const;

private:
    std::optional<double> autoDelay;
    bool hudPress = false;
    void playStep();
    void clearHint();
    int foundationForFocus() const;
    void positionMenu();
    struct Animation {
        static constexpr double travel = .18, reveal = .16;
        double age = 0;
        Pick destination, flip;
        std::vector<kumihimo::Rect> origins;
    } animation;
    bool move(Pick from, int to, kumihimo::Point release);
    bool activate(Pick target);
    Pick top(int pile) const;
    float width() const;
    Pick hit(kumihimo::Point at) const;
};
}
