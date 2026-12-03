#pragma once
#include "render_workers.hpp"
#include <array>
#include <atomic>
#include <ostream>
#include <stdexcept>
#include <thread>

namespace render_worker_tests {
inline bool run(std::ostream& out) {
    renderworkers::Pool pool;
    bool good = true;
    int cases = 0;
    for (unsigned requested : {1u, 4u, 2u, 6u, 1u, 3u}) {
        std::array<std::atomic<int>, 257> visits{};
        for (auto& visit : visits) visit.store(0);
        std::atomic<unsigned> next{0};
        pool.run(requested, [&] {
            for (unsigned index; (index = next.fetch_add(1)) < visits.size();)
                visits[index].fetch_add(1);
        });
        for (auto& visit : visits) good = good && visit.load() == 1;
        ++cases;
    }
    // A failing task must still join its helpers and permit a later frame.
    bool caught = false;
    try { pool.run(3, [] { throw std::runtime_error("worker fixture"); }); }
    catch (const std::runtime_error&) { caught = true; }
    good = good && caught;
    ++cases;
    std::atomic<int> completed{0};
    pool.run(2, [&] { completed.fetch_add(1); });
    good = good && completed.load() >= 1 && completed.load() <= 2;
    ++cases;

    // WORKFLOW[WF08] Exercise serial stages after helpers exist, including
    // clamping, exception recovery and two owners sharing the same pool.
    int serialCalls = 0;
    pool.run(0, [&] { ++serialCalls; });
    good = good && serialCalls == 1 && pool.lastWorkerCount() == 1;
    ++cases;
    struct SerialFailure { int code; };
    caught = false;
    try { pool.run(1, [] { throw SerialFailure{37}; }); }
    catch (const SerialFailure& failure) { caught = failure.code == 37; }
    good = good && caught && pool.lastWorkerCount() == 1;
    ++cases;
    pool.run(1, [&] { ++serialCalls; });
    good = good && serialCalls == 2;
    ++cases;

    std::atomic<bool> start{false};
    std::atomic<unsigned> inside{0}, overlaps{0}, ownerCalls{0};
    auto owner = [&] {
        while (!start.load()) std::this_thread::yield();
        for (unsigned i = 0; i < 64; ++i) {
            pool.run(1, [&] {
                if (inside.fetch_add(1) != 0) overlaps.fetch_add(1);
                for (unsigned pause = 0; pause < 8; ++pause) std::this_thread::yield();
                ownerCalls.fetch_add(1);
                inside.fetch_sub(1);
            });
        }
    };
    std::thread otherOwner(owner);
    start.store(true);
    owner();
    otherOwner.join();
    good = good && ownerCalls.load() == 128 && overlaps.load() == 0 && inside.load() == 0;
    ++cases;
    completed.store(0);
    pool.run(3, [&] { completed.fetch_add(1); });
    good = good && completed.load() >= 1 && completed.load() <= 3;
    ++cases;
    out << "RENDER_WORKER_CASES=" << cases << '\n'
        << "RENDER_WORKERS=" << (good ? "PASS" : "FAIL") << '\n';
    return good;
}
} // namespace render_worker_tests
