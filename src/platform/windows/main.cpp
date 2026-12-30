// Adapted from animu-sphere/kumihimo examples/game-ui/window/main.cpp
// (Apache-2.0). Modified for Klondike input, static sprite atlas, HUD, timing
// and GPU capture.
#include "application.hpp"
#include "storage/profile.hpp"
#include <iostream>
using namespace app;
namespace fs = std::filesystem;
namespace {
Options parseOptions(int argc, char** argv) {
    Options options;
    const std::string_view mode = argc > 1 ? argv[1] : "";
    options.profiling = mode == "--benchmark" || mode == "--benchmark-long";
    if (mode == "--benchmark-long") options.benchmarkFrames = benchmark::longFrames;
    options.screenshots = mode == "--screenshots";
    options.independent = mode == "--smoke-independent";
    options.smoke = options.screenshots || options.independent || mode == "--smoke";
    if (options.profiling) {
        for (int i = 2; i < argc; ++i) {
            const std::string_view option = argv[i];
            if (option == "--1080p")
                options.replaySize = {1920, 1080};
            else if (option == "--independent")
                options.independent = true;
            else if (option == "--trace")
                options.trace = true;
            else
                throw std::runtime_error("Expected --1080p, --independent or --trace");
        }
    }
    return options;
}
void play(const Options& options) {
    App app(options);
    const auto path = options.scripted() ? fs::path{} : profilePath();
    const auto initial = loadProfile(path);
    if (!options.scripted()) initial.restore(app.game);
    app.run();
    require(app.failure.empty(), app.failure);
    if (!options.scripted()) {
        auto current = Profile::from(app.game);
        if (current != initial && !saveProfile(path, current)) std::cerr << "Could not save settings and records.\n";
    }
}

}
int main(int argc, char** argv) {
    try {
        play(parseOptions(argc, argv));
        // Include validation messages emitted when the renderer shuts down.
        return WindowsRenderer::validationFailed() ? 1 : 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }
}
