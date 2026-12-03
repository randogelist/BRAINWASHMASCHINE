#pragma once
#include "../src/amp_core.hpp"
#include "../src/qft_subcritical_next_ten.hpp"
#include "../src/catalogue.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <set>
#include <string>

namespace qft::subcritical_next {
inline bool runTests(std::ostream& out) {
    bool pass=true;int checks=0;
    const auto check=[&](bool ok,const char* tag){++checks;if(!ok){pass=false;out<<"QFT_SUBCRITICAL_NEXT_FAIL="<<tag<<'\n';}};
    const auto eq=[](double a,double b,double tol=1e-9){
        return std::isfinite(a)&&std::isfinite(b)&&
            std::abs(a-b)<=tol*std::max({1.,std::abs(a),std::abs(b)});};
    const auto eqC=[&](C a,C b,double tol=1e-9){return eq(a.real(),b.real(),tol)&&eq(a.imag(),b.imag(),tol);};
    {
        check(eq(schurRadius({.3,0},{.2,0}),.5),"schur_real_eigenpair");
        check(eq(schurRadius({0,1},{0,0}),1),"schur_complex_pair_unit_rotation");
        check(eq(schurRadius({.4,.7},{0,0}),std::hypot(.4,.7)),"schur_complex_pair_modulus");
        const C p{.6,-1},s{0,1};
        check(eq(schurRadius(p,s),.6)&&rates(p,s).upper>1,
            "nonnormal_schur_stable_even_if_norm_expanding");
        // Repeated eigenvalue [0.6,2;0,0.6] must not acquire spurious
        // ~1e-8 eigenvalue splitting from trace^2-4*det cancellation.
        check(schurRadius(p,s)==.6,"nonnormal_defective_root_exact");
        check(eq(schurRadius(C(.6,0),C(0,0)),.6),"schur_real_diagonal");
        check(eq(schurRadius(C(-.6,-1),C(0,1)),.6),"schur_negative_nonnormal");
        const double disjointS=1.01;
        check(eq(schurRadius(C(.6,-1),C(0,disjointS)),
                 .6+std::sqrt(disjointS*disjointS-1)),
              "schur_real_split_pair");
        const double innerS=.99;
        check(eq(schurRadius(C(.6,-1),C(0,innerS)),
                 std::hypot(.6,std::sqrt(1-innerS*innerS))),
              "schur_complex_pair");
        const Tangent j{{.6,0},{0,0},true};
        check(eq(quadraticLyapunovGain(j),std::pow(.6,3)),"lyapunov_cubic_telescoping_gain");
        check(eq(quadraticLyapunovGain({{0,1},{0,0},true}),1),"lyapunov_rotation_boundary");
        // Identity P2-Jt P2 J = I-(J^3)t J^3 on two nontrivial real-linear maps.
        for(Tangent t:{Tangent{{.31,.24},{.17,-.05},true},
                        Tangent{{-.6,.31},{.15,.2},true}}){
            const auto f=[](Tangent u,C x){return u.p*x+u.s*std::conj(x);};
            const Tangent t2=compose(t,t),t3=compose(t,t2);
            for(C v:{C(1,0),C(0,1),C(.33,-.8)}){
                const C jv=f(t,v),j2v=f(t2,v),j3v=f(t3,v);
                const double e=std::norm(v)+std::norm(jv)+std::norm(j2v);
                const C j4v=f(t3,jv);
                const double eAfter=std::norm(jv)+std::norm(j2v)+std::norm(j3v);
                check(eq(e-eAfter,std::norm(v)-std::norm(j3v),1e-10)&&phaseFinite(j4v),
                    "quadratic_energy_telescoping_exact");
            }
        }
        Nonnegative2 m{.3,.2,.1,.9,true};
        const double pr=perron(m);
        check(pr<1&&pr>=std::max(m.a,m.d),"echo_perron_positive_root");
        check(eq(pr,.5*(1.2+std::sqrt(.36+.08))),"echo_perron_closed_form");
        const auto m1=Nonnegative2{1.5,0,0,.4,true};
        const auto m2=Nonnegative2{.4,0,0,1.5,true};
        check(perron(m1)>1&&perron(m2)>1&&eq(perron(multiply(m2,m1)),.6),
            "two_step_subcritical_without_one_step_contraction");
        check(eq(perron(echoMajorant(.3,0,.9,0)),.3),"adaptive_has_no_independent_memory");
        check(eq(perron(echoMajorant(.3,.1,1.,1)),1.),"echo_rho_one_cannot_contract_memory");
        check(eq(beltramiThreshold({1,0},{.2,0}),.5),"beltrami_K_less_3");
        check(beltramiThreshold({.2,0},{1,0})>1,"beltrami_orientation_reversal");
        check(std::isnan(beltramiThreshold({},{})),"beltrami_zero_differential_uncomputed");
        check(eq(halfRelaxedGain({-.9,0},{.1,0}),.1)&&
              rates({-.9,0},{.1,0}).upper>=1,"half_relaxed_map_distinct_from_native");
        check(eq(halfRelaxedGain({1,0},{}),1),"half_relaxed_identity_boundary");
        check(eq(memoryDiscrepancy(C(.3,.2),C(.3,.2),{}),0),"memory_perfect_alignment");
        check(eq(halfStepDefect({.3,.2},{.2,.1},{.3,.2},{.2,.1},1,0,.85,PhaseSettings{}),0),
            "zero_eta_semigroup_defect_is_exactly_zero");
    }
    PhaseSettings s;
    s.anchor={.31,-.19};s.epsilon=.17;s.q=.59;s.rho=.935;
    s.dt=.22;s.iterations=12;s.escapeRadius=50;s.memoryTime=1.75;
    const C raw{.48,.13};
    for(int mode=0;mode<2;++mode){
        const C z=phaseDomainSeed(raw,s),mem=z-s.anchor;
        const double eta=s.epsilon*s.dt,rho=phaseRho(s);
        const auto step=gravity::differentialStep(z,mem,mode,eta,rho,s);
        check(step.result.valid&&step.differentialValid,"native_phase_kick_and_differential_valid");
        if(step.result.valid&&step.differentialValid){
            const double sec=axisSecantGain(z,mem,mode,eta,rho,s);
            check(std::isfinite(sec)&&sec>=0,"two_axis_finite_secant_defined");
            const double h=1e-6;
            const C xr=gravity::differentialStep(z+C(h,0),mem,mode,eta,rho,s).result.value;
            const C xl=gravity::differentialStep(z-C(h,0),mem,mode,eta,rho,s).result.value;
            check(eqC((xr-xl)/(2*h),step.dz+step.dzbar,1e-6),
                "secant_differential_matches_native_x_derivative");
            const double hd=halfStepDefect(z,mem,step.result.value,step.memory,mode,eta,rho,s);
            check(std::isfinite(hd)&&hd>=0,"finite_half_step_defect");
        }
        int validCount=0;
        for(int kind=0;kind<10;++kind){
            const auto d=evaluate(raw,mode,s,kind);
            check(!d.valid||phaseFinite(d.value),"diagnostics_finite_or_uncomputed");
            if(d.valid){++validCount;
                check(d.samples>0&&d.samples<=d.accepted&&d.accepted<=d.expected,
                    "accepted_step_and_sample_accounting");
                check(d.value.real()>=-1.000000001&&d.value.real()<=1.000000001,
                    "normalized_signed_gate_range");
                const auto other=evaluate(raw,mode,s,kind);
                check(other.valid&&other.value==d.value&&other.samples==d.samples,
                    "deterministic_recomputation");
            }
        }
        check(validCount>=9,"ten_distinct_observable_coverage");
        auto timed=s;timed.timeEnabled=true;timed.timeHorizonOverride=120;timed.time=.49;
        const auto plan=phaseTimePlan(timed);
        for(int kind=0;kind<10;++kind){
            const auto d=evaluate(raw,mode,timed,kind);
            check(d.expected==plan.stepCount()&&d.accepted<=d.expected,
                "native_full_plus_fractional_time_steps");
            timed.time=0;
            const auto zero=evaluate(raw,mode,timed,kind);
            check(!zero.valid&&zero.expected==0&&zero.samples==0,
                "time_origin_uncomputed_not_fake_certificate");
            timed.time=.49;
        }
        auto fixed=s;fixed.epsilon=0;
        const auto schur=evaluate(raw,mode,fixed,0);
        const auto lyapunov=evaluate(raw,mode,fixed,1);
        const auto half=evaluate(raw,mode,fixed,5);
        const auto resolution=evaluate(raw,mode,fixed,9);
        check(schur.valid&&eq(schur.value.real(),0)&&
              lyapunov.valid&&eq(lyapunov.value.real(),0)&&
              half.valid&&eq(half.value.real(),0),"identity_map_exact_noncontractive_boundary");
        check(resolution.valid&&eq(resolution.value.real(),1),
            "zero_kick_has_exact_zero_step_refinement_defect");
        for(int kind=0;kind<10;++kind){
            int count=0;
            for(int y=0;y<7;++y)for(int x=0;x<9;++x){
                const C label{-1.+2.4*(x+.5)/9.,-.8+2.*(y+.5)/7.};
                if(evaluate(label,mode,s,kind).valid)++count;
            }
            check(count>0,"nonempty_spatial_render_domain");
        }
    }
    {
        std::set<std::string> ids;
        for(int gen=56;gen<=65;++gen){
            const auto s=amp::defaults(26,gen);
            ids.insert(qftmain::stableId(gen));
            check(qftmain::valid(s)&&s.generation==gen,"native_registered_identity");
        }
        check(ids.size()==10&&qftmain::FieldCount==65,"ten_new_distinct_ids");
        auto s=amp::defaults(26,56);s.qftTimeEnabled=true;s.qftTime=.47;
        check(qftmain::settings(s,100,70,false).view.observable==55,
            "new_field_56_routed_to_observable_55");
        s.generation=65;
        check(qftmain::settings(s,100,70,false).view.observable==64,
            "new_field_65_routed_to_observable_64");
        const auto entries=catalogue::builtins();
        check(entries.size()==506,"catalogue_506_entries");
        check(entries.back().id==qftmain::stableId(65)&&entries.back().generation==65,
            "last_identity_stable");
    }
    out<<"QFT_SUBCRITICAL_NEXT_TEN_TEST="<<(pass?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
    return pass;
}
} // namespace qft::subcritical_next
