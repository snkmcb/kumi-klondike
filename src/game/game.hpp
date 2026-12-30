#pragma once
#include <algorithm>
#include <array>
#include <random>
#include <vector>

namespace klondike {
constexpr int stock = 0, waste = 1, foundation = 2, tableau = 6, end = 13;
struct Card {
    int id;
    int rank() const { return id % 13 + 1; }
    int suit() const { return id / 13; }
    bool red() const { return suit() % 2 == 1; }
    bool operator==(const Card&) const = default;
};
struct Pick {
    int pile = -1, index = -1;
    bool operator==(const Pick&) const = default;
};
struct Hint {
    Pick from;
    int to = -1; // Stock means draw or recycle.
};
struct Board {
    std::array<std::vector<Card>, end> piles;
    std::array<int, end> hidden{};
    bool operator==(const Board&) const = default;
    int count(int p) const { return static_cast<int>(piles[p].size()); }
    int placed() const {
        int n = 0;
        for (int p = foundation; p < tableau; ++p) n += count(p);
        return n;
    }
    bool won() const { return placed() == 52; }
    int score() const {
        int n = 21;
        for (int h : hidden) n -= h;
        return placed() * 10 + n * 5;
    }
    bool movable(Pick a) const {
        int p = a.pile;
        // Every exposed tableau suffix is a valid run by construction.
        return p >= waste && p < end && a.index >= hidden[p] && a.index < count(p) &&
               (p >= tableau || a.index == count(p) - 1);
    }
    bool legal(Pick a, int to) const {
        if (!movable(a) || to < foundation || to >= end || a.pile == to) return false;
        auto c = piles[a.pile][a.index];
        auto& dst = piles[to];
        if (to < tableau)
            return a.index == count(a.pile) - 1 && c.rank() == count(to) + 1 &&
                   (dst.empty() || dst.back().suit() == c.suit());
        return dst.empty() ? c.rank() == 13 : dst.back().red() != c.red() && dst.back().rank() == c.rank() + 1;
    }
};
inline Hint suggest(const Board& b) {
    // Once both opposite suits are high enough, this card is no longer needed as a landing spot.
    auto safe = [&](Card c) {
        if (c.rank() <= 2) return true;
        int ready = 0;
        for (int p = foundation; p < tableau; ++p)
            if (b.count(p) >= c.rank() - 1 && b.piles[p].back().red() != c.red()) ++ready;
        return ready == 2;
    };
    Hint best;
    int priority = 0;
    for (int p = waste; p < end; ++p) {
        if (!b.count(p) || (p >= foundation && p < tableau)) continue;
        for (int i = p == waste ? b.count(p) - 1 : b.hidden[p]; i < b.count(p); ++i) {
            Pick from{p, i};
            for (int to = foundation; to < end; ++to) {
                if (!b.legal(from, to)) continue;
                int rank = 0;
                if (p >= tableau && i > 0 && i == b.hidden[p])
                    rank = 6;
                else if (to < tableau)
                    rank = safe(b.piles[p][i]) ? 5 : 1;
                else if (p == waste)
                    rank = b.count(to) ? 3 : 4;
                else if (i == 0 && b.count(to))
                    rank = 2; // Consolidate columns, never shuttle a king between empty spaces.
                if (rank > priority) {
                    priority = rank;
                    best = {from, to};
                }
            }
        }
    }
    if (!priority && (b.count(stock) || b.count(waste))) return {{}, stock};
    return best;
}
inline Board deal(unsigned seed) {
    Board b;
    auto& deck = b.piles[stock];
    for (int i = 0; i < 52; ++i) deck.push_back({i});
    std::shuffle(deck.begin(), deck.end(), std::mt19937(seed));
    for (int row = 0; row < 7; ++row)
        for (int p = tableau + row; p < end; ++p) {
            b.piles[p].push_back(deck.back());
            deck.pop_back();
            b.hidden[p] = row;
        }
    return b;
}
class Game {
    Board b;
    std::vector<Board> history;

public:
    explicit Game(Board initial) : b(std::move(initial)) {}
    const Board& board() const { return b; }
    Hint recommendation() const {
        auto next = suggest(b);
        if (next.to != stock) return next;
        // Only draws and recycles change stock size. Stop before revisiting a stock
        // position since the last move. Undo automatically restores the search boundary.
        int current = b.count(stock);
        const int target = current ? current - 1 : b.count(waste);
        for (auto it = history.rbegin(); it != history.rend(); ++it) {
            int previous = it->count(stock);
            if (previous == current) break;
            if (previous == target) return {};
            current = previous;
        }
        return next;
    }
    bool draw() {
        auto& deck = b.piles[stock];
        auto& out = b.piles[waste];
        if (deck.empty() && out.empty()) return false;
        history.push_back(b);
        if (deck.empty()) {
            deck.assign(out.rbegin(), out.rend());
            out.clear();
        } else {
            out.push_back(deck.back());
            deck.pop_back();
        }
        return true;
    }
    bool move(Pick a, int to) {
        if (!b.legal(a, to)) return false;
        history.push_back(b);
        auto& src = b.piles[a.pile];
        auto& dst = b.piles[to];
        dst.insert(dst.end(), src.begin() + a.index, src.end());
        src.resize(a.index);
        int& h = b.hidden[a.pile];
        if (h && h == a.index) --h;
        return true;
    }
    bool undo() {
        if (history.empty()) return false;
        b = std::move(history.back());
        history.pop_back();
        return true;
    }
};
} // namespace klondike
