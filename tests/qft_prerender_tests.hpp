#pragma once
#include "../src/qft_prerender.hpp"
#include "../src/amp_core.hpp"
#include "../src/audio_frame_cache.hpp"
#include "../src/gpu_cache_plan.hpp"
#include <cstdint>
#include <memory>
#include <ostream>

namespace qft_prerender_tests {
// Portable counterpart of the native completed Frame: no window or D3D object.
struct Frame {
    std::uint64_t generation=7,stateRevision=11;
    int w=0,h=0,targetW=0,targetH=0,stride=1;
    amp::State state;
    std::vector<std::uint32_t> pixels;
    std::string backend;
};
inline std::shared_ptr<Frame> frame(const amp::State& state,int width,int height) {
    auto result=std::make_shared<Frame>();result->state=state;
    result->w=result->targetW=width;result->h=result->targetH=height;
    result->pixels.resize(static_cast<std::size_t>(width)*static_cast<std::size_t>(height));
    return result;
}
inline bool run(std::ostream& out) {
    using namespace qft_prerender;
    bool pass=true;int checks=0;
    auto check=[&](bool ok,const char* label){++checks;if(!ok){pass=false;out<<"QFT_PRERENDER_FAIL="<<label<<'\n';}};
    auto invalid=[&](auto action){try{action();return false;}catch(const std::invalid_argument&){return true;}};
    const double infinity=std::numeric_limits<double>::infinity();
    const double nan=std::numeric_limits<double>::quiet_NaN();

    const auto times=sampleTimes(1.,5);
    check(times==std::vector<double>({0.,.25,.5,.75,1.}),"inclusive_uniform_time_grid");
    const double horizon=qft::phaseGridTime(7,.1);
    const auto represented=sampleTimes(horizon,8);
    qft::PhaseSettings planSettings;planSettings.iterations=7;planSettings.dt=.1;
    planSettings.timeEnabled=true;planSettings.time=represented.back();
    const auto finalPlan=qft::phaseTimePlan(planSettings);
    check(sameDouble(represented.back(),horizon)&&finalPlan.fullSteps==7&&finalPlan.remainder==0,
        "represented_horizon_retains_exact_final_kick_count");
    const auto wide=sampleTimes(std::numeric_limits<double>::max(),5);
    check(std::isfinite(wide[3])&&wide[3]>wide[2]&&wide.back()==std::numeric_limits<double>::max(),
        "finite_large_horizon_has_no_intermediate_overflow");
    check(sampleTimes(.25,2)==std::vector<double>({0.,.25}),"two_frame_endpoints");
    check(invalid([&]{(void)sampleTimes(0.,5);})&&invalid([&]{(void)sampleTimes(-1.,5);})&&
          invalid([&]{(void)sampleTimes(infinity,5);})&&invalid([&]{(void)sampleTimes(nan,5);}),
        "invalid_horizon_rejected");
    check(invalid([&]{(void)sampleTimes(1.,0);})&&invalid([&]{(void)sampleTimes(1.,1);}),
        "insufficient_frame_count_rejected");
    check(invalid([&]{(void)sampleTimes(std::numeric_limits<double>::denorm_min(),3);}),
        "unrepresentable_distinct_timestamps_rejected");
    check(nearestIndex(times,0.)==0&&nearestIndex(times,1.)==4&&nearestIndex(times,.5)==2,
        "exact_time_index");
    check(nearestIndex(times,.375)==1&&nearestIndex(times,std::nextafter(.375,1.))==2,
        "midpoint_tie_and_adjacent_timestamp");
    check(nearestIndex(times,-1.)==0&&nearestIndex(times,2.)==4,"time_index_clamp");
    check(nearestIndex(times,nan)==0&&nearestIndex(times,-infinity)==0&&nearestIndex(times,infinity)==4,
        "nonfinite_time_index_policy");
    check(invalid([&]{(void)nearestIndex({},.5);}),"empty_time_grid_rejected");

    const double replayStart=playbackStartTime(times.back(),times.back());
    check(sameDouble(replayStart,0.)&&nearestIndex(times,replayStart)==0,
        "play_after_inclusive_endpoint_reuses_first_prepared_frame");
    check(sameDouble(playbackStartTime(std::nextafter(1.,infinity),1.),0.)&&
          sameDouble(playbackStartTime(2.,1.),0.),"play_beyond_horizon_rewinds");
    const double pausedCursor=.375;
    const double resumedCursor=playbackStartTime(pausedCursor,1.);
    check(sameDouble(resumedCursor,pausedCursor)&&nearestIndex(times,resumedCursor)==1,
        "play_resumes_paused_offgrid_cursor_without_rewinding");
    const double beforeHorizon=std::nextafter(horizon,0.);
    check(sameDouble(playbackStartTime(beforeHorizon,horizon),beforeHorizon)&&
          sameDouble(playbackStartTime(horizon,horizon),0.),
        "one_ulp_before_represented_horizon_resumes_exactly");
    check(sameDouble(playbackStartTime(0.,1.),0.)&&sameDouble(playbackStartTime(-0.0,1.),0.),
        "play_at_zero_uses_canonical_first_timestamp");
    check(sameDouble(playbackStartTime(-1.,1.),0.)&&sameDouble(playbackStartTime(nan,1.),0.)&&
          sameDouble(playbackStartTime(infinity,1.),0.)&&sameDouble(playbackStartTime(-infinity,1.),0.),
        "invalid_playback_cursor_restarts_safely");
    check(invalid([&]{(void)playbackStartTime(0.,0.);})&&
          invalid([&]{(void)playbackStartTime(0.,-1.);})&&
          invalid([&]{(void)playbackStartTime(0.,infinity);})&&
          invalid([&]{(void)playbackStartTime(0.,nan);}),"invalid_playback_horizon_rejected");

    auto state=amp::defaults(26,1);state.qftTimeEnabled=true;state.qftTime=.25;
    auto changed=state;changed.qftTime=.5;changed.qftTimeRate=3.;changed.preset=-1;
    check(sameScene(state,changed),"time_rate_and_preset_do_not_invalidate_grid");
    auto changedKey=[&](auto edit){auto copy=state;edit(copy);return !sameScene(state,copy)&&!sameScene(copy,state);};
    check(changedKey([](auto& s){s.family=25;}),"family_key");
    check(changedKey([](auto& s){s.generation=2;}),"observable_key");
    check(changedKey([](auto& s){s.plane=1;}),"plane_key");
    check(changedKey([](auto& s){s.qftTimeEnabled=false;}),"time_mode_key");
    check(changedKey([](auto& s){s.method=1;}),"static_kick_key");
    check(changedKey([](auto& s){s.orbitMode=1;}),"memory_policy_key");
    check(changedKey([](auto& s){++s.iterations;}),"horizon_depth_key");
    check(changedKey([](auto& s){s.c.real(.2);})&&changedKey([](auto& s){s.c.imag(.2);}),"anchor_components_key");
    check(changedKey([](auto& s){s.alpha.real(.2);})&&changedKey([](auto& s){s.alpha.imag(.6);}),"epsilon_q_components_key");
    check(changedKey([](auto& s){s.seed.real(.8);})&&changedKey([](auto& s){s.seed.imag(.2);}),"rho_dt_components_key");
    check(changedKey([](auto& s){s.spectralD=13.;}),"escape_radius_key");
    check(changedKey([](auto& s){s.spectralWeight=2.;}),"memory_time_key");
    check(changedKey([](auto& s){s.spectralOrder=2;}),"conservative_spectral_order_key");
    check(changedKey([](auto& s){s.bands=1.5;}),"gain_key");
    check(changedKey([](auto& s){s.qftColorCycles=1.5;})&&changedKey([](auto& s){s.qftColorShift=.2;})&&
          changedKey([](auto& s){s.qftColorSaturation=1.2;})&&changedKey([](auto& s){s.qftColorGamma=1.3;})&&
          changedKey([](auto& s){s.qftColorBlack=.1;})&&changedKey([](auto& s){s.qftColorWhite=.9;}),
          "visual_grading_keys");
    check(changedKey([](auto& s){s.qftDrivePhase=.2;})&&changedKey([](auto& s){s.qftLinearGain=1.2;})&&
          changedKey([](auto& s){s.qftQuadraticGain=.8;})&&changedKey([](auto& s){s.qftPoleGain=1.1;})&&
          changedKey([](auto& s){s.qftStepRelaxation=.9;})&&changedKey([](auto& s){s.qftIncrementPhase=-.2;}),
          "finite_kick_shaping_keys");
    check(changedKey([](auto& s){s.qftSourceGain=.2;})&&changedKey([](auto& s){s.qftSourcePhase=.3;})&&
          changedKey([](auto& s){s.qftCubicGain=.08;})&&changedKey([](auto& s){s.qftCubicPhase=-.4;})&&
          changedKey([](auto& s){s.qftConjugateGain=.15;})&&changedKey([](auto& s){s.qftConjugatePhase=.6;}),
          "finite_operator_channel_keys");
    check(changedKey([](auto& s){s.qftDomainRotation=.2;})&&changedKey([](auto& s){s.qftDomainScale=1.2;})&&
          changedKey([](auto& s){s.qftDomainAspect=.8;})&&changedKey([](auto& s){s.qftDomainShear=.3;})&&
          changedKey([](auto& s){s.qftRadialPower=1.2;})&&changedKey([](auto& s){s.qftAngularTwist=-.7;}),
          "initial_domain_shaping_keys");
    check(changedKey([](auto& s){s.displayExposure=1.25;}),"baked_exposure_key");
    check(changedKey([](auto& s){s.palette=1;})&&changedKey([](auto& s){s.hue=.1;}),"palette_hue_key");
    bool cameraKeys=true;
    for(std::size_t i=0;i<3;++i){
        cameraKeys=cameraKeys&&changedKey([&](auto& s){s.cameras[i].x+=.1;});
        cameraKeys=cameraKeys&&changedKey([&](auto& s){s.cameras[i].y-=.1;});
        cameraKeys=cameraKeys&&changedKey([&](auto& s){s.cameras[i].span*=1.1;});
    }
    check(cameraKeys,"all_camera_components_key");
    check(changedKey([](auto& s){s.c.imag(-0.0);})&&changedKey([](auto& s){s.hue=-0.0;})&&
          changedKey([](auto& s){s.cameras[2].y=-0.0;}),"signed_zero_scene_key");
    auto unsupported=state;unsupported.family=25;
    check(!sameScene(unsupported,unsupported),"qft_key_rejects_unrelated_families");

    constexpr int width=18,height=10;
    auto complete=frame(state,width,height);
    check(exactFrame(*complete,state,width,height),"completed_frame_identity");
    auto invalidFrame=[&](auto edit){auto copy=*complete;edit(copy);return !exactFrame(copy,state,width,height);};
    check(invalidFrame([](auto& f){f.state.qftTime=.5;}),"stale_frame_time_rejected");
    changed=state;changed.qftTime=.375;
    check(nearestIndex(times,changed.qftTime)==1&&!exactFrame(*complete,changed,width,height),
        "nearest_frame_never_claims_unsampled_time");
    check(invalidFrame([](auto& f){f.state.alpha.real(.2);}),"stale_frame_model_rejected");
    check(invalidFrame([](auto& f){f.state.qftColorGamma=1.5;}),"stale_frame_visual_grade_rejected");
    check(invalidFrame([](auto& f){f.state.qftDrivePhase=.3;}),"stale_frame_kick_shaping_rejected");
    check(invalidFrame([](auto& f){f.state.qftSourceGain=.2;}),"stale_frame_operator_channel_rejected");
    check(invalidFrame([](auto& f){f.state.qftDomainRotation=.3;}),"stale_frame_domain_shaping_rejected");
    check(invalidFrame([](auto& f){f.stride=2;}),"preview_stride_rejected");
    check(invalidFrame([](auto& f){--f.w;})&&invalidFrame([](auto& f){--f.h;}),"actual_dimensions_rejected");
    check(invalidFrame([](auto& f){--f.targetW;})&&invalidFrame([](auto& f){--f.targetH;}),"target_dimensions_rejected");
    check(invalidFrame([](auto& f){f.pixels.pop_back();})&&invalidFrame([](auto& f){f.pixels.clear();}),
        "partial_and_metadata_only_pixels_rejected");
    check(invalidFrame([&](auto& f){f.state.qftTime=nan;}),"nonfinite_frame_timestamp_rejected");
    changed=state;changed.qftTime=0.;auto zero=frame(changed,width,height);zero->state.qftTime=-0.0;
    check(!exactFrame(*zero,changed,width,height),"signed_zero_exact_timestamp");
    check(!exactFrame(*complete,state,0,height)&&!exactFrame(*complete,state,width,0),"invalid_requested_dimensions");
    changed=state;changed.qftTimeRate=2.;changed.preset=3;
    check(exactFrame(*complete,changed,width,height),"frame_reuse_after_rate_or_label_change");
    check(isGpuBackend("GPU D3D11 / finite phaseflow fields")&&isGpuBackend("GPU D3D11"),"gpu_backend_recognized");
    check(!isGpuBackend("CPU double / GPU D3D11 parity failure")&&!isGpuBackend("GPU D3D110")&&
          !isGpuBackend("CPU double / parallel"),"cpu_fallback_never_misclassified_as_gpu");

    const std::uint64_t bytes=std::uint64_t(width)*height*sizeof(std::uint32_t);
    AudioFrameCache<Frame> cache;
    check(!cache.plan(width,height,8,bytes),"ram_budget_requires_two_frames");
    check(cache.plan(width,height,8,3*bytes)&&cache.size()==3,"ram_budget_reduces_frame_count");
    check(!cache.put(0,complete,8,11),"stale_generation_not_inserted");
    check(!cache.put(0,complete,7,12),"stale_revision_not_inserted");
    check(cache.populated()==0,"rejected_results_leave_cache_empty");
    auto oversized=frame(state,width,height);oversized->pixels.reserve(4*width*height);
    check(!cache.put(0,oversized,7,11),"allocated_capacity_budget_enforced");
    check(cache.put(0,complete,7,11),"current_completed_result_inserted");
    const auto displayed=cache.getShared(0);const auto* storage=complete->pixels.data();
    cache.clear();
    check(displayed&&displayed.get()==complete.get()&&displayed->pixels.data()==storage&&
          exactFrame(*displayed,state,width,height),"cache_clear_retains_displayed_frame_ownership");
    gpu_cache_plan::Settings gpuSettings;gpuSettings.budgetBytes=0;gpuSettings.desiredFrames=32;
    check(!gpu_cache_plan::plan(width,height,gpuSettings).valid(),"zero_vram_budget_keeps_cpu_fallback");

    // Real finite QFT fields, including sensitivity, new QFT observables, fractional times, the
    // inclusive horizon and reverse/repeated seeks. Each comparison is against
    // a fresh CPU renderer; the cache is never a source of mathematical state.
    bool renderParity=true,cacheAdmission=true,sharedReuse=true;
    for(int view=1;view<=qftmain::FieldCount;++view){
        auto base=amp::defaults(26,view);base.qftTimeEnabled=true;base.iterations=3;
        base.seed={.8,.125};base.alpha={.08,.61};base.c={.07,-.04};base.orbitMode=1;
        base.spectralWeight=.8;base.cameras[0]={.1,-.1,2.2};
        if(view==1){base.qftDrivePhase=.31;base.qftLinearGain=1.2;base.qftQuadraticGain=.85;
            base.qftPoleGain=1.1;base.qftStepRelaxation=.9;base.qftIncrementPhase=-.17;}
        if(view==2){base.qftDomainRotation=.24;base.qftDomainScale=1.2;base.qftDomainAspect=.82;
            base.qftDomainShear=-.2;base.qftRadialPower=1.15;base.qftAngularTwist=.7;}
        if(view==3){base.qftSourceGain=.18;base.qftSourcePhase=.27;base.qftCubicGain=.06;
            base.qftCubicPhase=-.35;base.qftConjugateGain=.12;base.qftConjugatePhase=.48;}
        // Small parity grid; the full 120s UI endpoint is covered by
        // qft_time_tests without inflating every startup render test.
        const auto grid=sampleTimes(3*base.seed.imag(),5);
        AudioFrameCache<Frame> images;
        if(!images.plan(width,height,grid.size(),bytes*grid.size()*2)){cacheAdmission=false;continue;}
        qft::Renderer producer;producer.setThreadLimit(1);
        for(std::size_t i=0;i<grid.size();++i){
            auto at=base;at.qftTime=grid[i];
            qft::RenderRequest request;request.width=width;request.height=height;request.stride=1;
            request.settings=qftmain::settings(at,width,height,false);
            const auto rendered=producer.render(request);
            auto ready=frame(at,width,height);ready->pixels=rendered.pixels;ready->backend=rendered.backend;
            cacheAdmission=cacheAdmission&&exactFrame(*ready,at,width,height)&&images.put(i,ready,7,11);
        }
        cacheAdmission=cacheAdmission&&images.complete();
        for(std::size_t i:{std::size_t(4),std::size_t(1),std::size_t(0),std::size_t(3),std::size_t(1)}){
            auto at=base;at.qftTime=grid[i];const auto stored=images.getShared(nearestIndex(grid,at.qftTime));
            if(!stored){renderParity=false;continue;}
            const auto* pixels=stored->pixels.data();
            qft::RenderRequest request;request.width=width;request.height=height;
            request.settings=qftmain::settings(at,width,height,false);
            qft::Renderer direct;direct.setThreadLimit(1);const auto fresh=direct.render(request);
            renderParity=renderParity&&exactFrame(*stored,at,width,height)&&stored->pixels==fresh.pixels;
            sharedReuse=sharedReuse&&images.getShared(i).get()==stored.get()&&stored->pixels.data()==pixels;
        }
    }
    check(cacheAdmission,"five_views_completed_time_grid_admission");
    check(renderParity,"cached_pixels_equal_fresh_cpu_fields_after_reverse_seek");
    check(sharedReuse,"playback_reuses_immutable_pixel_storage");
    out<<"QFT_PRERENDER_TEST="<<(pass?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
    return pass;
}
} // namespace qft_prerender_tests
