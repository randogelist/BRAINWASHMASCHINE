#pragma once
#include "../src/render_profile.hpp"
#include <limits>
#include <ostream>

namespace render_profile_tests {
inline bool run(std::ostream& out) {
    using namespace render_profile;
    bool pass=true;int checks=0;
    auto check=[&](bool ok,const char* label){
        ++checks;if(!ok){pass=false;out<<"RENDER_PROFILE_FAIL="<<label<<'\n';}
    };

    struct PassCase {
        bool timePreview,singlePass,previewOnly;
        const char* interaction;
        const char* refine;
        std::vector<int> expected;
        const char* label;
    };
    const PassCase responsiveCases[]={
        {true,true,true,"coarse","fast",{4},"responsive_qft_hint_precedes_other_hints"},
        {false,true,true,"coarse","fast",{1},"responsive_single_pass_precedes_preview"},
        {false,false,true,"coarse","fast",{16},"responsive_coarse_preview"},
        {false,false,true,"coalesced","direct",{16,4},"responsive_coalesced_preview"},
        {false,false,true,"latest","default",{16,4},"responsive_latest_preview"},
        {false,false,false,"coarse","fast",{16,4,1},"responsive_fast_refinement"},
        {false,false,false,"coalesced","direct",{16,1},"responsive_direct_refinement"},
        {false,false,false,"latest","default",{8,4,2,1},"responsive_default_refinement"}
    };
    for(const auto& fixture:responsiveCases)
        check(strides(Mode::Responsive,fixture.timePreview,fixture.singlePass,fixture.previewOnly,
                      fixture.interaction,fixture.refine)==fixture.expected,fixture.label);

    bool allMaxFull=true;
    for(unsigned flags=0;flags<8;++flags)
        for(const char* interaction:{"coarse","coalesced","latest"})
            for(const char* refine:{"default","fast","direct"})
                allMaxFull=allMaxFull&&strides(Mode::Max,(flags&1)!=0,(flags&2)!=0,(flags&4)!=0,
                                             interaction,refine)==std::vector<int>{1};
    check(allMaxFull,"max_full_resolution_precedes_all_preview_hints");

    struct CpuCase {
        Mode mode;
        unsigned configured,hardware;
        bool compiling;
        unsigned cpu,accelerated;
        const char* label;
    };
    const CpuCase cpuCases[]={
        {Mode::Max,0,0,false,1,1,"max_unknown_hardware_has_one_worker"},
        {Mode::Max,0,1,false,1,1,"max_single_core"},
        {Mode::Max,0,8,false,8,8,"max_uses_available_hardware"},
        {Mode::Max,0,32,false,32,32,"max_32_core_hardware"},
        {Mode::Max,0,64,false,64,64,"max_64_worker_boundary"},
        {Mode::Max,0,128,false,128,128,"max_uses_128_hardware_workers"},
        {Mode::Max,0,256,false,256,256,"max_256_worker_boundary"},
        {Mode::Max,0,512,false,256,256,"max_hardware_is_capped_at_256"},
        {Mode::Max,0,64,true,64,64,"max_compile_keeps_full_auto_budget"},
        {Mode::Max,4,64,true,4,4,"max_compile_respects_explicit_limit"},
        {Mode::Max,64,4,false,64,64,"max_explicit_limit_is_not_replaced_by_hardware"},
        {Mode::Max,std::numeric_limits<unsigned>::max(),8,true,256,256,"max_oversized_explicit_limit_is_clamped"},
        {Mode::Responsive,0,0,false,1,0,"responsive_unknown_hardware_keeps_accelerated_auto"},
        {Mode::Responsive,0,8,false,8,0,"responsive_small_auto_budget"},
        {Mode::Responsive,0,128,false,32,0,"responsive_auto_cpu_remains_capped_at_32"},
        {Mode::Responsive,0,64,true,8,0,"responsive_compile_reserves_cpu_capacity"},
        {Mode::Responsive,0,2,true,1,0,"responsive_compile_one_worker_floor"},
        {Mode::Responsive,1,64,true,1,1,"responsive_explicit_one_worker_survives_compile"},
        {Mode::Responsive,7,64,true,3,7,"responsive_compile_halves_odd_budget_only_for_cpu_owner"},
        {Mode::Responsive,64,4,false,64,64,"responsive_explicit_limit_is_retained"},
        {Mode::Responsive,64,4,true,8,64,"responsive_compile_cap_does_not_change_accelerated_limit"},
        {Mode::Responsive,std::numeric_limits<unsigned>::max(),8,false,256,256,
            "responsive_oversized_explicit_limit_is_clamped"}
    };
    for(const auto& fixture:cpuCases) {
        const auto limits=cpuLimits(fixture.mode,fixture.configured,fixture.hardware,fixture.compiling);
        check(limits.cpuRenderer==fixture.cpu&&limits.acceleratedFallback==fixture.accelerated,fixture.label);
    }

    // Mode switches must not leave a previous Max limit installed on the
    // accelerated renderer, whose zero sentinel selects family-specific defaults.
    const auto maximum=cpuLimits(Mode::Max,0,64,false);
    const auto restored=cpuLimits(Mode::Responsive,0,64,false);
    check(maximum.acceleratedFallback==64&&restored.cpuRenderer==32&&restored.acceleratedFallback==0,
        "max_to_responsive_restores_automatic_accelerated_limit");
    const auto maximumExplicit=cpuLimits(Mode::Max,6,64,false);
    const auto responsiveExplicit=cpuLimits(Mode::Responsive,6,64,false);
    check(maximumExplicit.cpuRenderer==6&&maximumExplicit.acceleratedFallback==6&&
          responsiveExplicit.cpuRenderer==6&&responsiveExplicit.acceleratedFallback==6,
        "mode_switch_preserves_configured_limit");

    out<<"RENDER_PROFILE_TEST="<<(pass?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
    return pass;
}
} // namespace render_profile_tests
