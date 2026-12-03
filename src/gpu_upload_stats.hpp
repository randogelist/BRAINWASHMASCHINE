#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

// CPU-observed D3D texture creation/upload call duration. This is not a GPU
// completion timestamp, a measurement of VRAM residency or a DMA overlap test.
namespace gpu_upload_stats {
struct Stats {
    std::uint64_t frames = 0;
    std::uint64_t bytes = 0;
    double cpu_seconds = 0.;
    void clear() { frames = 0; bytes = 0; cpu_seconds = 0.; }
    void record(std::uint64_t n, double seconds) {
        if (frames < std::numeric_limits<std::uint64_t>::max()) ++frames;
        const auto max = std::numeric_limits<std::uint64_t>::max();
        bytes = n > max - bytes ? max : bytes + n;
        if (std::isfinite(seconds) && seconds >= 0.) cpu_seconds += seconds;
    }
};
}
