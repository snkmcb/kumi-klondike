#include "presentation/table.hpp"
#include <iostream>
#include <stdexcept>

using namespace kumihimo;
constexpr PointerId mouse{1};
void require(bool ok, std::string message) {
    if (!ok) throw std::runtime_error(message);
}

// Play a known solvable deal through the same pointer path as the window.
void interactionTest() {
    using namespace klondike;
    app::Table t;
    Board b;
    int id = 0;
    for (int p = tableau; p < end; ++p) {
        b.hidden[p] = p - tableau;
        for (int i = 0; i <= b.hidden[p]; ++i) b.piles[p].insert(b.piles[p].begin(), Card{id++});
    }
    while (id < 52) b.piles[stock].insert(b.piles[stock].begin(), Card{id++});
    t.game = Game(b);
    t.sync();
    auto at = [&](int p) {
        auto r = t.area(p, std::max(0, t.game.board().count(p) - 1));
        return Point{r.origin.x + r.size.width / 2, r.origin.y + r.size.height / 2};
    };
    auto click = [&](Point pos) {
        t.point(PointerDown{mouse, pos});
        t.point(PointerUp{mouse, pos});
    };
    Point pauseButton{890, 35};
    click(at(stock));
    require(t.game.board().count(stock) == 23, "Stock input blocked");
    t.advance(2);
    click(pauseButton);
    require(t.stopped, "Pause button failed");
    click(at(stock));
    t.advance(3);
    require(t.game.board().count(stock) == 23 && t.elapsed == 2 && t.hud.runtime.time() == 5,
            "Modal routing or game clock failed");
    click({480, 345});
    require(!t.stopped, "Resume failed");
    click({890, 604});
    require(t.game.board() == b, "Undo failed");
    t.point(PointerDown{mouse, at(tableau)});
    t.point(PointerMove{mouse, pauseButton});
    require(t.dragging, "Drag lost over HUD");
    t.point(PointerUp{mouse, at(foundation)});
    require(!t.stopped && t.game.board().placed() == 1, "Drop failed");
    t.screen({800, 600});
    for (int i = 1; i < 52; ++i) {
        int from = tableau;
        while (from < end && !t.game.board().count(from)) ++from;
        if (from == end) {
            click(at(stock));
            from = waste;
        }
        click(at(from));
        click(at(foundation + i / 13));
        require(t.game.board().placed() == i + 1, "Move failed at " + std::to_string(i));
    }
    require(t.game.board().won() && t.game.board().score() == 625, "Victory failed");
    click({400, 325});
    require(!t.game.board().won() && !t.started, "New game failed");
}

int main() {
    try {
        interactionTest();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
