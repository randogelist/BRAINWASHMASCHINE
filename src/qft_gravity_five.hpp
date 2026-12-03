#pragma once
#include "qft_phase.hpp"
#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>

// Five linearized-gravity-inspired diagnostics of the existing finite QFT kick.
// No gravitational field equation is added.  The local planar differential is
// decomposed into its complex Wirtinger parts.  dF/d(conj z) is the symmetric
// trace-free (spin-2) component of the real 2x2 Jacobian, analogous to the two
// plus/cross shear polarizations used in linearized gravity.
namespace qft::gravity {
struct DifferentialStep {
    KickResult result{};
    C memory{}, dz{}, dzbar{};
    bool differentialValid=false;
};

// Differentiate the one-step z map with respect to the current planar label z,
// holding the incoming echo-memory coordinate fixed.  The echo update itself is
// included, so g=A*z+B with A=1-rho.  Adaptive mode has A=1.
inline DifferentialStep differentialStep(C z,C oldMemory,int mode,double eta,double rho,
                                         const PhaseSettings& s) {
    DifferentialStep out;
    const C relative=z-s.anchor;
    const double A=mode==1?1-rho:1;
    out.memory=mode==1?phaseMemory(oldMemory,relative,rho):relative;
    out.result=kick(z,out.memory,eta,s);
    if(!out.result.valid)return out;

    const double q=phaseQ(s.q);
    const double root=std::sqrt(1-q);
    const double b=std::sqrt(q)/std::sqrt(1-q*q);
    const C rotation=phaseUnit(s.drivePhase),conjugateRotation=std::conj(rotation);
    const C g=rotation*out.memory,cg=std::conj(g);
    const C source=s.sourceGain*phaseUnit(s.sourcePhase);
    const C cubic=s.cubicGain*phaseUnit(s.cubicPhase);
    const C conjugateChannel=s.conjugateGain*phaseUnit(s.conjugatePhase);
    const C den=C(1,0)-(eta*s.poleGain/root)*cg*z;
    const C num=z+eta*s.linearGain*root*g-
        eta*s.quadraticGain*b*cg*z*z+
        eta*(source+cubic*z*z*z+conjugateChannel*std::conj(z));
    const C den2=den*den;
    if(std::norm(den2)==0||!phaseFinite(den2))return out;

    const C dgdz=rotation*A,dcgdbar=conjugateRotation*A;
    const C nz=C(1,0)+eta*s.linearGain*root*dgdz-
        2*eta*s.quadraticGain*b*cg*z+3*eta*cubic*z*z;
    const C nb=-eta*s.quadraticGain*b*dcgdbar*z*z+eta*conjugateChannel;
    const C dzden=-(eta*s.poleGain/root)*cg;
    const C dbden=-(eta*s.poleGain/root)*dcgdbar*z;
    const C quotientDz=(nz*den-num*dzden)/den2;
    const C quotientDzbar=(nb*den-num*dbden)/den2;
    const C multiplier=s.stepRelaxation*phaseUnit(s.incrementPhase);
    out.dz=C(1,0)-multiplier+multiplier*quotientDz;
    out.dzbar=multiplier*quotientDzbar;
    out.differentialValid=phaseFinite(out.dz)&&phaseFinite(out.dzbar);
    return out;
}

struct Diagnostics {
    C z{},memory{},spin2Shear{},quantumMetricLock{},memoryCurvature{},polarizationTransport{};
    double tidalEnergy=0;
    int accepted=0,differentials=0,transportSamples=0,escaped=-1;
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
    C previousShear{};bool havePrevious=false;
    for(int k=0;k<steps;++k){
        const bool partial=s.timeEnabled&&k==fullSteps;
        const double eta=s.timeEnabled?(partial?plan.partialEta:plan.fullEta):
            s.epsilon*(s.matchedStep?s.dt:1.0);
        const double rho=s.timeEnabled?(partial?plan.partialRho:plan.fullRho):phaseRho(s);
        const C relative=out.z-s.anchor;
        const auto step=differentialStep(out.z,out.memory,mode,eta,rho,s);
        out.memory=step.memory;out.z=step.result.value;
        if(!step.result.valid||std::abs(out.z-s.anchor)>s.escapeRadius){
            out.escaped=k+1;break;
        }
        ++out.accepted;
        if(!step.differentialValid){havePrevious=false;continue;}

        // Bounded spin-2 representative.  The denominator preserves phase and
        // prevents pole-adjacent derivatives from dominating finite averages.
        const double scale=1+std::abs(step.dz)+std::abs(step.dzbar);
        const C shear=step.dzbar/scale;
        if(!phaseFinite(shear)){havePrevious=false;continue;}
        const C radialFrame=std::conj(relative)*std::conj(relative)/(.04+std::norm(relative));
        const C memoryFrame=std::conj(out.memory)*std::conj(out.memory)/(.04+std::norm(out.memory));
        out.spin2Shear+=shear;
        out.tidalEnergy+=std::norm(shear);
        out.quantumMetricLock+=shear*radialFrame;
        out.memoryCurvature+=shear*memoryFrame;
        if(havePrevious){
            out.polarizationTransport+=std::conj(previousShear)*shear;
            ++out.transportSamples;
        }
        previousShear=shear;havePrevious=true;++out.differentials;
    }
    return out;
}
inline double average(double sum,int n){return n>0?sum/n:0;}
inline C average(C sum,int n){return n>0?sum/double(n):C{};}
} // namespace qft::gravity
