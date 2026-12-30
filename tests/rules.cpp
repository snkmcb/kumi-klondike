#include "game/game.hpp"
#include <iostream>
#include <stdexcept>
using namespace klondike;
#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) throw std::runtime_error(#x);                                                                        \
    } while (false)
void checkDeck(const Board& b) {
    std::array<int, 52> seen{};
    for (int p = 0; p < end; ++p) {
        CHECK(!b.hidden[p] || b.hidden[p] < b.count(p));
        for (auto c : b.piles[p]) CHECK(++seen.at(c.id) == 1);
    }
    for (int n : seen) CHECK(n == 1);
}
void initial() {
    for (unsigned seed = 0; seed < 100; ++seed) {
        auto b = deal(seed);
        checkDeck(b);
        CHECK(b == deal(seed));
        CHECK(b.score() == 0);
        for (int i = 0; i < 7; ++i) {
            CHECK(b.count(tableau + i) == i + 1);
            CHECK(b.hidden[tableau + i] == i);
        }
        Game g(b);
        CHECK(!g.undo());
        CHECK(!g.move({stock, 23}, tableau));
        CHECK(!g.move({12, 5}, 7));
        CHECK(!g.undo());
        for (int i = 0; i < 24; ++i) {
            CHECK(g.draw());
            CHECK(g.board().piles[waste].back() == b.piles[stock][23 - i]);
            checkDeck(g.board());
        }
        auto empty = g.board();
        CHECK(g.draw());
        CHECK(g.board() == b);
        CHECK(g.undo());
        CHECK(g.board() == empty);
        for (int i = 0; i < 24; ++i) CHECK(g.undo());
        CHECK(g.board() == b);
        CHECK(!g.undo());
    }
}
void moves() {
    Board b = deal(13);
    // A complete deck with a red queen and black jack over one hidden card.
    b.piles = {};
    b.hidden = {};
    b.hidden[6] = 1;
    b.piles[6] = {{0}, {24}, {10}};
    b.piles[7] = {{12}};
    b.piles[8] = {{25}};
    for (int i = 0; i < 52; ++i)
        if (i != 0 && i != 24 && i != 10 && i != 12 && i != 25) b.piles[0].push_back({i});
    Game g(b);
    CHECK(!g.move({6, 1}, 8));
    auto hint = suggest(b);
    CHECK((hint.from == Pick{6, 1} && hint.to == 7));
    CHECK(!g.move({6, 1}, 9));
    CHECK(!g.move({6, 1}, 2));
    CHECK(!g.move({6, 2}, 7));
    CHECK(g.move({6, 1}, 7));
    CHECK(g.board().hidden[6] == 0);
    CHECK(g.board().score() == b.score() + 5);
    checkDeck(g.board());
    CHECK(g.move({6, 0}, 2));
    CHECK(g.board().score() == b.score() + 15);
    CHECK(!g.move({7, 2}, 2));
    CHECK(g.move({7, 0}, 9));
    CHECK(g.board().count(9) == 3);
    checkDeck(g.board());
    CHECK(g.undo() && g.undo() && g.undo());
    CHECK(g.board() == b);
    Board t;
    t.piles[2] = {{0}};
    t.piles[6] = {{14}};
    t.piles[1] = {{27}};
    Game f(t);
    CHECK(!f.move({1, 0}, 2));
    CHECK(f.move({2, 0}, 6));
    CHECK(f.move({6, 1}, 3));
}
void hints() {
    Board b;
    b.piles[tableau] = {{12}};
    CHECK(suggest(b).to == -1);
    b.piles[stock] = {{0}};
    CHECK(suggest(b).to == stock);
    b.piles[stock].clear();
    b.piles[waste] = {{4}};
    CHECK(suggest(b).to == stock);
    b.piles[waste].push_back({0});
    CHECK(suggest(b).to == foundation);
    for (unsigned seed = 0; seed < 100; ++seed) {
        auto board = deal(seed);
        auto hint = suggest(board);
        CHECK(hint.to == stock || board.legal(hint.from, hint.to));
    }
}
void assistedPlay() {
    Board b;
    b.piles[stock] = {{8}};
    b.piles[waste] = {{0}, {5}};
    Game pass(b);
    CHECK(pass.draw() && pass.recommendation().to == stock);
    CHECK(pass.draw() && pass.draw() && pass.recommendation().to == foundation);
    CHECK(pass.undo() && pass.recommendation().to == stock);

    for (unsigned seed = 0; seed < 100; ++seed) {
        Game game(deal(seed));
        int steps = 0;
        for (;;) {
            auto next = game.recommendation();
            if (next.to < 0) break;
            CHECK(++steps < 2000);
            CHECK(next.to == stock ? game.draw() : game.move(next.from, next.to));
            checkDeck(game.board());
        }
        while (steps-- > 0) CHECK(game.undo());
        CHECK(game.board() == deal(seed));
    }
}
int main() {
    try {
        initial();
        moves();
        hints();
        assistedPlay();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
