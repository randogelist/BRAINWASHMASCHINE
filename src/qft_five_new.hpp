#pragma once
#include "qft_phase.hpp"
#include <array>
#include <cmath>
#include <complex>
#include <limits>

// Five new diagnostics of the same finite adaptive/echo QFT kick. The
// diagnostics accumulate only bounded scalar/complex observables; no particles,
// persistent trajectories, or extra rendered state are introduced.
// The static and timed update contracts are identical to qft::portrait.
namespace qft::five {
struct Diagnostics {
    C z{}, memory{}, interference{};
    int accepted=0, escaped=-1, returns=0;
    double winding=0, torque=0, action=0, recurrence=0;
};
inline Diagnostics evaluate(C seed,int mode,const PhaseSettings& input) {
    Diagnostics out;out.z=seed;out.memory=seed-input.anchor;
    if(mode<0||mode>1)return out;
    PhaseSettings s=input;
    int steps=0,fullSteps=0;
    PhaseTimePlan plan;
    if(s.timeEnabled){
        plan=phaseTimePlan(s);steps=plan.stepCount();fullSteps=plan.fullSteps;
    }else{
        if(!s.matchedStep)s.continuousMemory=false;
        steps=std::max(1,s.iterations);
    }
    // Only four immediately preceding local iterates are required for the
    // r_(k+4)-r_k recurrence; nothing is stored between pixels/frames.
    std::array<C,4> previous{seed-input.anchor,seed-input.anchor,
                             seed-input.anchor,seed-input.anchor};
    for(int k=0;k<steps;++k){
        const bool partial=s.timeEnabled&&k==fullSteps;
        const double eta=s.timeEnabled?(partial?plan.partialEta:plan.fullEta):
            s.epsilon*(s.matchedStep?s.dt:1.0);
        const double rho=s.timeEnabled?(partial?plan.partialRho:plan.fullRho):phaseRho(s);
        const C before=out.z-s.anchor;
        out.memory=mode==1?phaseMemory(out.memory,before,rho):before;
        const KickResult kickResult=kick(out.z,out.memory,eta,s);
        out.z=kickResult.value;
        if(!kickResult.valid || std::abs(out.z-s.anchor)>s.escapeRadius){
            out.escaped=k+1;break;
        }
        const C after=out.z-s.anchor, delta=after-before;
        const double a=std::abs(before),b=std::abs(after),move=std::abs(delta);
        // An unchanged orbit has exactly zero winding. In particular,
        // Im(conj(r)*r) need not be bitwise zero after complex multiplication
        // on every native compiler, so do not call atan2 for a zero displacement.
        if(move>0&&a>1e-10&&b>1e-10){
            const C direction=std::conj(before)*after;
            out.winding+=std::atan2(direction.imag(),direction.real());
        }
        const double interaction=std::abs(out.memory)*move;
        out.torque+=(std::conj(out.memory)*delta).imag()/(.03+interaction);
        out.interference+=std::conj(before)*delta/(.03+a*move);
        out.action+=std::log1p(move/(.05+a));
        if(k>=3){
            const C reference=previous[std::size_t(k+1)%4];
            out.recurrence+=std::exp(-5*std::abs(after-reference)/(.05+b));
            ++out.returns;
        }
        previous[std::size_t(k+1)%4]=after;
        ++out.accepted;
    }
    return out;
}
inline double average(double sum,int n){return n>0?sum/n:0;}
inline C average(C sum,int n){return n>0?sum/double(n):C{};}
} // namespace qft::five
