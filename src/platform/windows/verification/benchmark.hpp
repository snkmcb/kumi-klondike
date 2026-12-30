#pragma once
#include "presentation/table.hpp"
#include <algorithm>
#include <numeric>
#include <ostream>
#include <vector>

namespace app::benchmark {
constexpr unsigned seed = 42;
constexpr unsigned cycle = 30;
constexpr unsigned frames = cycle * 6;
constexpr unsigned longFrames = cycle * 121;

struct Recording {
    double prepare, upload, draw, submit;
};

inline void writeTrace(std::ostream& out, const std::vector<double>& table, const std::vector<double>& record,
                       const std::vector<double>& gpu, const std::vector<Recording>& details) {
    out << "frame,phase,table_ms,record_and_submit_ms,prepare_ms,upload_ms,draw_ms,submit_ms,gpu_ms\n";
    for (size_t i = 0; i < details.size(); ++i) {
        const auto& cpu = details[i];
        out << i + cycle << ',' << i % cycle << ',' << table.at(i) << ',' << record.at(i) << ',' << cpu.prepare << ','
            << cpu.upload << ',' << cpu.draw << ',' << cpu.submit << ',' << gpu.at(i) << '\n';
    }
}

struct Summary {
    double mean, p95, peak;
};

// Sort only after the last measured frame. Nearest rank rounds 95% up.
inline Summary summarize(std::vector<double>& samples) {
    std::ranges::sort(samples);
    const auto rank = samples.size() - samples.size() / 20;
    const double p95 = samples.at(rank - 1);
    return {std::accumulate(samples.begin(), samples.end(), 0.0) / samples.size(), p95, samples.back()};
}

inline void prepare(Table& table) {
    table.game = klondike::Game(klondike::deal(seed));
    table.focus = {klondike::stock, 0};
    table.setMotion(kumihimo::Motion::full);
    table.sync();
}

// Frame numbers are the input timestamps. Each cycle returns to the same stock.
inline void advance(Table& table, unsigned frame) {
    using kumihimo::Key;
    switch (frame % cycle) {
        case 0:
            table.key(Key::enter);
            break;
        case 12:
            table.act(Action::hint);
            break;
        case 16:
            table.key(Key::escape);
            break;
        case 24:
            table.key(Key::enter);
            break;
        case 27:
            table.act(Action::undo);
            break;
    }
    table.advance(1.0 / 60);
}
}
