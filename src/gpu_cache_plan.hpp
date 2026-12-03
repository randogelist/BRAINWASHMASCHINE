#pragma once

// Portable GPU texture-cache budget planning. No memory is allocated here.
// Real D3D texture allocation may consume more than this conservative estimate;
// the caller must still handle allocation failure and retain a CPU fallback.
#include <algorithm>
#include <cerrno>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>

namespace gpu_cache_plan {
constexpr std::uint64_t kHardBytes = 12000000000ull; // 12 GB, decimal
constexpr std::uint64_t kDefaultBytes = kHardBytes; // 12 GB, decimal
constexpr std::uint64_t kUnknownAllowance = 256ull * 1024ull * 1024ull;
constexpr std::uint64_t kUnknownBudget = std::numeric_limits<std::uint64_t>::max();
// Texture objects and state records need their own practical safety bound.
// This is separate from the estimated GPU pixel-memory budget.
constexpr std::size_t kMaxFrames = 65536;
constexpr int kMaxDimension = 16384; // D3D11 texture-2D dimension limit

struct Settings {
    std::uint64_t budgetBytes = kDefaultBytes;
    // Auto: select every slot that fits the safe memory budget. An explicit
    // FRAKTAL_GPU_CACHE_FRAMES value may cap the count below this limit.
    std::size_t desiredFrames = kMaxFrames;
};

inline bool atEnd(const char* p) {
    if (!p) return false;
    while (*p && std::isspace(static_cast<unsigned char>(*p))) ++p;
    return *p == '\0';
}

inline Settings settingsFromEnvironment() {
    Settings s;
    if (const char* p = std::getenv("FRAKTAL_GPU_CACHE_GB")) {
        char* end = nullptr;
        errno = 0;
        const double gb = std::strtod(p, &end);
        if (end != p && atEnd(end) && errno != ERANGE && std::isfinite(gb) && gb >= 0.) {
            const double bounded = std::min(gb, 12.0);
            s.budgetBytes = static_cast<std::uint64_t>(bounded * 1000000000.0);
        }
    }
    if (const char* p = std::getenv("FRAKTAL_GPU_CACHE_FRAMES")) {
        const char* start = p;
        while (*start && std::isspace(static_cast<unsigned char>(*start))) ++start;
        char* end = nullptr;
        errno = 0;
        const auto n = std::strtoull(start, &end, 10);
        if (*start != '-' && end != start && atEnd(end) && errno != ERANGE)
            s.desiredFrames = static_cast<std::size_t>(std::max<unsigned long long>(2,
                std::min<unsigned long long>(n, kMaxFrames)));
    }
    return s;
}

struct Plan {
    std::size_t frames = 0;
    std::uint64_t bytesPerFrame = 0;
    std::uint64_t totalBytes = 0;
    std::uint64_t effectiveBudget = 0;
    bool valid() const { return frames >= 2 && totalBytes <= effectiveBudget; }
};

// availableBytes is the unreserved DXGI budget, i.e. Budget - CurrentUsage.
// Unknown adapter budgets use a conservative 256 MiB ceiling. A known budget
// receives 25% headroom. Reserve 10% of the configured cap plus two estimated
// frames for swapchain/readback overhead. The two-frame allowance is also
// reserved against the adapter ceiling. Driver overhead is not fully knowable;
// allocation failure must be handled even when this estimate fits.
// WORKFLOW[WF05] See workflow/worker_entry.hpp. The 12 GB ceiling is not an
// allocation target or a VRAM guarantee. Retain available-memory headroom,
// per-frame overhead estimates and allocation-failure fallback when extending plans.
inline Plan plan(int width, int height, Settings s,
                 std::uint64_t availableBytes = kUnknownBudget) {
    Plan out;
    if (width <= 0 || height <= 0 || width > kMaxDimension || height > kMaxDimension)
        return out;
    const std::uint64_t row = (std::uint64_t(width) * 4ull + 255ull) & ~255ull;
    const std::uint64_t rawBytes = row * std::uint64_t(height);
    out.bytesPerFrame = (rawBytes + 65535ull) & ~65535ull;
    const std::uint64_t safeAdapter = availableBytes == kUnknownBudget ? kUnknownAllowance :
        (availableBytes / 4ull) * 3ull;
    const std::uint64_t configured = std::min(s.budgetBytes,kHardBytes);
    const std::uint64_t frameOverhead = out.bytesPerFrame * 2ull;
    const std::uint64_t percentReserve = configured / 10ull;
    const std::uint64_t configuredAfterPercent = configured - percentReserve;
    const std::uint64_t configuredForFrames = configuredAfterPercent > frameOverhead ?
        configuredAfterPercent - frameOverhead : 0;
    const std::uint64_t adapterForFrames = safeAdapter > frameOverhead ?
        safeAdapter - frameOverhead : 0;
    out.effectiveBudget = std::min(configuredForFrames,adapterForFrames);
    const auto possible = out.effectiveBudget / out.bytesPerFrame;
    const auto desired = std::min(s.desiredFrames, kMaxFrames);
    out.frames = static_cast<std::size_t>(std::min<std::uint64_t>(possible, desired));
    if (out.frames < 2) { out.frames = 0; return out; }
    out.totalBytes = out.bytesPerFrame * out.frames;
    return out;
}
} // namespace gpu_cache_plan
