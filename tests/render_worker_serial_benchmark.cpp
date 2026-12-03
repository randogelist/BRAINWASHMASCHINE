// WORKFLOW[WF08] Isolated scheduling-overhead benchmark, not a frame-rate claim.
// Compile this same source against baseline and changed src include directories.
// Example: g++ -std=c++17 -O2 -pthread -I src tests/render_worker_serial_benchmark.cpp -o serial_benchmark
#include "render_workers.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <iomanip>
#include <iostream>

int main(int argc, char** argv) {
    constexpr unsigned iterations = 20000;
    constexpr unsigned repetitions = 7;
    bool good = true;
    for (unsigned warmWorkers : {1u, 8u}) {
        renderworkers::Pool pool;
        std::atomic<unsigned> calls{0};
        auto work = [&] { calls.fetch_add(1, std::memory_order_relaxed); };
        pool.run(warmWorkers, work);
        const auto actualWarmWorkers = pool.lastWorkerCount();
        std::array<double, repetitions> timings{};
        for (unsigned trial = 0; trial < repetitions; ++trial) {
            const auto before = calls.load();
            const auto start = std::chrono::steady_clock::now();
            for (unsigned i = 0; i < iterations; ++i) pool.run(1, work);
            const auto elapsed = std::chrono::steady_clock::now() - start;
            timings[trial] = std::chrono::duration<double, std::nano>(elapsed).count() / iterations;
            good = good && calls.load() - before == iterations && pool.lastWorkerCount() == 1;
        }
        std::sort(timings.begin(), timings.end());
        std::cout << "LABEL=" << (argc > 1 ? argv[1] : "current")
                  << " WARM_WORKERS=" << actualWarmWorkers
                  << " ITERATIONS=" << iterations << " REPETITIONS=" << repetitions
                  << " MEDIAN_NS_PER_RUN=" << std::fixed << std::setprecision(2)
                  << timings[repetitions / 2] << '\n';
    }
    std::cout << "SERIAL_BENCHMARK_INVARIANTS=" << (good ? "PASS" : "FAIL") << '\n';
    return good ? 0 : 1;
}
