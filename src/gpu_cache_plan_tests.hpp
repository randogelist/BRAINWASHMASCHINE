#pragma once
#include "gpu_cache_plan.hpp"
#include <ostream>

namespace gpu_cache_plan_tests {
inline bool run(std::ostream& out) {
    using namespace gpu_cache_plan;
    bool pass = true; int checks = 0;
    auto ck = [&](bool ok, const char* name) {
        ++checks; if (!ok) { pass = false; out << "GPU_CACHE_PLAN_FAIL=" << name << '\n'; }
    };
    Settings s;
    ck(s.budgetBytes == kHardBytes && s.desiredFrames == kMaxFrames, "DEFAULTS_AUTO_12GB");
    auto p = plan(1920, 1080, s, 16000000000ull);
    ck(p.valid() && p.frames > 1440 / 2 && p.frames == p.effectiveBudget / p.bytesPerFrame,
       "AUTO_FILLS_AVAILABLE_BUDGET");
    ck(p.totalBytes == p.bytesPerFrame*p.frames && p.totalBytes <= p.effectiveBudget, "ACCOUNTING");
    ck(p.bytesPerFrame >= 1920ull*1080ull*4ull && p.bytesPerFrame % 65536 == 0, "ALIGNMENT");
    const auto automatic = p.frames;
    s.desiredFrames = 100;
    p = plan(1920, 1080, s, 16000000000ull);
    ck(p.valid() && p.frames == 100 && p.frames < automatic, "EXPLICIT_FRAME_CAP");
    s.desiredFrames = kMaxFrames;
    p = plan(640, 360, s, 16000000000ull);
    ck(p.valid() && p.frames > 8192 && p.frames == p.effectiveBudget / p.bytesPerFrame,
       "SMALL_CANVAS_EXCEEDS_OLD_LIMIT");
    s.budgetBytes = std::numeric_limits<std::uint64_t>::max(); s.desiredFrames = std::numeric_limits<std::size_t>::max();
    p = plan(64, 64, s, 100000000000ull);
    ck(p.valid() && p.frames == kMaxFrames && p.effectiveBudget == kHardBytes-kHardBytes/10-2*p.bytesPerFrame, "HARD_CAPS");
    ck(p.totalBytes+2*p.bytesPerFrame+kHardBytes/10<=kHardBytes, "CONFIGURED_RESERVE");
    ck(plan(16385, 1, s, 100000000000ull).frames == 0, "DIMENSION_LIMIT");
    ck(plan(-1, 1, s, 100000000000ull).frames == 0, "NEGATIVE_DIMENSION");
    ck(plan(0, 1, s, 100000000000ull).frames == 0, "ZERO_DIMENSION");
    ck(plan(64, 64, s, 0).frames == 0, "ZERO_ADAPTER_BUDGET");
    ck(plan(64, 64, s).effectiveBudget == kUnknownAllowance-2*65536ull, "UNKNOWN_ADAPTER_BUDGET");
    ck(plan(64, 64, s, 400000000ull).effectiveBudget == 300000000ull-2*65536ull, "ADAPTER_HEADROOM");
    ck(!plan(1920,1080,s,16000000ull).valid(), "ADAPTER_OVERHEAD_NEEDS_TWO_FRAMES");
    s.budgetBytes = 0;
    ck(!plan(64, 64, s, 1000000000ull).valid(), "DISABLED");
    s.budgetBytes = 65536;
    ck(!plan(64, 64, s, 1000000000ull).valid(), "REQUIRE_TWO_FRAMES");
    s.budgetBytes = kHardBytes; s.desiredFrames = 2;
    ck(plan(16384, 16384, s, 100000000000ull).valid(), "LARGE_DIMS");
    s.desiredFrames = 1;
    ck(!plan(64, 64, s, 100000000000ull).valid(), "FRAME_MINIMUM");
    out << "GPU_CACHE_PLAN_TEST=" << (pass ? "PASS" : "FAIL") << " CHECKS=" << checks << '\n';
    return pass;
}
}
