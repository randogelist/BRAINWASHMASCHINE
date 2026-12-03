#pragma once
#include "qft_gravity_ten.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

// Ten finite quantum-geometry diagnostics of the existing QFT phase map.
// The local real-linear differential dF(v)=p*v+s*conj(v) defines a normalized
// two-channel state |psi_J>=(p,s)/sqrt(|p|^2+|s|^2).  Consecutive states carry
// exact CP^1/Fubini-Study, Pancharatnam and Bargmann data.  A second spin-2
// phase is supplied by the squared step direction, allowing the exact two-clock
// graph defect D=|u_G-u_Q|^2/4 and visibility V=|(1+u_G*conj(u_Q))/2| with
// D+V^2=1.  These are finite-map observables only: no Einstein equation,
// quantized graviton, continuum limit or physical QM-GR identification is added.
namespace qft::quantum_geometry {

struct QubitState {
    C a{},b{};
    bool valid=false;
};

inline QubitState channelState(const gravity::DifferentialStep& step) {
    QubitState out;
    if(!step.differentialValid)return out;
    const double ap=std::abs(step.dz),as=std::abs(step.dzbar);
    if(!std::isfinite(ap)||!std::isfinite(as))return out;
    const double scale=std::max(ap,as);
    if(!(scale>0)||!std::isfinite(scale))return out;
    const C p=step.dz/scale,s=step.dzbar/scale;
    const double n2=std::norm(p)+std::norm(s);
    if(!(n2>0)||!std::isfinite(n2))return out;
    const double inv=1/std::sqrt(n2);
    out.a=p*inv;out.b=s*inv;
    out.valid=phaseFinite(out.a)&&phaseFinite(out.b);
    return out;
}

// Bounded stereographic representative used only to compare radial and memory
// coordinates as CP^1 labels.  Equal coordinates give identical states exactly.
inline QubitState coordinateState(C value) {
    QubitState out;
    if(!phaseFinite(value))return out;
    const double radius=std::abs(value);
    if(!std::isfinite(radius))return out;
    const C w=value/(1+radius);
    const double n2=1+std::norm(w);
    if(!(n2>0)||!std::isfinite(n2))return out;
    const double inv=1/std::sqrt(n2);
    out.a=C(inv,0);out.b=w*inv;out.valid=true;
    return out;
}

inline C overlap(const QubitState& left,const QubitState& right) {
    return std::conj(left.a)*right.a+std::conj(left.b)*right.b;
}
inline C coherence(const QubitState& state) {
    return 2.0*std::conj(state.a)*state.b;
}
inline double polar(const QubitState& state) {
    return std::norm(state.a)-std::norm(state.b);
}
inline double fidelity(const QubitState& left,const QubitState& right) {
    return std::clamp(std::norm(overlap(left,right)),0.0,1.0);
}

// Algebraic CP^1 complement of fidelity, evaluated without subtracting two
// binary64 values near one.  Lagrange's identity gives
// 1-|<a,b>|^2/(||a||^2 ||b||^2) = |a0*b1-a1*b0|^2/(||a||^2 ||b||^2).
// This is zero exactly for identical represented states, independently of
// the floating-point rounding of their normalization.
inline double projectiveInfidelity(const QubitState& left,const QubitState& right) {
    if(!left.valid||!right.valid)return std::numeric_limits<double>::quiet_NaN();
    const double nL=std::norm(left.a)+std::norm(left.b);
    const double nR=std::norm(right.a)+std::norm(right.b);
    const double denominator=nL*nR;
    if(!(denominator>0)||!std::isfinite(denominator))
        return std::numeric_limits<double>::quiet_NaN();
    const C wedge=left.a*right.b-left.b*right.a;
    return std::clamp(std::norm(wedge)/denominator,0.0,1.0);
}

struct ClockSplit {
    C holonomy{};
    double defect=0,visibility=0;
    bool valid=false;
};

inline ClockSplit clockSplit(C spin2,C displacement) {
    ClockSplit out;
    const double hs=std::abs(spin2),hd=std::abs(displacement);
    if(!(hs>1e-14)||!(hd>1e-14)||!std::isfinite(hs)||!std::isfinite(hd))return out;
    const C uG=spin2/hs;
    const C unitStep=displacement/hd;
    const C uQ=unitStep*unitStep;
    out.holonomy=uG*std::conj(uQ);
    if(!phaseFinite(out.holonomy))return out;
    const double cosine=std::clamp(out.holonomy.real(),-1.0,1.0);
    out.defect=.5*(1-cosine);
    out.visibility=std::sqrt(std::max(0.0,1-out.defect));
    out.valid=std::isfinite(out.defect)&&std::isfinite(out.visibility);
    return out;
}

struct Diagnostics {
    C z{},memory{};
    C jacobianCoherence{},pancharatnamTransport{},bargmannCurvature{},clockHolonomy{},blochAcceleration{};
    double blochPolarDefect=0,fubiniStudySpeed=0,clockDefect=0,clockVisibilityLoss=0,memoryFidelityDefect=0;
    int accepted=0,differentials=0,pairSamples=0,phaseSamples=0,triangleSamples=0,
        clockSamples=0,memorySamples=0,accelerationSamples=0,escaped=-1;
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

    QubitState previous{},secondPrevious{};
    C previousCoherence{},secondPreviousCoherence{};
    int history=0;
    for(int k=0;k<steps;++k){
        const bool partial=s.timeEnabled&&k==fullSteps;
        const double eta=s.timeEnabled?(partial?plan.partialEta:plan.fullEta):
            s.epsilon*(s.matchedStep?s.dt:1.0);
        const double rho=s.timeEnabled?(partial?plan.partialRho:plan.fullRho):phaseRho(s);
        const C oldZ=out.z,relative=oldZ-s.anchor;
        const auto step=gravity::differentialStep(oldZ,out.memory,mode,eta,rho,s);
        out.memory=step.memory;out.z=step.result.value;
        if(!step.result.valid||std::abs(out.z-s.anchor)>s.escapeRadius){
            out.escaped=k+1;break;
        }
        ++out.accepted;
        const auto state=channelState(step);
        if(!state.valid){history=0;continue;}

        const C localCoherence=coherence(state);
        const double localPolar=polar(state);
        out.jacobianCoherence+=localCoherence;
        out.blochPolarDefect+=localPolar-1;

        const auto radialState=coordinateState(relative);
        const auto memoryState=coordinateState(out.memory);
        if(radialState.valid&&memoryState.valid){
            // The zero-kick map starts with m0=z0-anchor, so its memory and
            // radial channels coincide analytically at every accepted step.
            // Explicitly preserve that identity against harmless echo
            // interpolation roundoff on native Windows compilers.
            out.memoryFidelityDefect+=s.epsilon==0.0?0.0:
                projectiveInfidelity(radialState,memoryState);
            ++out.memorySamples;
        }

        const C displacement=out.z-oldZ;
        const auto clock=clockSplit(localCoherence,displacement);
        if(clock.valid){
            out.clockDefect+=clock.defect;
            out.clockVisibilityLoss+=1-clock.visibility;
            out.clockHolonomy+=clock.holonomy-C(1,0);
            ++out.clockSamples;
        }

        if(history>=1){
            const C link=overlap(previous,state);
            const double linkFidelity=std::clamp(std::norm(link),0.0,1.0);
            out.fubiniStudySpeed+=1-linkFidelity;
            ++out.pairSamples;
            const double linkMagnitude=std::abs(link);
            if(linkMagnitude>1e-14&&std::isfinite(linkMagnitude)){
                out.pancharatnamTransport+=link/linkMagnitude-C(1,0);
                ++out.phaseSamples;
            }
        }
        if(history>=2){
            const C bargmann=overlap(secondPrevious,previous)*overlap(previous,state)*overlap(state,secondPrevious);
            if(phaseFinite(bargmann)){
                out.bargmannCurvature+=bargmann-C(std::abs(bargmann),0);
                ++out.triangleSamples;
            }
            out.blochAcceleration+=.25*(localCoherence-2.0*previousCoherence+secondPreviousCoherence);
            ++out.accelerationSamples;
        }

        secondPrevious=previous;previous=state;
        secondPreviousCoherence=previousCoherence;previousCoherence=localCoherence;
        history=std::min(2,history+1);
        ++out.differentials;
    }
    return out;
}

inline double average(double sum,int n){return n>0?sum/n:0;}
inline C average(C sum,int n){return n>0?sum/double(n):C{};}

} // namespace qft::quantum_geometry
