#pragma once
#include "gpu_cache_plan.hpp"
#include <cmath>
#include <cstddef>

// A circular pre-render holds one phase per slot; the duplicated 2*pi endpoint
// is intentionally absent. These helpers select the nearest periodic slot.
namespace audio_circle_cache {
constexpr double tau=6.2831853071795864769252867665590057683943387987502;
// The CPU pixel cache has its own independent 128-frame cap. GPU cache
// phase indexing must cover all slots admitted by the GPU memory planner.
constexpr std::size_t maxFrames=gpu_cache_plan::kMaxFrames;
inline bool validCount(std::size_t n) { return n>=2 && n<=maxFrames; }
inline double phaseAt(std::size_t index,std::size_t n) {
    if(!validCount(n))return 0.;
    return tau*double(index%n)/double(n);
}
inline std::size_t nearestIndex(double phase,std::size_t n) {
    if(!validCount(n)||!std::isfinite(phase))return 0;
    double wrapped=std::fmod(phase,tau);
    if(wrapped<0.)wrapped+=tau;
    const auto rounded=static_cast<std::size_t>(std::floor(wrapped*double(n)/tau+.5));
    return rounded%n;
}
}
