#include "presentation/table.hpp"
#include "presentation/card_atlas.hpp"
#include <iostream>
#include <stdexcept>

using namespace kumihimo;
constexpr PointerId mouse{1};
void require(bool ok, std::string message) {
    if (!ok) throw std::runtime_error(message);
}

klondike::Board solvable() {
    using namespace klondike;
    Board b;
    int id = 0;
    for (int p = tableau; p < end; ++p) {
        b.hidden[p] = p - tableau;
        for (int i = 0; i <= b.hidden[p]; ++i) b.piles[p].insert(b.piles[p].begin(), Card{id++});
    }
    while (id < 52) b.piles[stock].insert(b.piles[stock].begin(), Card{id++});
    return b;
}

void keyboardTest() {
    using namespace klondike;
    app::Table t;
    Board run;
    run.piles[tableau] = {{12}, {24}, {10}};
    t.game = Game(run);
    t.key(Key::down);
    t.key(Key::up);
    require(t.focus == Pick{tableau, 1}, "Focus exposed queen");
    t.key(Key::escape);
    require(t.stopped && t.hud.runtime.focused() == "resume", "Resume did not take focus");
    t.key(Key::right);
    t.key(Key::enter);
    require(!t.stopped && t.focus == Pick{tableau, 1}, "Restore run focus");
    t.key(Key::up);
    t.key(Key::space);
    t.key(Key::left);
    t.key(Key::enter);
    require(t.game.board().piles[end - 1] == run.piles[tableau], "Move king run to empty column");
    t.act(app::Action::undo);
    require(t.game.board() == run && t.focus == Pick{end - 1, 0}, "Undo to empty column");
    t.key(Key::escape);
    t.key(Key::escape);
    require(!t.stopped, "Cancel pause");

    t.game = Game(solvable());
    t.sync();
    auto play = [&](int pile) {
        if (pile >= tableau && t.focus.pile < tableau) t.key(Key::down);
        if (pile < tableau && t.focus.pile >= tableau) t.key(Key::up);
        for (int n = 0; n < 7 && t.focus.pile != pile; ++n) t.key(Key::right);
        require(t.focus.pile == pile, "Unreachable pile");
        t.key(Key::enter);
    };
    for (int i = 0; i < 52; ++i) {
        int from = tableau;
        while (from < end && !t.game.board().count(from)) ++from;
        if (from == end) {
            play(stock);
            from = waste;
        }
        play(from);
        play(foundation + i / 13);
        require(t.game.board().placed() == i + 1, "Keyboard move failed at " + std::to_string(i));
    }
    require(t.game.board().won() && t.hud.runtime.focused() == "restart", "Victory focus");
    t.key(Key::space);
    require(!t.started && t.game.board().count(stock) == 24 && t.focus.pile == stock, "Restart focus");
}

// Play a known solvable deal through the same pointer path as the window.
void interactionTest() {
    using namespace klondike;
    app::Table t;
    auto b = solvable();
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
    auto sprites = [&] {
        std::vector<DrawImage> images;
        auto frame = t.frame();
        for (auto& cmd : frame.commands)
            if (auto image = std::get_if<DrawImage>(&cmd); image && image->image == app::deck_image)
                images.push_back(*image);
        return images;
    };
    Point pauseButton{890, 35};
    click(at(stock));
    require(t.game.board().count(stock) == 23, "Stock input blocked");
    auto draw = sprites().back();
    require(draw.rect == t.area(stock), "Draw must start at stock");
    t.advance(.125);
    auto drawn = sprites().back();
    require(drawn.source != draw.source && drawn.rect.size.width < draw.rect.size.width, "Missing draw flip");
    t.advance(1.875);
    auto landed = sprites();
    require(std::count_if(landed.begin(), landed.end(),
                          [&](const DrawImage& image) {
                              return image.source == drawn.source && image.rect == t.area(waste);
                          }) == 1,
            "Draw did not settle");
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
    // The two of the first suit covers the three. Undo during each half of the sequence.
    auto original = sprites();
    auto source = t.area(tableau + 1, 1);
    auto before = t.game.board();
    auto playTwo = [&] {
        click(at(tableau + 1));
        click(at(foundation));
        require(t.game.board().placed() == 2 && t.game.board().hidden[tableau + 1] == 0,
                "Move and reveal must commit together");
    };
    playTwo();
    auto start = sprites();
    t.advance(.08);
    auto midway = sprites();
    require(start.back().rect == source && midway.back().rect.origin.y < start.back().rect.origin.y &&
                midway.back().rect.origin.y > t.area(foundation).origin.y,
            "Missing card travel");
    t.act(app::Action::undo);
    require(t.game.board() == before && sprites() == original, "Undo during travel");
    playTwo();
    t.advance(.18);
    auto covered = sprites();
    t.advance(.05);
    auto turning = sprites();
    require(turning != covered && turning.size() == covered.size(), "Missing reveal animation");
    click({730, 565});
    require(t.game.board() == before && sprites() == original, "HUD Undo during flip");
    t.advance(.5);
    require(sprites() == original, "Stale animation after Undo");
    playTwo();
    t.advance(.4);
    auto finished = sprites();
    require(finished != turning && finished != covered, "Reveal did not finish");
    t.act(app::Action::undo);
    playTwo();
    t.advance(.04);
    t.setMotion(Motion::reduced);
    require(sprites() == finished, "Motion preference did not settle move");
    t.act(app::Action::undo);
    playTwo();
    require(sprites() == finished, "Reduced motion should skip travel and reveal");
    t.act(app::Action::undo);
    t.setMotion(Motion::full);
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
        keyboardTest();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
