#include "ui/hud.hpp"
#include "platform/assets.hpp"
#include "ui/diagnostics.hpp"
#include <kumihimo/style/widget_tokens.hpp>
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
    bindAction("game.step", "Step", Action::step);
    bindAction("game.autoplay", "Auto", Action::autoplay);
    bindAction("game.pause", "Pause", Action::pause);
    take(runtime.command(std::move(ui::Command("window.fullscreen", "Toggle fullscreen").run([this](ui::Change&) {
        fullscreenRequested = true;
    }))));
    // Only the table can hit-test sprites. Ignore automatic open requests from the screen anchor.
    bindAction("card.open", "Card actions", Action::none);
    bindAction("card.select", "Select", Action::selectCard);
    bindAction("card.build", "Move to foundation", Action::toFoundation);
    bindAction("card.close", "Cancel", Action::dismiss);
    auto view = take(ui::Runtime::load_view(readSource("hud.kumihimo"), "hud.kumihimo",
                                            [](std::string_view file) -> std::optional<std::string> {
                                                if (file != "hud.style.kumihimo") return std::nullopt;
                                                return readSource(file);
                                            }));
    nightTheme = take(view.theme("Night"));
    take(runtime.bind_external_textures({{"emblem", emblem, {emblemSize, emblemSize}}}));
    take(runtime.mount(view));
}

void Hud::bindAction(std::string id, std::string label, Action action) {
    take(runtime.command(std::move(ui::Command(id, label).run([this, action](ui::Change&) { pending = action; }))));
}

void Hud::cardMenu(Point at, bool canBuild) {
    take(runtime.update([&](ui::Change& c) {
        c.set(anchor, at);
        c.set(blocked, !canBuild);
        c.set(menu, true);
    }));
}

void Hud::closeMenu() {
    if (menuOpen()) take(runtime.update([&](ui::Change& c) { c.set(menu, false); }));
}

void Hud::pauseLabels(std::string pause, std::string resume) {
    take(runtime.update([&](ui::Change& c) {
        c.set(pauseLabel, std::move(pause));
        c.set(resumeLabel, std::move(resume));
    }));
}

void Hud::setFullscreen(bool enabled) {
    take(runtime.update(
        [&](ui::Change& c) { c.set(fullscreenLabel, std::string{enabled ? "Exit fullscreen" : "Enter fullscreen"}); }));
}

bool Hud::consumeFullscreenRequest() { return std::exchange(fullscreenRequested, false); }

void Hud::guidance(std::string message) {
    clearNotice();
    take(runtime.update([&](ui::Change& c) { c.set(mode, std::move(message)); }));
}

void Hud::notify(std::string message) {
    take(runtime.update([&](ui::Change& c) { c.set(notice, std::move(message)); }));
    noticeUntil = runtime.time() + ui::toast_seconds;
}

void Hud::clearNotice() {
    if (notice.read().empty()) return;
    take(runtime.update([&](ui::Change& c) { c.set(notice, std::string{}); }));
}

void Hud::advance(double delta) {
    take(runtime.advance(runtime.time() + delta));
    if (runtime.time() >= noticeUntil) clearNotice();
}

void Hud::records(int wins, int bestSeconds) {
    char label[96];
    std::snprintf(label, sizeof label, "Wins  %d      Best  %02d:%02d", wins, bestSeconds / 60, bestSeconds % 60);
    take(runtime.update(
        [&](ui::Change& c) { c.set(record, wins ? std::string(label) : std::string{"Wins  0      Best  --:--"}); }));
}

void Hud::update(int score, int seconds, bool stopped, bool finished, bool automatic) {
    char label[96];
    std::snprintf(label, sizeof label, "Score  %d      Time  %02d:%02d", score, seconds / 60, seconds % 60);
    take(runtime.update([&](ui::Change& c) {
        c.set(autoLabel, std::string{automatic ? "Stop" : "Auto"});
        c.set(stats, std::string(label));
        c.set(paused, stopped);
        c.set(won, finished);
    }));
}

static void enlarge(Theme& theme) {
    theme.variables.push_back({"title_size", ThemeValue{28.f}});
    theme.variables.push_back({"body_size", ThemeValue{20.f}});
    theme.variables.push_back({"button_inset", ThemeValue{Edges{12, 22, 12, 22}}});
    set_token(theme, WidgetToken::control_height, ThemeValue{44.f});
    for (auto& variable : theme.variables) {
        if (variable.name == font_role_size_variable(FontRole::ui)) variable.value = ThemeValue{18.f};
        if (variable.name == font_role_size_variable(FontRole::heading)) variable.value = ThemeValue{23.f};
    }
}

Theme Hud::themeFor(Appearance settings) const {
    auto theme = settings.night ? nightTheme : default_theme();
    if (settings.large) enlarge(theme);
    return theme;
}

void Hud::restoreAppearance(Appearance settings) {
    take(runtime.update([&](ui::Change& c) {
        c.set(blueFelt, settings.blue);
        c.set(night, settings.night);
        c.set(large, settings.large);
        c.theme(themeFor(settings));
    }));
}

bool Hud::dispatch(decltype(InputEvent::data) data, CommandSource source) {
    const bool wasNight = night.read(), wasLarge = large.read();
    const bool claimed = take(runtime.dispatch(InputEvent{std::chrono::microseconds{++events}, data}, source)).claimed;
    if (night.read() != wasNight || large.read() != wasLarge) {
        take(runtime.update([&](ui::Change& c) { c.theme(themeFor(appearance())); }));
    }
    return claimed;
}

Action Hud::consume() { return std::exchange(pending, Action::none); }
}
