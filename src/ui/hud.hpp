#pragma once
#include <kumihimo/ui/runtime.hpp>

namespace app {
enum class Action { none, deal, undo, pause, hint, step, autoplay, selectCard, toFoundation, dismiss };

struct Appearance {
    bool blue = false, night = false, large = false;
    bool operator==(const Appearance&) const = default;
};

struct Hud {
    static constexpr kumihimo::ImageHandle emblem{65};
    static constexpr unsigned emblemSize = 32;
    // A supplied shaper must outlive the HUD.
    explicit Hud(kumihimo::Size viewport, kumihimo::TextShaper* shaper = nullptr);
    void guidance(std::string message);
    void pauseLabels(std::string pause, std::string resume);
    void setFullscreen(bool enabled);
    bool consumeFullscreenRequest();
    void notify(std::string message);
    void clearNotice();
    void advance(double delta);
    Appearance appearance() const { return {blueFelt.read(), night.read(), large.read()}; }
    void restoreAppearance(Appearance settings);
    void records(int wins, int bestSeconds);
    bool midnight() const { return blueFelt.read(); }
    void update(int score, int seconds, bool stopped, bool finished, bool automatic = false);
    bool dispatch(decltype(kumihimo::InputEvent::data) data,
                  kumihimo::CommandSource source = kumihimo::CommandSource::pointer);
    bool menuOpen() const { return menu.read(); }
    void cardMenu(kumihimo::Point at, bool canBuild);
    void closeMenu();
    Action consume();

    kumihimo::PlaceholderTextShaper placeholder;
    kumihimo::authoring::Runtime runtime;

private:
    kumihimo::Theme themeFor(Appearance settings) const;
    void bindAction(std::string id, std::string label, Action action);
    kumihimo::Signal<std::string> stats = runtime.state("stats", std::string{});
    kumihimo::Signal<std::string> pauseLabel = runtime.state("pause_label", std::string{"Pause"});
    kumihimo::Signal<std::string> resumeLabel = runtime.state("resume_label", std::string{"Resume"});
    kumihimo::Signal<std::string> fullscreenLabel = runtime.state("fullscreen_label", std::string{"Enter fullscreen"});
    bool fullscreenRequested = false;
    kumihimo::Signal<std::string> autoLabel = runtime.state("auto_label", std::string{"Auto"});
    kumihimo::Signal<std::string> mode = runtime.state("mode", std::string{"DRAW 1"});
    kumihimo::Signal<std::string> notice = runtime.state("notice", std::string{});
    double noticeUntil = 0;
    kumihimo::Signal<bool> paused = runtime.state("paused", false);
    kumihimo::Signal<bool> won = runtime.state("won", false);
    kumihimo::Signal<bool> blueFelt = runtime.state("blue_felt", false);
    kumihimo::Signal<bool> night = runtime.state("night", false);
    kumihimo::Signal<bool> large = runtime.state("large", false);
    kumihimo::Theme nightTheme;
    kumihimo::Signal<std::string> record = runtime.state("record", std::string{"Wins  0      Best  --:--"});
    kumihimo::Signal<bool> menu = runtime.state("card_open", false);
    kumihimo::Signal<bool> blocked = runtime.state("foundation_blocked", true);
    kumihimo::Signal<kumihimo::Point> anchor = runtime.state("card_at", kumihimo::Point{});
    Action pending = Action::none;
    long long events = 0;
};
}
