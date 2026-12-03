#pragma once
#include "../src/amp_core.hpp"
#include "../src/qft_gravity_ten.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <set>

namespace qft::gravity10 {
inline bool runTests(std::ostream& out){
    bool pass=true;int checks=0;
    const auto verify=[&](bool ok,const char* id){++checks;if(!ok){pass=false;out<<"QFT_GRAVITY_TEN_FAIL="<<id<<'\n';}};
    const auto closeComplex=[](C a,C b,double tolerance=2e-12){
        const double scale=std::max({1.0,std::abs(a),std::abs(b)});
        return phaseFinite(a)&&phaseFinite(b)&&std::abs(a-b)<=tolerance*scale;
    };
    const auto closeReal=[](double a,double b,double tolerance=2e-12){
        const double scale=std::max({1.0,std::abs(a),std::abs(b)});
        return std::isfinite(a)&&std::isfinite(b)&&std::abs(a-b)<=tolerance*scale;
    };

    // Exact pullback-metric decomposition of dF(v)=p*v+s*conj(v).
    gravity::DifferentialStep synthetic;
    synthetic.differentialValid=true;synthetic.dz={1.17,-.24};synthetic.dzbar={.31,.19};
    const auto split=metricSplit(synthetic);
    const C p=synthetic.dz,s=synthetic.dzbar;
    const C colX=p+s,colY=C(0,1)*(p-s);
    const double gxx=std::norm(colX),gyy=std::norm(colY);
    const double gxy=std::real(colX*std::conj(colY));
    const double energy=std::norm(p)+std::norm(s),den=1+energy;
    const C stf={(gxx-gyy)/(2*den),gxy/den};
    verify(split.valid&&closeComplex(split.spin2,stf)&&
        closeReal(split.trace,(energy-1)/den)&&
        closeReal(split.area,(std::norm(p)-std::norm(s)-1)/den),
        "pullback_metric_exact_split");
    verify(closeReal(split.fierzPauli,std::norm(split.spin2)-split.trace*split.trace),
        "normalized_fierz_pauli_identity");
    const double hxx=(gxx-1)/den,hyy=(gyy-1)/den,hxy=gxy/den;
    const double trh=hxx+hyy;
    const double tensorQuadratic=.5*(hxx*hxx+hyy*hyy+2*hxy*hxy-trh*trh);
    verify(closeReal(split.fierzPauli,tensorQuadratic),
        "normalized_fierz_pauli_tensor_contraction");

    gravity::DifferentialStep scaled;scaled.differentialValid=true;
    scaled.dz={8e307,-3e307};scaled.dzbar={2e307,4e307};
    const auto scaledSplit=metricSplit(scaled);
    verify(scaledSplit.valid&&std::abs(scaledSplit.spin2)<=1+2e-15&&
        std::abs(scaledSplit.trace)<=1+2e-15&&std::abs(scaledSplit.area)<=1+2e-15&&
        std::abs(scaledSplit.fierzPauli)<=1+4e-15,"pole_adjacent_scaling_finite");

    gravity::DifferentialStep identity;identity.differentialValid=true;identity.dz={1,0};identity.dzbar={0,0};
    const auto flat=metricSplit(identity);
    verify(flat.valid&&flat.spin2==C{}&&flat.trace==0&&flat.area==0&&flat.fierzPauli==0,
        "identity_metric_has_zero_perturbation");

    // Spin-2 covariance: p is invariant and s acquires exp(2 i theta).
    const double theta=.37;gravity::DifferentialStep rotated=synthetic;
    rotated.dzbar*=phaseUnit(2*theta);
    const auto rotatedSplit=metricSplit(rotated);
    verify(closeComplex(rotatedSplit.spin2,split.spin2*phaseUnit(2*theta))&&
        closeReal(rotatedSplit.trace,split.trace)&&closeReal(rotatedSplit.area,split.area)&&
        closeReal(rotatedSplit.fierzPauli,split.fierzPauli),"spin2_rotation_covariance");

    // The finite q product is scalar in |H|^2 and preserves spin-2 phase.
    const C h{.23,-.17};const double q=.61;
    double factor=1,qn=1;
    for(int n=0;n<8;++n){factor/=1+qn*std::norm(h);qn*=q;}
    verify(closeComplex(qDressingResponse(h,q),h*(factor-1))&&qDressingResponse(C{},q)==C{},
        "finite_bkqr_q_dressing_identity");

    PhaseSettings settings;settings.epsilon=.13;settings.q=.64;settings.rho=.93;settings.dt=.2;
    settings.anchor={.27,-.21};settings.escapeRadius=100;settings.iterations=18;
    const C seed{.42,.13};
    for(int mode=0;mode<=1;++mode){
        const auto d=evaluate(seed,mode,settings);const auto reference=portrait(seed,mode,settings);
        verify(d.accepted==18&&d.escaped==-1&&d.z==reference.z&&d.memory==reference.m,
            "extended_map_exactness");
        verify(d.differentials==d.accepted&&d.transportSamples==d.differentials-1&&
            d.waveSamples==d.differentials-2,"extended_sample_accounting");
        verify(std::abs(d.metricShear)<=d.differentials+1e-12&&
            std::abs(d.metricTrace)<=d.differentials+1e-12&&
            std::abs(d.areaDefect)<=d.differentials+1e-12&&
            std::abs(d.fierzPauliDensity)<=d.differentials+1e-12&&
            std::abs(d.ttRadiation)<=d.differentials+1e-12&&
            std::abs(d.helicityCurrent)<=d.transportSamples+1e-12&&
            std::abs(d.covariantDrift)<=d.transportSamples+1e-12&&
            std::abs(d.waveResidual)<=d.waveSamples+1e-12&&
            std::abs(d.memoryGeometrySlip)<=d.differentials+1e-12&&
            std::abs(d.qDressing)<=d.differentials+1e-12,"extended_diagnostics_bounded");

        auto zero=settings;zero.epsilon=0;
        const auto z=evaluate(seed,mode,zero);
        verify(z.z==seed&&z.metricShear==C{}&&z.metricTrace==0&&z.areaDefect==0&&
            z.fierzPauliDensity==0&&z.ttRadiation==C{}&&z.helicityCurrent==0&&
            z.covariantDrift==C{}&&z.waveResidual==C{}&&z.memoryGeometrySlip==C{}&&
            z.qDressing==C{},"zero_kick_zero_extended_gravity_diagnostics");

        auto timed=settings;timed.timeEnabled=true;timed.timeHorizonOverride=120;timed.time=.47;
        const auto td=evaluate(seed,mode,timed);const auto tr=portrait(seed,mode,timed);
        verify(closeComplex(td.z,tr.z,8e-14)&&closeComplex(td.memory,tr.m,8e-14)&&td.accepted==3,
            "extended_fractional_time_parity");
    }

    std::set<std::string> ids;std::set<std::uint32_t> signatures;
    for(int gen=16;gen<=25;++gen){
        const auto state=amp::defaults(26,gen);
        verify(qftmain::valid(state)&&state.generation==gen,"extended_gravity_identity_valid");
        verify(ids.insert(qftmain::stableId(gen)).second,"extended_gravity_identity_unique");
        const auto cfg=qftmain::settings(state,72,48,false);
        verify(cfg.view.observable==gen-1,"extended_gravity_observable_dispatch");
        bool paneDifference=false;std::uint32_t signature=2166136261u;
        for(int y:{7,19,35})for(int x:{6,18,29}){
            const auto left=qftmain::pixel(state,x,y,72,48);
            const auto right=qftmain::pixel(state,x+36,y,72,48);
            paneDifference=paneDifference||left!=right;
            signature=(signature^left)*16777619u;
            signature=(signature^right)*16777619u;
        }
        verify(paneDifference||gen==16||gen==17||gen==18||gen==19||gen==20||gen==25,
            "extended_gravity_panes_or_mode_invariance");
        signatures.insert(signature);
    }
    verify(signatures.size()>=8,"extended_gravity_fields_visually_distinct");
    out<<"QFT_GRAVITY_TEN_TEST="<<(pass?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
    return pass;
}
} // namespace qft::gravity10
