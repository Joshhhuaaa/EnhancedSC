#pragma once
#include <chrono>
#include "logging.hpp"

template <typename Func>
void Initialize(const char* name, Func&& func)
{
    using namespace std::chrono;

    spdlog::info("---- {}", name);
    auto start = steady_clock::now();

    std::forward<Func>(func)();

    auto duration = duration_cast<milliseconds>(steady_clock::now() - start).count();
    if (duration > 0)
        spdlog::info("---- {} took {} ms", name, duration);
}

#define INITIALIZE(expr) Initialize(#expr, [&] { expr; })
#define INITIALIZEDLL(expr) Initialize(#expr, [&] { expr; })
