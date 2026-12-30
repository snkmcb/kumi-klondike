#include "presentation/table.hpp"
#include "presentation/card_atlas.hpp"
#include "platform/windows/window/gamepad.hpp"
#include "platform/windows/verification/benchmark.hpp"
#include "ui/diagnostics.hpp"
#include "platform/windows/storage/profile.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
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

void profileTest() {
    namespace fs = std::filesystem;
    const auto dir = fs::temp_directory_path() / ("klondike-test-" + std::to_string(GetCurrentProcessId()));
    const auto path = dir / "profile.txt";
    require(!fs::exists(dir), "Test profile directory already exists");
    require(app::loadProfile(path) == app::Profile{}, "Missing profile must use defaults");
    app::Table original;
    original.key(Key::escape);
    for (int i = 0; i < 3; ++i) {
        original.key(Key::down);
        original.key(Key::enter);
    }
    original.wins = 12;
    original.bestSeconds = 185;
    const auto saved = app::Profile::from(original);
    require(saved == app::Profile{{true, true, true}, 12, 185}, "Profile snapshot");
    require(app::saveProfile(path, saved), "Write profile");
    app::Table restored;
    app::loadProfile(path).restore(restored);
    require(app::Profile::from(restored) == saved && !restored.started && !restored.stopped, "Restore on a fresh deal");
    restored.key(Key::escape);
    for (auto id : {"felt", "theme", "scale"})
        require(app::take(restored.hud.runtime.semantic(id)).selected == true, "Restored switch");
    auto visible = [&](const char* label, float size) {
        auto expected = app::take(restored.hud.placeholder.shape(label, {.size = size}));
        for (auto& command : restored.hud.runtime.frame().commands)
            if (auto draw = std::get_if<DrawGlyphRun>(&command); draw && draw->run == expected) return true;
        return false;
    };
    require(visible("Wins  12      Best  03:05", 20), "Restored record or large HUD missing");
    for (auto bad : {"", "klondike-v2 1 1 1 12 185 end", "klondike-v1 0 0 0 12 18", "klondike-v1 2 1 0 1 0 end",
                     "klondike-v1 1 0 0 -1 2 end", "klondike-v1 1 0 0 0 2 end", "klondike-v1 1 0 0 1 0 end junk"}) {
        std::ofstream(path) << bad;
        require(app::loadProfile(path) == app::Profile{}, "Invalid profile accepted");
    }
    app::loadProfile(path).restore(restored);
    require(visible("Wins  0      Best  --:--", 16), "Default record missing");
    require(app::saveProfile(path, saved) && app::loadProfile(path) == saved, "Replace corrupt profile");
    fs::remove(path);
    fs::remove(dir);
}

void benchmarkTest() {
    namespace replay = app::benchmark;
    std::ostringstream trace;
    replay::writeTrace(trace, {2, 1}, {10, 8}, {5, 6}, {{1, 2, 3, 4}, {2, 2, 2, 2}});
    require(trace.str() == "frame,phase,table_ms,record_and_submit_ms,prepare_ms,upload_ms,draw_ms,submit_ms,gpu_ms\n"
                           "30,0,2,10,1,2,3,4,5\n31,1,1,8,2,2,2,2,6\n",
            "Benchmark trace must preserve frame order after warm-up");
    for (auto count : {replay::frames - replay::cycle, replay::longFrames - replay::cycle}) {
        std::vector<double> samples(count);
        std::iota(samples.rbegin(), samples.rend(), 1.0);
        const auto stats = replay::summarize(samples);
        require(stats.mean == (count + 1) / 2.0 && stats.peak == count && stats.p95 == (count == 150 ? 143 : 3420),
                "Benchmark timing distribution");
    }
    app::Table t;
    replay::prepare(t);
    const auto initial = klondike::deal(replay::seed);
    for (unsigned i = 0; i < replay::longFrames; ++i) {
        replay::advance(t, i);
        const auto frame = i % replay::cycle;
        if (frame == 0) require(t.game.board().count(klondike::stock) == 23, "Replay draw");
        if (frame == 12) require(t.hint.has_value(), "Replay hint");
        if (frame == 16) {
            auto resume = app::take(t.hud.runtime.semantic("resume"));
            auto undo = app::take(t.hud.runtime.semantic("undo"));
            require(t.stopped && !t.hint && resume.role == SemanticRole::button && resume.name == "Resume" &&
                        resume.focused && !resume.actions.empty(),
                    "Replay pause focus");
            require(!undo.enabled && undo.actions.empty(), "Undo available behind modal");
        }
        if (frame == 24) require(!t.stopped && app::take(t.hud.runtime.semantic("undo")).enabled, "Replay resume");
        if (frame == 27) require(t.game.board() == initial, "Replay undo");
    }
}

void navigationTest(bool controller) {
    using namespace klondike;
    app::Table t;
    app::Gamepad pad;
    std::chrono::microseconds now{};
    auto sample = [&](WORD buttons, int x = 0) {
        XINPUT_GAMEPAD state{};
        state.wButtons = buttons;
        state.sThumbLX = x;
        pad.update(t, state, now);
        now += std::chrono::milliseconds(10);
    };
    auto tap = [&](WORD buttons) {
        sample(buttons);
        sample(0);
    };
    auto press = [&](Key key) {
        if (!controller) return t.key(key);
        switch (key) {
            case Key::left:
                return tap(XINPUT_GAMEPAD_DPAD_LEFT);
            case Key::right:
                return tap(XINPUT_GAMEPAD_DPAD_RIGHT);
            case Key::down:
                return tap(XINPUT_GAMEPAD_DPAD_DOWN);
            case Key::up:
                return tap(XINPUT_GAMEPAD_DPAD_UP);
            case Key::escape:
                return tap(XINPUT_GAMEPAD_B);
            case Key::space:
            case Key::enter:
                return tap(XINPUT_GAMEPAD_A);
            default:
                throw std::runtime_error("Unmapped test key");
        }
    };
    if (controller) {
        tap(XINPUT_GAMEPAD_A);
        require(!t.started, "Held A on connection drew a card");
        sample(XINPUT_GAMEPAD_A);
        sample(XINPUT_GAMEPAD_A);
        require(t.game.board().count(stock) == 23, "Held A should draw once");
        pad.reset();
        tap(XINPUT_GAMEPAD_Y);
        require(t.game.board().count(stock) == 23, "Held Y on refocus restarted");
        tap(XINPUT_GAMEPAD_Y);
        require(!t.started && t.game.board().count(stock) == 24, "New deal");
        sample(0, 3000);
        require(t.focus.pile == stock, "Stick drift");
        sample(0, 25000);
        sample(0, 25000);
        require(t.focus.pile == waste, "Stick repeat too soon");
        now += std::chrono::milliseconds(400);
        sample(0, 25000);
        require(t.focus.pile == foundation, "Missing stick repeat");
        sample(0);
        press(Key::left);
        press(Key::left);
    }
    Board run;
    run.piles[tableau] = {{12}, {24}, {10}};
    t.game = Game(run);
    press(Key::down);
    press(Key::up);
    require(t.focus == Pick{tableau, 1}, "Focus exposed queen");
    press(Key::escape);
    require(t.stopped && t.hud.runtime.focused() == "resume", "Resume did not take focus");
    press(Key::down);
    require(t.hud.runtime.focused() == "felt", "Cannot focus felt switch");
    press(Key::enter);
    require(t.stopped && t.hud.midnight(), "Cannot change felt while paused");
    auto felt = app::take(t.hud.runtime.semantic("felt"));
    require(felt.role == SemanticRole::switch_ && felt.focused && felt.selected == true, "Felt switch semantics");
    for (auto id : {"theme", "scale"}) {
        press(Key::down);
        press(Key::enter);
        auto setting = app::take(t.hud.runtime.semantic(id));
        require(setting.focused && setting.selected == true, "Appearance switch lost focus or value");
    }
    press(Key::down);
    auto fullscreen = app::take(t.hud.runtime.semantic("fullscreen"));
    require(fullscreen.focused && fullscreen.role == SemanticRole::button && fullscreen.name == "Enter fullscreen",
            "Missing fullscreen button");
    press(Key::enter);
    require(t.stopped && t.hud.consumeFullscreenRequest() && !t.hud.consumeFullscreenRequest(),
            "Expected one fullscreen request while paused");
    t.hud.setFullscreen(true);
    fullscreen = app::take(t.hud.runtime.semantic("fullscreen"));
    require(fullscreen.focused && fullscreen.name == "Exit fullscreen", "Fullscreen label or focus lost");
    press(Key::enter);
    require(t.stopped && t.hud.consumeFullscreenRequest(), "Missing window restore request");
    t.hud.setFullscreen(false);
    press(Key::up);
    press(Key::up);
    press(Key::up);
    press(Key::up);
    press(Key::right);
    press(Key::enter);
    require(!t.stopped && t.focus == Pick{tableau, 1}, "Restore run focus");
    press(Key::up);
    press(Key::space);
    press(Key::left);
    press(Key::enter);
    require(t.game.board().piles[end - 1] == run.piles[tableau], "Move king run to empty column");
    if (controller)
        tap(XINPUT_GAMEPAD_X);
    else
        t.act(app::Action::undo);
    require(t.game.board() == run && t.focus == Pick{end - 1, 0}, "Undo to empty column");
    press(Key::escape);
    press(Key::escape);
    require(!t.stopped, "Cancel pause");

    t.game = Game(solvable());
    t.sync();
    auto play = [&](int pile) {
        if (pile >= tableau && t.focus.pile < tableau) press(Key::down);
        if (pile < tableau && t.focus.pile >= tableau) press(Key::up);
        for (int n = 0; n < 7 && t.focus.pile != pile; ++n) press(Key::right);
        require(t.focus.pile == pile, "Unreachable pile");
        press(Key::enter);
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
        require(t.game.board().placed() == i + 1, "Navigation move failed at " + std::to_string(i));
    }
    require(t.game.board().won() && t.hud.runtime.focused() == "restart", "Victory focus");
    auto restart = app::take(t.hud.runtime.semantic("restart"));
    require(restart.focused && restart.name == "New Game" && !restart.actions.empty(), "Victory semantics");
    t.sync();
    require(t.wins == 1 && t.bestSeconds == int(t.elapsed), "Session result");
    press(Key::space);
    require(t.wins == 1 && t.hud.midnight(), "Lost session state on restart");
    require(!t.started && t.game.board().count(stock) == 24 && t.focus.pile == stock, "Restart focus");
    press(Key::escape);
    for (auto id : {"theme", "scale"})
        require(app::take(t.hud.runtime.semantic(id)).selected == true, "Lost appearance on restart");
}

void noticeTest() {
    using app::Action;
    for (auto motion : {Motion::full, Motion::reduced}) {
        app::Table t;
        t.setMotion(motion);
        auto& ui = t.hud.runtime;
        t.act(Action::undo);
        auto status = app::take(ui.semantic("feedback"));
        require(status.role == SemanticRole::status && status.name == "Nothing to undo" && !status.focusable &&
                    status.actions.empty(),
                "Missing empty history feedback");
        t.advance(4);
        require(t.elapsed == 0, "Notice started the game clock");
        t.key(Key::enter);
        t.act(Action::undo);
        status = app::take(ui.semantic("feedback"));
        require(t.focus.pile == klondike::stock && status.role == SemanticRole::status && status.name == "Move undone",
                "Undo must replace feedback and retain board focus");
        t.advance(1);
        t.key(Key::escape);
        t.advance(3.75);
        require(!app::take(ui.semantic("feedback")).enabled && ui.focused() == "resume",
                "Pause must take precedence over the refreshed notice");
        t.advance(.25);
        require(!ui.semantic("feedback") && ui.focused() == "resume" && t.elapsed == 1,
                "Notice must expire on UI time without disturbing pause");
        t.key(Key::escape);
        t.act(Action::undo);
        t.act(Action::hint);
        require(t.hint && !ui.semantic("feedback"), "Feedback obscured hint");
        t.act(Action::undo);
        t.act(Action::deal);
        require(!ui.semantic("feedback"), "Stale feedback after new game");
    }
}

void appearanceTest() {
    app::Table t;
    auto click = [&](Point pos) {
        t.point(PointerDown{mouse, pos});
        t.point(PointerUp{mouse, pos});
    };
    auto box = [&](std::string_view id) {
        for (auto& node : t.hud.runtime.inspection().elements)
            if (node.id == id && node.geometry) return node.geometry->border_box;
        throw std::runtime_error("Missing HUD control");
    };
    auto activate = [&](std::string_view id) {
        auto [o, s] = box(id);
        click({o.x + s.width / 2, o.y + s.height / 2});
    };
    auto paint = [&](Rect box) {
        for (auto& command : t.hud.runtime.frame().commands)
            if (auto rect = std::get_if<DrawRect>(&command); rect && rect->rect == box) return rect->color;
        throw std::runtime_error("No button fill at inspected bounds");
    };
    auto checkTitle = [&] {
        auto mark = box("emblem"), title = box("title"), stats = box("scoreboard");
        require(mark.origin.x + mark.size.width < title.origin.x &&
                    title.origin.x + title.size.width < stats.origin.x &&
                    stats.origin.x + stats.size.width < box("pause").origin.x,
                "Overlapping title bar");
        for (const auto& command : t.hud.runtime.frame().commands)
            if (auto image = std::get_if<DrawImage>(&command);
                image && image->image == app::Hud::emblem && image->rect == mark)
                return;
        throw std::runtime_error("Missing HUD emblem");
    };
    for (Size viewport : {Size{800, 600}, Size{880, 608}, Size{960, 640}, Size{1100, 760}}) {
        t.screen(viewport);
        auto stock = t.area(klondike::stock);
        checkTitle();
        auto normal = box("pause");
        auto color = paint(normal);
        activate("pause");
        activate("theme");
        activate("resume");
        require(box("pause") == normal && paint(normal) != color, "Palette must change only paint");
        activate("pause");
        activate("scale");
        t.screen({viewport.width + 80, viewport.height + 60});
        t.screen(viewport);
        require(t.stopped && !app::take(t.hud.runtime.semantic("undo")).enabled, "Lost modal routing");
        activate("resume");
        checkTitle();
        auto large = box("pause");
        auto undo = box("undo");
        activate("undo");
        auto [origin, size] = box("feedback");
        require(box("undo") == undo && origin.y >= viewport.height - 68 && origin.y + size.height <= viewport.height,
                "Notice moved Undo or overflowed the bar");
        for (auto id : {"feedback", "feedback-mark", "feedback-message"}) {
            auto [o, s] = box(id);
            Point center{o.x + s.width / 2, o.y + s.height / 2};
            t.point(PointerDown{mouse, center});
            require(t.boardPress, std::string(id) + " intercepted board input");
            t.point(PointerUp{mouse, center});
            require(!t.boardPress, "Notice left a board gesture active");
        }
        t.advance(5);
        require(large.origin.x < normal.origin.x - 3 && large.size.height > normal.size.height &&
                    paint(large) != color && t.area(klondike::stock) == stock,
                "Large HUD lost palette, failed to grow or changed board geometry");
        click({large.origin.x + 2, large.origin.y + large.size.height / 2});
        require(t.stopped && t.hud.runtime.focused() == "resume", "Enlarged button edge missed");
        activate("theme");
        activate("resume");
        require(box("pause") == large && paint(large) == color, "Palette reset changed size");
        activate("pause");
        activate("scale");
        activate("resume");
        require(box("pause") == normal && paint(normal) == color, "Default HUD not restored");
    }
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
    auto control = [&](std::string id) {
        for (auto& node : t.hud.runtime.inspection().elements) {
            if (node.id != id || !node.geometry) continue;
            auto [o, s] = node.geometry->border_box;
            return Point{o.x + s.width / 2, o.y + s.height / 2};
        }
        throw std::runtime_error("Missing control " + id);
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
    auto felt = [&] {
        auto shared = t.frame();
        const auto color = std::get<DrawRect>(shared.commands.front()).color;
        shared.commands.erase(shared.commands.begin());
        require(color == t.feltColor() && shared == t.frame(app::Table::Felt::external),
                "Independent felt changed the board or HUD");
        return color;
    };
    auto green = felt();
    click(control("felt"));
    require(t.stopped && felt() != green && t.elapsed == 2, "Felt preview");
    click(control("felt"));
    require(felt() == green, "Restore green felt");
    click(control("resume"));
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
    click(control("restart"));
    require(!t.game.board().won() && !t.started, "New game failed");

    Board last;
    for (int id = 0; id < 51; ++id) last.piles[foundation + id / 13].push_back({id});
    last.piles[waste].push_back({51});
    auto finish = [&](int seconds) {
        t.game = Game(last);
        t.elapsed = seconds;
        t.sync();
        click(at(waste));
        click(at(foundation + 3));
        click(control("restart"));
    };
    int first = t.bestSeconds;
    finish(first + 10);
    require(t.wins == 2 && t.bestSeconds == first, "Slower win replaced best time");
    finish(first - 1);
    require(t.wins == 3 && t.bestSeconds == first - 1, "Faster win did not update best time");
}

void autoTest() {
    using namespace klondike;
    using app::Action;
    app::Table t;
    t.screen({800, 600});
    t.hud.restoreAppearance({true, true, true});
    auto center = [&](std::string_view id) {
        for (auto& node : t.hud.runtime.inspection().elements)
            if (node.id == id && node.geometry) {
                auto [o, s] = node.geometry->border_box;
                require(o.x >= 0 && o.x + s.width <= t.size.width, "Control outside viewport");
                return Point{o.x + s.width / 2, o.y + s.height / 2};
            }
        throw std::runtime_error("Missing play button");
    };
    auto click = [&](std::string_view id) {
        auto at = center(id);
        t.point(PointerDown{mouse, at});
        t.point(PointerUp{mouse, at});
    };
    auto label = [&] { return app::take(t.hud.runtime.semantic("autoplay")).name; };
    auto initial = solvable();
    t.game = Game(initial);
    t.sync();
    click("hint");
    Game expected(initial);
    require(t.hint && expected.move(t.hint->from, t.hint->to), "Missing playable preview");
    click("step");
    t.advance(2);
    require(!t.hint && t.started && t.game.board() == expected.board(), "Step must play only the preview");
    click("undo");
    require(t.game.board() == initial, "Step undo");
    click("autoplay");
    t.advance(.3);
    require(label() == "Stop" && t.game.board() == expected.board(), "Auto first move");
    auto stop = center("autoplay");
    t.point(PointerDown{mouse, stop});
    t.advance(2);
    t.point(PointerUp{mouse, stop});
    t.advance(2);
    require(label() == "Auto" && t.game.board() == expected.board(), "Held Stop advanced play");
    click("autoplay");
    t.key(Key::right);
    t.advance(1);
    t.act(Action::undo);
    require(t.game.board() == expected.board(), "Navigation must interrupt Auto");
    t.act(Action::autoplay);
    t.point(PointerDown{mouse, t.area(stock).origin});
    require(label() == "Auto", "Board takeover");
    t.point(PointerCancel{mouse});
    t.act(Action::autoplay);
    t.key(Key::escape);
    t.act(Action::step);
    t.key(Key::escape);
    require(label() == "Auto", "Pause must stop Auto");

    Board stuck;
    stuck.piles[stock] = {{7}, {5}};
    t.game = Game(stuck);
    t.act(Action::autoplay);
    t.advance(3);
    t.advance(3);
    require(label() == "Auto" && !t.game.board().count(stock) && t.game.recommendation().to < 0, "Stock loop");
    require(app::take(t.hud.runtime.semantic("feedback")).name == "No hint available", "Missing stop reason");
    // Finish the known deal from the point where only the stock remains.
    t.game = Game(initial);
    for (int p = tableau; p < end; ++p)
        while (t.game.board().count(p)) {
            int suit = t.game.board().piles[p].back().suit();
            require(t.game.move({p, t.game.board().count(p) - 1}, foundation + suit), "Endgame setup");
        }
    t.setMotion(Motion::reduced);
    t.act(Action::autoplay);
    for (int i = 0; i < 300 && label() == "Stop"; ++i) t.advance(.6);
    require(t.game.board().won() && t.wins == 1 && label() == "Auto", "Auto victory");
}

void hintTest() {
    using namespace klondike;
    app::Table t;
    Board b;
    b.piles[tableau] = {{0}, {24}, {10}};
    b.hidden[tableau] = 1;
    b.piles[tableau + 1] = {{12}};
    t.game = Game(b);
    t.sync();
    Point button{};
    for (auto& node : t.hud.runtime.inspection().elements)
        if (node.id == "hint" && node.geometry) {
            auto [o, s] = node.geometry->border_box;
            button = {o.x + s.width / 2, o.y + s.height / 2};
        }
    t.point(PointerDown{mouse, button});
    t.point(PointerUp{mouse, button});
    require(t.hint && t.hint->from == Pick{tableau, 1} && t.hint->to == tableau + 1, "HUD hint");
    auto check = [&] {
        auto frame = t.frame();
        auto outlined = [&](Rect rect, Color color) {
            return std::any_of(frame.commands.begin(), frame.commands.end(), [&](const auto& cmd) {
                auto border = std::get_if<DrawBorder>(&cmd);
                return border && border->rect == rect && border->color == color;
            });
        };
        require(outlined(t.area(tableau, 1), {1, .72f, .21f, 1}) && outlined(t.area(tableau, 2), {1, .72f, .21f, 1}) &&
                    outlined(t.area(tableau + 1), {.52f, 1, .74f, 1}),
                "Hint lost alignment");
    };
    check();
    t.screen({1100, 760});
    check();
    t.screen({880, 608});
    check();
    require(!t.started && t.selected == Pick{} && t.game.board() == b && !t.game.undo(), "Hint changed play");
    t.act(app::Action::hint);
    require(!t.hint, "Hint toggle");
    app::Gamepad pad;
    XINPUT_GAMEPAD sample{};
    pad.update(t, sample, {});
    sample.wButtons = XINPUT_GAMEPAD_RIGHT_SHOULDER;
    pad.update(t, sample, std::chrono::milliseconds(10));
    check();
    t.key(Key::escape);
    t.act(app::Action::hint);
    require(!t.hint && t.stopped, "Hint during pause");
    t.key(Key::escape);
    t.act(app::Action::hint);
    t.key(Key::enter);
    require(!t.hint, "Hint after activation");
}

void cardMenuTest() {
    using namespace klondike;
    app::Table t;
    const auto initial = solvable();
    t.game = Game(initial);
    t.sync();
    auto box = [&](std::string_view id) {
        for (auto& node : t.hud.runtime.inspection().elements)
            if (node.id == id && node.geometry) return node.geometry->border_box;
        throw std::runtime_error("Missing " + std::string(id));
    };
    auto click = [&](Rect r) {
        Point at{r.origin.x + r.size.width / 2, r.origin.y + r.size.height / 2};
        t.point(PointerDown{mouse, at});
        t.point(PointerUp{mouse, at});
    };
    t.context(t.area(stock).origin);
    require(!t.hud.menuOpen(), "Stock has no card menu");
    t.context(t.area(tableau).origin);
    require(t.hud.runtime.focused() == "cardMenu-item-select", "Focus Select");
    for (Size size : {Size{800, 600}, Size{1100, 760}}) {
        t.screen(size);
        auto card = t.area(tableau);
        auto menu = box("cardMenu");
        require(std::abs(menu.origin.x - card.origin.x - card.size.width) < 1 &&
                    std::abs(menu.origin.y - card.origin.y) < 1,
                "Follow card on resize");
    }
    auto build = box("cardMenu-item-build");
    t.point(PointerDown{mouse, build.origin});
    t.advance(1.1);
    t.point(PointerCancel{mouse});
    require(t.hud.menuOpen() && t.game.board() == initial, "Cancel pending menu press");
    click(build);
    require(!t.hud.menuOpen() && t.started && t.game.board().placed() == 1, "Build ace");
    t.act(app::Action::undo);
    require(t.game.board() == initial, "Undo menu move");
    t.point(PointerDown{mouse, t.area(tableau).origin});
    t.context();
    require(t.boardPress && !t.hud.menuOpen(), "Board gesture retains ownership");
    t.point(PointerCancel{mouse});
    t.context(t.area(end - 1, 6).origin);
    t.act(app::Action::deal);
    require(t.hud.menuOpen() && t.game.board() == initial, "Block shortcuts while menu is open");
    auto menu = box("cardMenu");
    require(menu.origin.x + menu.size.width <= t.size.width && menu.origin.y > t.area(end - 1, 6).origin.y &&
                menu.origin.y + menu.size.height <= t.size.height &&
                !app::take(t.hud.runtime.semantic("cardMenu-item-build")).enabled,
            "Clamp and disable illegal move");
    t.key(Key::down);
    require(t.hud.runtime.focused() == "cardMenu-item-cancel", "Skip disabled move");
    t.key(Key::escape);
    require(!t.hud.menuOpen() && !t.stopped && t.focus == Pick{end - 1, 6}, "Dismiss to board");
    t.context();
    click(t.area(stock));
    require(!t.hud.menuOpen() && t.game.board() == initial && !t.boardPress, "Consume outside press");
    t.context();
    click(box("pause"));
    require(!t.hud.menuOpen() && !t.stopped, "Outside press cannot activate HUD");
    app::Gamepad pad;
    int tick = 0;
    auto sample = [&](WORD buttons) {
        XINPUT_GAMEPAD input{};
        input.wButtons = buttons;
        pad.update(t, input, std::chrono::milliseconds(++tick * 10));
    };
    sample(0);
    sample(XINPUT_GAMEPAD_LEFT_SHOULDER);
    require(t.hud.menuOpen(), "LB opens menu");
    sample(0);
    sample(XINPUT_GAMEPAD_B);
    require(!t.hud.menuOpen() && !t.stopped, "B dismisses menu");
    t.context();
    t.key(Key::enter);
    require(!t.hud.menuOpen() && t.selected == Pick{end - 1, 6}, "Select focused card");
}

int main() {
    try {
        profileTest();
        cardMenuTest();
        interactionTest();
        appearanceTest();
        noticeTest();
        benchmarkTest();
        hintTest();
        autoTest();
        navigationTest(false);
        navigationTest(true);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
