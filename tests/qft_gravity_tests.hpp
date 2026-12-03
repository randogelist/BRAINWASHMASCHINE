#pragma once
#include "../src/amp_core.hpp"
#include "../src/qft_gravity_five.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <set>

namespace qft::gravity {
inline bool runTests(std::ostream& out){
    bool pass=true;int checks=0;
    const auto verify=[&](bool ok,const char* id){++checks;if(!ok){pass=false;out<<"QFT_GRAVITY_FAIL="<<id<<'\n';}};
    PhaseSettings s;s.epsilon=.14;s.q=.63;s.rho=.91;s.dt=.2;
    s.anchor={.23,-.19};s.escapeRadius=100;s.iterations=14;
    const C seed{.41,.17};
    const auto closeComplex=[](C a,C b,double tolerance=2e-8){
        const double scale=std::max({1.0,std::abs(a),std::abs(b)});
        return phaseFinite(a)&&phaseFinite(b)&&std::abs(a-b)<=tolerance*scale;
    };

    // The analytic Wirtinger differential is checked against an independent
    // centered real-coordinate finite difference for both memory laws.
    for(int mode=0;mode<=1;++mode){
        const C oldMemory{-.12,.31};const double eta=.027,rho=.83,h=2e-6;
        auto shaped=s;shaped.drivePhase=.27;shaped.linearGain=1.2;
        shaped.quadraticGain=.8;shaped.poleGain=1.1;shaped.stepRelaxation=.9;
        shaped.incrementPhase=-.18;shaped.sourceGain=.17;shaped.sourcePhase=.31;
        shaped.cubicGain=.07;shaped.cubicPhase=-.41;
        shaped.conjugateGain=.13;shaped.conjugatePhase=.52;
        const auto exact=differentialStep(seed,oldMemory,mode,eta,rho,shaped);
        const auto map=[&](C z){
            const C r=z-shaped.anchor;
            const C m=mode==1?phaseMemory(oldMemory,r,rho):r;
            return kick(z,m,eta,shaped).value;
        };
        const C fx=(map(seed+C(h,0))-map(seed-C(h,0)))/(2*h);
        const C fy=(map(seed+C(0,h))-map(seed-C(0,h)))/(2*h);
        const C dz=(fx-C(0,1)*fy)/2.0;
        const C dzbar=(fx+C(0,1)*fy)/2.0;
        verify(exact.differentialValid&&closeComplex(exact.dz,dz)&&closeComplex(exact.dzbar,dzbar),
            "analytic_spin2_differential");

        auto d=evaluate(seed,mode,s);const auto reference=portrait(seed,mode,s);
        verify(d.accepted==14&&d.escaped==-1&&d.z==reference.z&&d.memory==reference.m,
            "static_map_exactness");
        verify(d.differentials==d.accepted&&d.transportSamples==d.differentials-1,
            "diagnostic_sample_accounting");
        verify(d.tidalEnergy>=0&&d.tidalEnergy<=d.differentials+1e-12&&
            std::abs(d.spin2Shear)<=d.differentials+1e-12&&
            std::abs(d.quantumMetricLock)<=d.differentials+1e-12&&
            std::abs(d.memoryCurvature)<=d.differentials+1e-12&&
            std::abs(d.polarizationTransport)<=d.transportSamples+1e-12,
            "bounded_spin2_summaries");

        auto zero=s;zero.epsilon=0;
        const auto identity=evaluate(seed,mode,zero);
        verify(identity.z==seed&&identity.spin2Shear==C{}&&identity.tidalEnergy==0&&
            identity.quantumMetricLock==C{}&&identity.memoryCurvature==C{}&&
            identity.polarizationTransport==C{},"zero_kick_has_zero_gravity_diagnostics");

        auto timed=s;timed.timeEnabled=true;timed.timeHorizonOverride=120;timed.time=.47;
        const auto td=evaluate(seed,mode,timed);const auto tr=portrait(seed,mode,timed);
        verify(closeComplex(td.z,tr.z,8e-14)&&closeComplex(td.memory,tr.m,8e-14)&&td.accepted==3,
            "fractional_time_map_parity");
        timed.time=0;const auto origin=evaluate(seed,mode,timed);
        verify(origin.accepted==0&&origin.z==seed&&origin.memory==seed-s.anchor&&
            origin.differentials==0,"time_origin_identity");
    }

    std::set<std::string> ids;std::set<std::uint32_t> signatures;
    for(int gen=11;gen<=15;++gen){
        const auto state=amp::defaults(26,gen);
        verify(qftmain::valid(state)&&state.generation==gen,"gravity_identity_valid");
        verify(ids.insert(qftmain::stableId(gen)).second,"gravity_identity_unique");
        const auto cfg=qftmain::settings(state,72,48,false);
        verify(cfg.view.observable==gen-1,"gravity_observable_dispatch");
        bool paneDifference=false;std::uint32_t signature=2166136261u;
        for(int y:{7,19,35})for(int x:{6,18,29}){
            const auto left=qftmain::pixel(state,x,y,72,48);
            const auto right=qftmain::pixel(state,x+36,y,72,48);
            paneDifference=paneDifference||left!=right;
            signature=(signature^left)*16777619u;
            signature=(signature^right)*16777619u;
        }
        verify(paneDifference,"gravity_panes_distinct");
        signatures.insert(signature);
    }
    verify(signatures.size()>=4,"gravity_fields_visually_distinct");
    out<<"QFT_GRAVITY_TEST="<<(pass?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
    return pass;
}
} // namespace qft::gravity
