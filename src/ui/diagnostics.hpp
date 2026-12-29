#pragma once
#include <kumihimo/ui/runtime.hpp>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace app {
inline void print(const std::vector<kumihimo::Diagnostic>& diagnostics) {
    for (const auto& d : diagnostics) std::cerr << d.code << " at '" << d.path << "': " << d.message << '\n';
}
template<class T> T take(kumihimo::Result<T> result) {
    if (!result) {
        print(result.diagnostics);
        throw std::runtime_error("Kumihimo failed");
    }
    return std::move(*result.value);
}
}
