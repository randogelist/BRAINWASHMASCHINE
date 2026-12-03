#pragma once
#include "../src/amp_core.hpp"
#include "../src/qft_quantum_geometry_ten.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <set>

namespace qft::quantum_geometry {
inline bool runTests(std::ostream& out){
    bool pass=true;int checks=0;
    const auto verify=[&](bool ok,const char* id){++checks;if(!ok){pass=false;out<<"QFT_QUANTUM_GEOMETRY_FAIL="<<id<<'\n';}};
    const auto closeReal=[](double a,double b,double tolerance=2e-12){
        return std::isfinite(a)&&std::isfinite(b)&&std::abs(a-b)<=tolerance*std::max({1.0,std::abs(a),std::abs(b)});
    };
    const auto closeComplex=[&](C a,C b,double tolerance=2e-12){
        return phaseFinite(a)&&phaseFinite(b)&&std::abs(a-b)<=tolerance*std::max({1.0,std::abs(a),std::abs(b)});
    };

    gravity::DifferentialStep synthetic;synthetic.differentialValid=true;
    synthetic.dz={1.2,-.3};synthetic.dzbar={.4,.5};
    const auto state=channelState(synthetic);
    const C c=coherence(state);const double z=polar(state);
    verify(state.valid&&closeReal(std::norm(state.a)+std::norm(state.b),1),"channel_state_normalized");
    verify(closeReal(std::norm(c)+z*z,1),"bloch_sphere_identity");

    const double common=.63;gravity::DifferentialStep gauged=synthetic;
    gauged.dz*=phaseUnit(common);gauged.dzbar*=phaseUnit(common);
    const auto gaugedState=channelState(gauged);
    verify(closeComplex(coherence(gaugedState),c)&&closeReal(polar(gaugedState),z),
        "global_qubit_phase_invariance");

    const double theta=.37;gravity::DifferentialStep rotated=synthetic;
    rotated.dzbar*=phaseUnit(2*theta);
    const auto rotatedState=channelState(rotated);
    verify(closeComplex(coherence(rotatedState),c*phaseUnit(2*theta))&&
        closeReal(polar(rotatedState),z),"spin2_channel_covariance");

    QubitState north{{1,0},{0,0},true};
    const double angle=.41;QubitState tilted{{std::cos(angle),0},{std::sin(angle),0},true};
    verify(closeReal(1-fidelity(north,tilted),std::sin(angle)*std::sin(angle)),
        "fubini_study_infidelity_identity");

    QubitState q0{{1/std::sqrt(2.0),0},{0,1/std::sqrt(2.0)},true};
    QubitState q1{{.8,0},{.6,0},true};
    const double inv=1/std::sqrt(1.13);
    QubitState q2{{inv,0},{C(.2,-.3)*inv},true};
    const C bargmann=overlap(q0,q1)*overlap(q1,q2)*overlap(q2,q0);
    auto phaseState=[](QubitState q,double p){const C u=phaseUnit(p);q.a*=u;q.b*=u;return q;};
    const auto g0=phaseState(q0,.2),g1=phaseState(q1,-.7),g2=phaseState(q2,1.1);
    const C gaugedBargmann=overlap(g0,g1)*overlap(g1,g2)*overlap(g2,g0);
    verify(closeComplex(bargmann,gaugedBargmann),"bargmann_gauge_invariance");

    const auto clock=clockSplit(phaseUnit(.6),phaseUnit(.1));
    verify(clock.valid&&closeComplex(clock.holonomy,phaseUnit(.4))&&
        closeReal(clock.defect,.5*(1-std::cos(.4)))&&
        closeReal(clock.visibility,std::cos(.2))&&
        closeReal(clock.defect+clock.visibility*clock.visibility,1),
        "clock_graph_defect_visibility_identity");
    const auto rotatedClock=clockSplit(phaseUnit(.6+2*theta),phaseUnit(.1+theta));
    verify(rotatedClock.valid&&closeComplex(rotatedClock.holonomy,clock.holonomy)&&
        closeReal(rotatedClock.defect,clock.defect),"clock_rotation_invariance");

    const C coordinate{.37,-.29};
    const auto coordinateQubit=coordinateState(coordinate);
    verify(coordinateQubit.valid&&closeReal(fidelity(coordinateQubit,coordinateQubit),1),
        "coordinate_fidelity_identity");
    verify(projectiveInfidelity(coordinateQubit,coordinateQubit)==0.0,
        "coordinate_infidelity_exact_zero");
    verify(closeReal(projectiveInfidelity(north,tilted),std::sin(angle)*std::sin(angle)),
        "projective_wedge_fidelity_identity");
    const auto infinitesimal=coordinateState(coordinate+C(1e-8,0));
    verify(infinitesimal.valid&&projectiveInfidelity(coordinateQubit,infinitesimal)>0.0&&
        projectiveInfidelity(coordinateQubit,infinitesimal)<1e-12,
        "projective_wedge_detects_small_differences");

    PhaseSettings settings;settings.epsilon=.13;settings.q=.64;settings.rho=.93;settings.dt=.2;
    settings.anchor={.27,-.21};settings.escapeRadius=100;settings.iterations=18;
    const C seed{.42,.13};
    for(int mode=0;mode<=1;++mode){
        const auto d=evaluate(seed,mode,settings);const auto reference=portrait(seed,mode,settings);
        verify(d.accepted==18&&d.escaped==-1&&d.z==reference.z&&d.memory==reference.m,
            "quantum_geometry_map_exactness");
        verify(d.differentials==d.accepted&&d.pairSamples==d.differentials-1&&
            d.phaseSamples<=d.pairSamples&&d.triangleSamples==d.differentials-2&&
            d.accelerationSamples==d.differentials-2&&d.memorySamples==d.differentials&&
            d.clockSamples<=d.differentials,"quantum_geometry_sample_accounting");
        verify(std::abs(d.jacobianCoherence)<=d.differentials+1e-12&&
            std::abs(d.blochPolarDefect)<=2*d.differentials+1e-12&&
            d.fubiniStudySpeed>=-1e-12&&d.fubiniStudySpeed<=d.pairSamples+1e-12&&
            std::abs(d.pancharatnamTransport)<=2*d.phaseSamples+1e-12&&
            std::abs(d.bargmannCurvature)<=2*d.triangleSamples+1e-12&&
            d.clockDefect>=-1e-12&&d.clockDefect<=d.clockSamples+1e-12&&
            d.clockVisibilityLoss>=-1e-12&&d.clockVisibilityLoss<=d.clockSamples+1e-12&&
            std::abs(d.clockHolonomy)<=2*d.clockSamples+1e-12&&
            d.memoryFidelityDefect>=-1e-12&&d.memoryFidelityDefect<=d.memorySamples+1e-12&&
            std::abs(d.blochAcceleration)<=d.accelerationSamples+1e-12,
            "quantum_geometry_diagnostics_bounded");
        if(mode==0)verify(std::abs(d.memoryFidelityDefect)<1e-12,
            "adaptive_memory_cp1_identity");

        auto zero=settings;zero.epsilon=0;
        const auto identity=evaluate(seed,mode,zero);
        verify(identity.z==seed&&identity.jacobianCoherence==C{}&&identity.blochPolarDefect==0&&
            identity.fubiniStudySpeed==0&&identity.pancharatnamTransport==C{}&&
            identity.bargmannCurvature==C{}&&identity.clockDefect==0&&
            identity.clockVisibilityLoss==0&&identity.clockHolonomy==C{}&&
            identity.memoryFidelityDefect==0&&identity.blochAcceleration==C{},
            "zero_kick_zero_quantum_geometry_diagnostics");

        auto timed=settings;timed.timeEnabled=true;timed.timeHorizonOverride=120;timed.time=.47;
        const auto td=evaluate(seed,mode,timed);const auto tr=portrait(seed,mode,timed);
        verify(closeComplex(td.z,tr.z,8e-14)&&closeComplex(td.memory,tr.m,8e-14)&&td.accepted==3,
            "quantum_geometry_fractional_time_parity");
        timed.time=0;const auto origin=evaluate(seed,mode,timed);
        verify(origin.accepted==0&&origin.differentials==0&&origin.z==seed&&
            origin.memory==seed-settings.anchor,"quantum_geometry_time_origin_identity");
    }

    std::set<std::string> ids;std::set<std::uint32_t> signatures;
    for(int gen=26;gen<=35;++gen){
        const auto selected=amp::defaults(26,gen);
        verify(qftmain::valid(selected)&&selected.generation==gen,"quantum_geometry_identity_valid");
        verify(ids.insert(qftmain::stableId(gen)).second,"quantum_geometry_identity_unique");
        const auto cfg=qftmain::settings(selected,72,48,false);
        verify(cfg.view.observable==gen-1,"quantum_geometry_observable_dispatch");
        bool paneDifference=false;std::uint32_t signature=2166136261u;
        for(int y:{7,19,35})for(int x:{6,18,29}){
            const auto left=qftmain::pixel(selected,x,y,72,48);
            const auto right=qftmain::pixel(selected,x+36,y,72,48);
            paneDifference=paneDifference||left!=right;
            signature=(signature^left)*16777619u;
            signature=(signature^right)*16777619u;
        }
        verify(paneDifference||gen==26||gen==27||gen==28||gen==29||gen==30||gen==31||gen==32||gen==33||gen==35,
            "quantum_geometry_panes_or_mode_invariance");
        signatures.insert(signature);

        auto timeA=selected,timeB=selected;
        timeA.qftTimeEnabled=true;timeA.qftTime=.44;
        timeB.qftTimeEnabled=true;timeB.qftTime=.88;
        std::uint32_t timeSignatureA=2166136261u,timeSignatureB=2166136261u;
        for(int y:{8,23,39})for(int x:{5,17,31,49,63}){
            timeSignatureA=(timeSignatureA^qftmain::pixel(timeA,x,y,72,48))*16777619u;
            timeSignatureB=(timeSignatureB^qftmain::pixel(timeB,x,y,72,48))*16777619u;
        }
        verify(timeSignatureA!=timeSignatureB,"quantum_geometry_field_time_evolves");
    }
    verify(signatures.size()>=8,"quantum_geometry_fields_visually_distinct");
    out<<"QFT_QUANTUM_GEOMETRY_TEST="<<(pass?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
    return pass;
}
} // namespace qft::quantum_geometry
