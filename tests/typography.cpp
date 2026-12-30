#include "ui/diagnostics.hpp"
#include "ui/hud.hpp"
#include <kumihimo/fonts/font_shaper.hpp>
#include <algorithm>
#include <filesystem>
#include <fstream>

namespace {
using namespace kumihimo;

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void load(FontShaper& text, FontId id, const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (file.tellg() <= 0) throw std::runtime_error("Cannot read " + path.string());
    std::vector<std::byte> bytes(static_cast<size_t>(file.tellg()));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(bytes.data()), bytes.size());
    require(file && text.set_face(id, std::move(bytes)).empty(), "Font registration failed");
}

float checkLayout(TextShaper& text, Size viewport, bool large = false) {
    app::Hud hud(viewport, &text);
    hud.records(12, 185);
    hud.guidance("Recycle the waste");
    if (large) {
        hud.update(625, 754, true, false);
        for (int i = 0; i < 3; ++i) hud.dispatch(Navigate{Direction::down}, CommandSource::keyboard);
        hud.dispatch(Activate{}, CommandSource::keyboard);
        require(hud.runtime.focused() == "scale", "Scale focus");
    }
    const TextStyle style{.size = large ? 20.f : 16.f};
    const auto stats = app::take(text.shape("Score  625      Time  12:34", style));
    constexpr auto record = "Wins  12      Best  03:05";
    const auto result = app::take(text.shape(record, style));
    for (int screen = 0; screen < 3; ++screen) {
        hud.update(625, 754, screen == 1, screen == 2);
        if (screen) require(hud.runtime.focused() == (screen == 1 ? "resume" : "restart"), "Dialog focus");
        bool foundStats = false;
        bool foundLabel = false;
        bool foundRecord = false;
        const auto label = screen == 0 ? "Recycle the waste" : screen == 1 ? "Paused" : "You won!";
        for (const auto& command : hud.runtime.frame().commands) {
            auto draw = std::get_if<DrawGlyphRun>(&command);
            if (!draw) continue;
            const auto& run = draw->run;
            for (const auto& glyph : run.glyphs) require(glyph.id != 0, "Missing HUD glyph");
            const auto [x, y] = draw->origin;
            const auto [width, height] = run.metrics.size;

            require(run.metrics.lines == 1, "Unexpected HUD wrapping");
            if (screen && run == result) {
                foundRecord = true;
                std::cout << label << " result lines=" << run.metrics.lines
                          << " natural width=" << result.metrics.size.width << '\n';
            }
            require(x >= 0 && y >= 0 && x + width <= viewport.width && y + height <= viewport.height,
                    "Offscreen HUD label");
            if (run.glyphs == app::take(text.shape(label, {.size = run.size})).glyphs) foundLabel = true;
            if (run == stats) {
                foundStats = true;
                if (!screen) std::cout << viewport.width << " stats x=" << x << " width=" << width << '\n';
            }
        }
        require(foundStats, "Score and time missing");
        require(!screen || foundRecord, "Missing result record");
        require(foundLabel, "Missing hint or dialog title");
    }
    return stats.metrics.size.width;
}

void checkLanguageChange(FontShaper& fonts, Size viewport, bool large) {
    app::Hud hud(viewport, &fonts);
    hud.restoreAppearance({.large = large});
    hud.update(625, 754, false, false);
    auto label = [&](const char* value) {
        for (const auto& command : hud.runtime.frame().commands) {
            auto draw = std::get_if<DrawGlyphRun>(&command);
            if (!draw) continue;
            const auto& run = draw->run;
            if (run.glyphs != app::take(fonts.shape(value, {.size = run.size})).glyphs) continue;
            for (auto glyph : run.glyphs) require(glyph.id != 0, "Missing localized glyph");
            require(run.metrics.lines == 1, "Wrapped translation");
            return Rect{draw->origin, run.metrics.size};
        }
        throw std::runtime_error("Missing translation: " + std::string(value));
    };
    auto bounds = [&](const char* id) {
        for (const auto& node : hud.runtime.inspection().elements)
            if (node.id == id && node.geometry) return node.geometry->border_box;
        throw std::runtime_error("Missing button geometry");
    };
    auto button = [&](const char* id, const char* name) {
        require(app::take(hud.runtime.semantic(id)).name == name, "Stale accessible name");
        auto [p, s] = label(name);
        auto box = bounds(id);
        require(p.x >= box.origin.x && p.x + s.width <= box.origin.x + box.size.width, "Label exceeds button");
        return box;
    };
    auto clickEdge = [&](Rect box) {
        Point at{box.origin.x + 2, box.origin.y + box.size.height / 2};
        constexpr PointerId mouse{1};
        hud.dispatch(PointerDown{mouse, at});
        hud.dispatch(PointerUp{mouse, at});
        require(hud.consume() == app::Action::pause, "Localized button missed pointer");
    };
    float englishWidth = 0;
    for (bool japanese : {false, true}) {
        const auto hint = japanese ? "捨て札を山札に戻す" : "Recycle the waste";
        hud.guidance(hint);
        auto pause = button("pause", japanese ? "一時停止" : "Pause");
        auto [p, s] = label(hint);
        auto deal = bounds("deal");
        require(p.x >= deal.origin.x + deal.size.width && p.x + s.width <= bounds("hint").origin.x,
                "Guidance overlaps controls");
        if (!japanese)
            englishWidth = pause.size.width;
        else
            require(pause.size.width != englishWidth, "Pause failed to resize");
        std::cout << (japanese ? "ja" : "en") << " pause=" << pause.size.width << " guidance=" << s.width << '\n';
        clickEdge(pause);
        hud.update(625, 754, true, false);
        require(hud.runtime.focused() == "resume", "Initial focus");
        button("resume", japanese ? "再開" : "Resume");
        hud.pauseLabels(japanese ? "Pause" : "一時停止", japanese ? "Resume" : "再開");
        require(hud.runtime.focused() == "resume", "Lost focus after translation");
        clickEdge(button("resume", japanese ? "Resume" : "再開"));
        hud.update(625, 754, false, false);
    }
}
}

int main(int argc, char** argv) try {
    require(argc == 2, "Expected Kumihimo font fixture directory");
    const std::filesystem::path dir(argv[1]);
    PlaceholderTextShaper placeholder;
    FontShaper fonts;
    load(fonts, {0}, dir / "NotoSans-Regular.ttf");
    load(fonts, {1}, dir / "NotoSansJP-Regular.otf");
    constexpr auto sample = "A\xe3\x82\xb9"; // A and U+30B9
    auto missing = fonts.shape(sample, {});
    require(missing && missing.diagnostics.size() == 1 && missing.diagnostics.front().code == "missing_glyph" &&
                missing.value->glyphs.at(1).id == 0,
            "Expected missing Katakana without fallback");
    require(fonts.set_fallback({0}, {{1}}).empty(), "Fallback registration");
    auto mixed = fonts.shape(sample, {});
    require(mixed && mixed.diagnostics.empty() && mixed.value->glyphs.at(0).font == FontId{0} &&
                mixed.value->glyphs.at(1).font == FontId{1} && mixed.value->glyphs.at(1).id != 0,
            "Wrong fallback face");
    for (const auto& glyph : mixed.value->glyphs) {
        auto bitmap = app::take(fonts.rasterize({glyph.font, glyph.id}));
        require(std::any_of(bitmap.coverage.begin(), bitmap.coverage.end(), [](auto c) { return c != 0; }),
                "Empty glyph bitmap");
    }
    require(app::take(placeholder.shape("fi", {})).glyphs.size() == 2 &&
                app::take(fonts.shape("fi", {})).glyphs.size() == 1,
            "Expected fi ligature");
    for (Size size : {Size{800, 600}, Size{880, 608}, Size{960, 640}, Size{1100, 760}}) {
        std::cout << "Placeholder ";
        const float fixedWidth = checkLayout(placeholder, size);
        std::cout << "Noto Sans ";
        require(checkLayout(fonts, size) != fixedWidth, "Expected different score widths");
        checkLayout(placeholder, size, true);
        checkLayout(fonts, size, true);
        for (bool large : {false, true}) checkLanguageChange(fonts, size, large);
    }
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
