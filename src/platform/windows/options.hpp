#pragma once
#include "verification/benchmark.hpp"
#include <stdexcept>
namespace app {
inline void require(bool ok, std::string message) {
    if (!ok) throw std::runtime_error(message);
}

struct Options {
    bool smoke = false;
    bool independent = false;
    bool screenshots = false;
    bool profiling = false;
    bool scripted() const { return smoke || profiling; }
    unsigned benchmarkFrames = benchmark::frames;
    kumihimo::Size replaySize{960, 640};
    bool trace = false;
};
}
