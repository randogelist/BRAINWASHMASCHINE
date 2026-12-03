#pragma once
#include "../src/amp_core.hpp"
#include "../src/qft_subcritical_ten.hpp"
#include "../src/catalogue.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <set>
#include <string>
#include <cstdint>

namespace qft::subcritical_ten {
inline bool runTests(std::ostream& out) {
    int checks=0;bool pass=true;
    const auto check=[&](bool ok,const char* name){++checks;if(!ok){pass=false;out<<"QFT_SUBCRITICAL_TEN_FAIL="<<name<<'\n';}};
    const auto approx=[](double a,double b,double tol=1e-9){return std::isfinite(a)&&std::isfinite(b)&&
        std::abs(a-b)<=tol*std::max({1.,std::abs(a),std::abs(b)});};
    const auto approxC=[&](C a,C b,double tol=1e-9){return approx(a.real(),b.real(),tol)&&approx(a.imag(),b.imag(),tol);};
    {
        const Rates r=rates({1.2,0},{.4,0});
        check(r.valid&&approx(r.upper,1.6)&&approx(r.lower,.8)&&approx(r.determinant,1.28),
            "exact_singular_values_and_oriented_area");
        check(approx(margin(.6),.25)&&approx(margin(1),0)&&approx(margin(2),-1./3.),
            "threshold_margin_sign");
        const Tangent a{{.7,.3},{.2,-.11},true},b{{.5,-.8},{.12,.3},true};
        const auto ab=compose(b,a);
        const C v{-.17,.23};
        const auto f=[](Tangent t,C x){return t.p*x+t.s*std::conj(x);};
        check(ab.valid&&approxC(f(ab,v),f(b,f(a,v))),"real_linear_cocycle_exact_composition");
        const C c=spinTwo(a.p,a.s);
        check(std::norm(c)<=1+1e-12,"spin2_normalization");
        const double g=echoBound(.2,.1,.4,.5);
        check(approx(g,.7),"echo_block_weighted_small_gain");
        // One step of a full Echo perturbation is bounded in the announced norm.
        const C dz{.032,-.011},dm{-.022,.036};
        const auto mnorm=[](C x,C y){return std::max(std::abs(x),EchoWeight*std::abs(y));};
        const C dzo=.2*dz+.1*dm,dmo=.6*dz+.4*dm;
        check(mnorm(dzo,dmo)<=g*mnorm(dz,dm)+1e-12,"block_norm_inequality");
        check(approx(projectiveDrift({1,0},{0,0},{1,0},{0,0}),0)&&
              approx(projectiveDrift({1,0},{0,0},{0,0},{1,0}),1),
            "exact_projective_gram_determinant");
    }
    PhaseSettings s;
    s.anchor={.31,-.19};s.epsilon=.17;s.q=.59;s.rho=.935;
    s.dt=.22;s.iterations=12;s.escapeRadius=50;s.memoryTime=1.75;
    const C seed{.48,.13};
    for(int mode=0;mode<2;++mode){
        const auto expected=portrait(phaseDomainSeed(seed,s),mode,s);
        int validCount=0;
        for(int kind=0;kind<10;++kind){
            const auto d=evaluate(seed,mode,s,kind);
            check(!d.valid||phaseFinite(d.value),"finite_or_uncomputed");
            if(d.valid){++validCount;
                check(d.samples<=d.accepted&&d.accepted<=d.expected,
                    "sample_and_horizon_accounting");
                check(d.value.real()>=-1.00000001&&d.value.real()<=1.00000001,
                    "bounded_signed_subcritical_margin");
                const auto same=evaluate(seed,mode,s,kind);
                check(same.valid==d.valid&&same.value==d.value&&same.samples==d.samples,
                    "deterministic_field_recomputation");
            }
        }
        check(validCount>=8,"static_subcritical_coverage");
        auto timed=s;timed.timeEnabled=true;timed.timeHorizonOverride=120;timed.time=.48;
        const auto stepCount=phaseTimePlan(timed).stepCount();
        for(int kind=0;kind<10;++kind){
            const auto v=evaluate(seed,mode,timed,kind);
            check(v.expected==stepCount&&v.accepted<=v.expected,
                "native_fractional_time_plan");
        }
        timed.time=0;
        for(int kind=0;kind<10;++kind){
            const auto zero=evaluate(seed,mode,timed,kind);
            check(!zero.valid&&zero.expected==0&&zero.samples==0,
                "zero_time_uncomputed_not_false_certificate");
        }
        auto frozen=s;frozen.epsilon=0;
        const auto fixed=portrait(phaseDomainSeed(seed,frozen),mode,frozen);
        check(fixed.z==phaseDomainSeed(seed,frozen)&&fixed.m==phaseDomainSeed(seed,frozen)-frozen.anchor,
            "zero_kick_unchanged_physical_orbit");
        const auto local=evaluate(seed,mode,frozen,0),area=evaluate(seed,mode,frozen,4);
        check(local.valid&&local.value.real()==0&&area.valid&&area.value.real()==0,
            "identity_tangent_exact_threshold");
        const auto resolvent=evaluate(seed,mode,frozen,7);
        check(!resolvent.valid,"zero_kick_resolvent_not_falsely_subcritical");
        (void)expected;
    }
    {
        // Compare the exact derivative of the rational kick in *incoming memory*
        // against central real and imaginary perturbations of the old Echo state.
        PhaseSettings shaped=s;
        shaped.drivePhase=.34;shaped.linearGain=1.22;shaped.quadraticGain=.7;
        shaped.poleGain=1.1;shaped.stepRelaxation=.82;shaped.incrementPhase=-.19;
        shaped.sourceGain=.12;shaped.sourcePhase=.3;shaped.cubicGain=.09;
        shaped.cubicPhase=-.4;shaped.conjugateGain=.13;shaped.conjugatePhase=.17;
        const C z{.28,.09},oldMemory{.21,-.17};
        const double rho=.91,eta=.08,h=1e-6;
        const C updated=phaseMemory(oldMemory,z-shaped.anchor,rho);
        const auto exact=incomingEcho(z,updated,eta,rho,shaped);
        check(exact.valid,"full_echo_incoming_memory_differential_exists");
        const auto stepAt=[&](C perturb){
            return gravity::differentialStep(z,oldMemory+perturb,1,eta,rho,shaped).result.value;
        };
        const C dReal=(stepAt({h,0})-stepAt({-h,0}))/(2*h);
        const C dImag=(stepAt({0,h})-stepAt({0,-h}))/(2*h);
        check(exact.valid&&approxC(dReal,exact.p+exact.s,5e-7)&&
              approxC(dImag,C(0,1)*(exact.p-exact.s),5e-7),
              "full_echo_incoming_memory_derivative_central_difference");
        const auto noKick=incomingEcho(z,updated,0,rho,shaped);
        check(noKick.valid&&noKick.p==C{}&&noKick.s==C{},
            "zero_kick_echo_derivative_exact_zero");
    }
    {
        std::set<std::string> ids;
        for(int generation=46;generation<=55;++generation){
            const auto state=amp::defaults(26,generation);
            ids.insert(qftmain::stableId(generation));
            check(qftmain::valid(state)&&qftmain::stableId(generation)[0]!=0,
                "subcritical_native_catalogue_identity");
            check(state.generation==generation,"subcritical_identity_generation_stable");
        }
        check(ids.size()==10&&qftmain::FieldCount>=55,"ten_distinct_subcritical_entries");
        auto timed=amp::defaults(26,46);timed.qftTimeEnabled=true;timed.qftTime=.45;
        check(qftmain::valid(timed)&&qftmain::settings(timed,100,70,false).view.observable==45,
            "time_evolving_field_observable_routed");
        // Each field must supply some finite points over a bounded space sample.
        for(int kind=0;kind<10;++kind){
            int accepted=0;
            for(int y=0;y<8;++y)for(int x=0;x<12;++x){
                const C z{-1.+2.7*(x+.5)/12.,-.95+2.1*(y+.5)/8.};
                if(evaluate(z,1,s,kind).valid)++accepted;
            }
            check(accepted>0,"field_nonempty_spatial_domain");
        }
    }
    out<<"QFT_SUBCRITICAL_TEN_TEST="<<(pass?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
    return pass;
}
} // namespace qft::subcritical_ten
