#pragma once
#include <kumihimo/ui/runtime.hpp>

namespace app {
enum class Action { none, deal, undo, pause, hint };

struct Hud {
    explicit Hud(kumihimo::Size viewport);
    void guidance(std::string message);
    void update(int score, int seconds, bool stopped, bool finished);
    bool dispatch(decltype(kumihimo::InputEvent::data) data,
                  kumihimo::CommandSource source = kumihimo::CommandSource::pointer);
    Action consume();

    kumihimo::PlaceholderTextShaper text;
    kumihimo::authoring::Runtime runtime;

private:
    void bindAction(std::string id, std::string label, Action action);
    kumihimo::Signal<std::string> stats = runtime.state("stats", std::string{});
    kumihimo::Signal<std::string> mode = runtime.state("mode", std::string{"DRAW 1"});
    kumihimo::Signal<bool> paused = runtime.state("paused", false);
    kumihimo::Signal<bool> won = runtime.state("won", false);
    Action pending = Action::none;
    long long events = 0;
};
}
