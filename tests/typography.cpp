#include "ui/diagnostics.hpp"
#include "ui/hud.hpp"
#include <kumihimo/fonts/font_shaper.hpp>
#include <algorithm>
#include <cmath>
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

float checkLayout(TextShaper& text, Size viewport) {
    app::Hud hud(viewport, &text);
    hud.sessionResult(12, 185);
    hud.guidance("Recycle the waste");
    const auto stats = app::take(text.shape("Score  625      Time  12:34", {.size = 16}));
    constexpr auto record = "Session wins  12      Best  03:05";
    const auto session = app::take(text.shape(record, {}));
    for (int screen = 0; screen < 3; ++screen) {
        hud.update(625, 754, screen == 1, screen == 2);
        if (screen) require(hud.runtime.focused() == (screen == 1 ? "resume" : "restart"), "Dialog focus");
        bool foundStats = false;
        bool foundLabel = false;
        bool foundSession = false;
        const auto label = screen == 0 ? "Recycle the waste" : screen == 1 ? "Paused" : "You won!";
        for (const auto& command : hud.runtime.frame().commands) {
            auto draw = std::get_if<DrawGlyphRun>(&command);
            if (!draw) continue;
            const auto& run = draw->run;
            for (const auto& glyph : run.glyphs) require(glyph.id != 0, "Missing HUD glyph");
            const auto [x, y] = draw->origin;
            const auto [width, height] = run.metrics.size;

            // A fractional width can lose one float step inside the auto-sized dialog.
            if (screen && std::ranges::equal(run.glyphs, session.glyphs, [](const Glyph& a, const Glyph& b) {
                    return a.id == b.id && a.font == b.font && a.cluster == b.cluster;
                })) {
                foundSession = true;
                if (run.metrics.lines != 1) {
                    const auto limit = std::nextafter(session.metrics.size.width, 0.f);
                    const auto wrapped = app::take(text.shape(record, {}, {.max_width = limit}));
                    require(run.metrics.lines == 2 && run == wrapped, "Unexpected session wrapping");
                }
                std::cout << label << " session lines=" << run.metrics.lines
                          << " natural width=" << session.metrics.size.width << '\n';
            } else {
                require(run.metrics.lines == 1, "Unexpected HUD wrapping");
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
        require(!screen || foundSession, "Missing session record");
        require(foundLabel, "Missing hint or dialog title");
    }
    return stats.metrics.size.width;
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
    for (Size size : {Size{880, 608}, Size{960, 640}, Size{1100, 760}}) {
        std::cout << "Placeholder ";
        const float fixedWidth = checkLayout(placeholder, size);
        std::cout << "Noto Sans ";
        require(checkLayout(fonts, size) != fixedWidth, "Expected different score widths");
    }
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
