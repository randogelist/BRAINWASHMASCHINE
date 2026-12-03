#pragma once
#include "../src/amp_core.hpp"
#include "../src/qft_five_new.hpp"
#include <array>
#include <cmath>
#include <iostream>
#include <set>

namespace qft::five {
inline bool runTests(std::ostream& out){
    int checks=0;bool pass=true;
    const auto verify=[&](bool ok,const char* id){
        ++checks;if(!ok){pass=false;out<<"QFT_FIVE_FAIL="<<id<<'\n';}
    };
    PhaseSettings s;s.epsilon=.2;s.q=.6;s.rho=.94;s.dt=.25;
    s.anchor={.3,-.2};s.escapeRadius=100;s.iterations=16;
    C seed{.4,.1};
    // This comparison checks mathematical orbit parity without demanding
    // identical last-bit C++ complex arithmetic across different call sites.
    // 32 binary64 ulps at unit scale is much tighter than pixel significance.
    const auto nearComplex=[](C a,C b){
        const double scale=std::max({1.0,std::abs(a),std::abs(b)});
        return std::isfinite(scale) &&
            std::abs(a-b)<=32*std::numeric_limits<double>::epsilon()*scale;
    };
    for(int mode=0;mode<=1;++mode){
        auto sample=evaluate(seed,mode,s);
        auto reference=portrait(seed,mode,s);
        verify(sample.accepted==16 && sample.escaped==-1,"static_step_count");
        verify(sample.z==reference.z && sample.memory==reference.m,"static_map_exactness");
        verify(std::abs(sample.winding)<=sample.accepted*Pi+1e-12 &&
            std::abs(sample.torque)<=sample.accepted+1e-12 &&
            std::abs(sample.interference)<=sample.accepted+1e-12,
            "bounded_angular_and_interference_diagnostics");
        verify(sample.returns==13 && sample.recurrence>=0 &&
            sample.recurrence<=sample.returns && sample.action>=0,
            "recurrence_and_action_range");
        s.timeEnabled=true;s.timeHorizonOverride=120;s.time=.625;
        auto timed=evaluate(seed,mode,s);auto timedReference=portrait(seed,mode,s);
        verify(nearComplex(timed.z,timedReference.z)&&
            nearComplex(timed.memory,timedReference.m)&&
            timed.accepted==3&&timed.returns==0,
            "fractional_time_map_and_observable_count");
        s.time=0;auto zero=evaluate(seed,mode,s);
        verify(zero.accepted==0&&zero.z==seed&&zero.memory==seed-s.anchor&&
            zero.winding==0&&zero.torque==0&&zero.action==0&&zero.interference==C{},
            "t0_strict_identity");
        s.time=.625;s.timeEnabled=false;s.timeHorizonOverride=0;
        auto zeroKick=s;zeroKick.epsilon=0;
        auto noMotion=evaluate(seed,mode,zeroKick);
        verify(noMotion.z==seed && noMotion.action==0 && noMotion.torque==0 &&
            noMotion.winding==0 && noMotion.interference==C{} &&
            noMotion.returns==13 && noMotion.recurrence==13,
            "zero_kick_and_exact_four_step_recurrence");
        // Repeated stationary probes exercise both adaptive and echo modes
        // without adding any new evolution or state to the renderer.
        for(C stationary: {C{.31,.77},C{-.62,-.17}}){
            const auto fixed=evaluate(stationary,mode,zeroKick);
            verify(fixed.z==stationary && fixed.winding==0 &&
                fixed.torque==0 && fixed.action==0 && fixed.interference==C{} &&
                fixed.returns==13 && fixed.recurrence==13,
                "zero_kick_additional_stationary_seeds");
        }
    }
    // All newly registered fields must use their own observable channel.
    std::set<std::string> ids;
    std::set<int> firstPixels;
    for(int gen=6;gen<=10;++gen){
        const auto state=amp::defaults(26,gen);
        verify(qftmain::valid(state)&&state.generation==gen,"new_identity_valid");
        verify(ids.insert(qftmain::stableId(gen)).second,"unique_new_stable_id");
        const auto cfg=qftmain::settings(state,64,40,false);
        verify(cfg.view.observable==gen-1,"new_observable_dispatch");
        bool distinctPanels=false;
        for(int y:{6,17,31})for(int x:{5,16,27}){
            auto a=qftmain::pixel(state,x,y,64,40);
            auto b=qftmain::pixel(state,x+32,y,64,40);
            distinctPanels=distinctPanels||a!=b;
        }
        verify(distinctPanels,"paired_modes_have_distinct_dynamics");
        firstPixels.insert(int(qftmain::pixel(state,10,19,64,40)));
    }
    verify(firstPixels.size()>=4,"new_observables_have_distinct_colors");
    out<<"QFT_FIVE_TEST="<<(pass?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
    return pass;
}
} // namespace qft::five
