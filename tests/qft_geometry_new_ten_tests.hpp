#pragma once
#include "../src/amp_core.hpp"
#include "../src/qft_geometry_new_ten.hpp"
#include <array>
#include <cmath>
#include <iostream>
#include <set>
#include <string>

namespace qft::geometry_new_ten {
inline bool runTests(std::ostream& out){
    int tests=0;bool pass=true;
    auto check=[&](bool p,const char* name){++tests;if(!p){pass=false;out<<"QFT_GEOMETRY_NEW_TEN_FAIL="<<name<<'\n';}};
    auto approxScalar=[](double a,double b,double tol=2e-10){return std::isfinite(a)&&std::isfinite(b)&&
        std::abs(a-b)<=tol*std::max({1.,std::abs(a),std::abs(b)});};
    auto nearC=[&](C a,C b,double tol=2e-10){return approxScalar(a.real(),b.real(),tol)&&approxScalar(a.imag(),b.imag(),tol);};

    const C p{1.1,-.2},s{.3,.4};const auto state=qgten::qubit(p,s);
    const auto spin=qgten::caustic(p,s);
    check(state.valid&&spin.valid&&approxScalar(std::norm(qgten::spin2(state))+spin.z*spin.z,1),
        "normalized_spin2_sphere");
    check(approxScalar(spin.minSingular,std::abs(std::abs(p)-std::abs(s)))&&
          approxScalar(spin.maxSingular,std::abs(p)+std::abs(s)),"caustic_singular_values");
    const std::array<Q,4> square{{state,state,state,state}};
    const auto b=qgten::berry(square);
    check(b.valid&&nearC(b.value,{1,0}),"constant_spatial_plaquette");
    const auto fisher=qgten::fisher({0,0,1},{1,0,0},{0,1,0});
    check(fisher.valid&&approxScalar(fisher.flux,.5)&&approxScalar(fisher.det,.0625)&&
          approxScalar(4*fisher.det,fisher.flux*fisher.flux),"fisher_berry_tangency");
    qgten::MonodromyStream chain;chain.push(state);chain.push(state);chain.push(state);
    check(chain.value().valid&&nearC(chain.value().value,{1,0}),"monodromy_stream");
    const auto mt=qgten::memoryTorsion({0,0},{1,0},{0,0},{0,1});
    check(mt.valid&&approxScalar(mt.orientedArea,1)&&approxScalar(mt.normalized,2./3.),"exact_increment_area");
    const auto com=qgten::commutator(state,state);
    check(com.valid&&approxScalar(com.normF2,0),"commutator_same_state_zero");
    const auto chir=qgten::chirality(state,state,state);
    check(chir.valid&&approxScalar(chir.value,0),"chirality_same_state_zero");
    const auto clock=qgten::clockUnits({1,0},{1,0},{1,0});
    check(clock.valid&&approxScalar(clock.defect,0),"three_clock_lock");
    const auto unclock=qgten::clockFromFrame({1,0},{1,0},{0,0});
    check(!unclock.valid,"zero_memory_is_uncomputed");
    qgten::Oscillator osc{{0,0},{0,0},true};
    const auto osc2=qgten::oscillatorStep(osc,0,.8,{1,.3},.1);
    check(osc2.valid&&nearC(osc2.h,C(1,.3)*.004)&&
          nearC(osc2.v,C(1,.3)*.08),"retarded_zero_frequency_exact_limit");
    const C coeffA{.7,-.2},coeffB{.4,.1},coeffC{.2,-.3},coeffD{.1,.5};
    auto cubic=[&](double x){return coeffA+coeffB*x+coeffC*x*x+coeffD*x*x*x;};
    const double h=.015,ratio=.5;
    const auto exc=qgten::excise(cubic(0),cubic(h),cubic(ratio*h),cubic(ratio*ratio*h),ratio,h);
    check(exc.valid&&nearC(exc.thirdSignal,ratio*ratio*ratio*coeffD,2e-8),"excision_first_surviving_moment");

    PhaseSettings s0;
    s0.anchor={.31,-.19};s0.epsilon=.17;s0.q=.59;s0.rho=.935;
    s0.dt=.22;s0.iterations=9;s0.escapeRadius=300;s0.memoryTime=1.75;
    const C seed{.48,.13};
    for(int mode=0;mode!=2;++mode){
        const auto tail=trace(seed,mode,s0,0);
        const auto ground=portrait(phaseDomainSeed(seed,s0),mode,s0);
        check(tail.complete&&tail.accepted==s0.iterations&&tail.z==ground.z&&tail.memory==ground.m,
            "static_native_orbit_exactness");
        check(tail.hasDerivative&&approxScalar(std::norm(tail.last.a)+std::norm(tail.last.b),1),
            "native_final_jacobian_qubit");
        const auto last=qgten::qubit(tail.p,tail.s);
        check(last.valid&&nearC(last.a,tail.last.a)&&nearC(last.b,tail.last.b),
            "native_qg_reference_channel_parity");
        for(int i=0;i<10;++i){
            const auto d=evaluate(seed,mode,s0,i);
            check(!d.valid||phaseFinite(d.value),"native_qg_finite_or_uncomputed");
            if(i==2&&d.valid)check(approxScalar(std::norm(d.value)+d.polar*d.polar,1),
                "native_caustic_bloch_sphere");
            if(i==7&&d.valid)check(d.value.real()>=0&&d.value.real()<=1,
                "normalized_three_clock_bounded");
            if(i==4&&d.valid)check(std::abs(d.value.real())<1&&std::abs(d.value.imag())<=1,
                "memory_torsion_bounded");
        }
        auto timed=s0;timed.timeEnabled=true;timed.timeHorizonOverride=120;timed.time=.48;
        const auto tailT=trace(seed,mode,timed,0);
        const auto groundT=portrait(phaseDomainSeed(seed,timed),mode,timed);
        check(tailT.complete&&tailT.accepted==3&&
              nearC(tailT.z,groundT.z,8e-14)&&nearC(tailT.memory,groundT.m,8e-14),
              "fractional_time_source_parity");
        timed.time=0;
        check(!evaluate(seed,mode,timed,0).valid&&
              !evaluate(seed,mode,timed,3).valid&&
              evaluate(seed,mode,timed,8).valid&&
              evaluate(seed,mode,timed,8).value==C{},"zero_time_validity_and_oscillator_origin");
        timed.time=.44;
        const auto timeA=evaluate(seed,mode,timed,8);
        timed.time=.88;
        const auto timeB=evaluate(seed,mode,timed,8);
        check(timeA.valid&&timeB.valid&&timeA.value!=timeB.value,
            "causal_oscillator_time_change");
        auto zero=s0;zero.epsilon=0;
        const auto m=evaluate(seed,mode,zero,4);
        check(m.valid&&m.value==C{},"zero_kick_memory_area_zero");
    }
    std::set<std::string> ids;
    for(int generation=36;generation<=45;++generation){
        ids.insert(qftmain::stableId(generation));
        const auto state=amp::defaults(26,generation);
        check(qftmain::valid(state)&&qftmain::stableId(generation)[0]!=0,
            "new_qft_identity_valid");
    }
    check(ids.size()==10,"ten_unique_new_stable_ids");
    out<<"QFT_GEOMETRY_NEW_TEN_TEST="<<(pass?"PASS":"FAIL")<<" CHECKS="<<tests<<'\n';
    return pass;
}
} // namespace qft::geometry_new_ten
