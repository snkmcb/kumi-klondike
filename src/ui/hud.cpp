#include "ui/hud.hpp"
#include "platform/assets.hpp"
#include "ui/diagnostics.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace app {
using namespace kumihimo;
namespace ui = kumihimo::authoring;

static std::string readSource(std::string_view file) {
    const auto path = executableDirectory() / "ui" / file;
    std::ifstream source(path, std::ios::binary);
    if (!source) throw std::runtime_error("Cannot open " + path.string());
    return {std::istreambuf_iterator<char>(source), {}};
}

Hud::Hud(Size viewport, TextShaper* shaper) : runtime({.viewport = viewport, .text = shaper ? shaper : &placeholder}) {
    bindAction("game.new", "New Game", Action::deal);
    bindAction("game.undo", "Undo", Action::undo);
    bindAction("game.hint", "Hint", Action::hint);
    bindAction("game.pause", "Pause", Action::pause);
    auto view = take(ui::Runtime::load_view(readSource("hud.kumihimo"), "hud.kumihimo",
                                            [](std::string_view file) -> std::optional<std::string> {
                                                if (file != "hud.style.kumihimo") return std::nullopt;
                                                return readSource(file);
                                            }));
    take(runtime.mount(view));
}

void Hud::bindAction(std::string id, std::string label, Action action) {
    take(runtime.command(std::move(ui::Command(id, label).run([this, action](ui::Change&) { pending = action; }))));
}

void Hud::guidance(std::string message) {
    take(runtime.update([&](ui::Change& c) { c.set(mode, std::move(message)); }));
}

void Hud::sessionResult(int wins, int bestSeconds) {
    char label[96];
    std::snprintf(label, sizeof label, "Session wins  %d      Best  %02d:%02d", wins, bestSeconds / 60,
                  bestSeconds % 60);
    take(runtime.update([&](ui::Change& c) { c.set(session, std::string(label)); }));
}

void Hud::update(int score, int seconds, bool stopped, bool finished) {
    char label[96];
    std::snprintf(label, sizeof label, "Score  %d      Time  %02d:%02d", score, seconds / 60, seconds % 60);
    take(runtime.update([&](ui::Change& c) {
        c.set(stats, std::string(label));
        c.set(paused, stopped);
        c.set(won, finished);
    }));
}

bool Hud::dispatch(decltype(InputEvent::data) data, CommandSource source) {
    return take(runtime.dispatch(InputEvent{std::chrono::microseconds{++events}, data}, source)).claimed;
}

Action Hud::consume() { return std::exchange(pending, Action::none); }
}
