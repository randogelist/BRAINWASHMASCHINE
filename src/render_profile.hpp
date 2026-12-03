#pragma once
// Pure scheduling policy. Backend admission, numerical settings, renderer
// ownership and cancellation remain with their existing implementations.
#include <algorithm>
#include <string_view>
#include <vector>
#include "system_resources.hpp"

namespace render_profile {
enum class Mode { Responsive, Max };

struct CpuLimits {
    unsigned cpuRenderer;
    unsigned acceleratedFallback;
};

// Limits count participating render workers, including the calling owner.
// Zero configured workers means automatic. The accelerated renderer retains
// that sentinel in Responsive mode because its families have distinct defaults.
inline CpuLimits cpuLimits(Mode mode,unsigned configured,unsigned hardware,bool compilerLoading) noexcept {
    const unsigned explicitLimit=configured?std::clamp(configured,1u,system_resources::MaxWorkers):0u;
    const unsigned available=std::max(1u,hardware);
    if(mode==Mode::Max) {
        const unsigned limit=explicitLimit?explicitLimit:std::min(system_resources::MaxWorkers,available);
        // Max uses the complete bounded budget even during shader compilation.
        return {limit,limit};
    }
    unsigned cpu=explicitLimit?explicitLimit:std::min(32u,available);
    if(compilerLoading)cpu=std::max(1u,std::min(8u,cpu/2));
    return {cpu,explicitLimit};
}

// Max must precede every preview hint, including QFT playback. Responsive
// preserves the native worker's existing precedence and refinement sequences.
// The existing consumer maps stride 1 to full target dimensions and uncapped
// historyPreviewPower=0; no iteration, sampling or model parameter is changed.
inline std::vector<int> strides(Mode mode,bool qftTimePreview,bool singlePass,bool previewOnly,
                                std::string_view interaction,std::string_view refine) {
    if(mode==Mode::Max)return {1};
    if(qftTimePreview)return {4};
    if(singlePass)return {1};
    if(previewOnly)return interaction=="coarse"?std::vector<int>{16}:std::vector<int>{16,4};
    if(refine=="fast")return {16,4,1};
    if(refine=="direct")return {16,1};
    return {8,4,2,1};
}
} // namespace render_profile
