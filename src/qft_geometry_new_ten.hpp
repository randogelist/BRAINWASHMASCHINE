#pragma once
#include "qft_quantum_geometry_ten.hpp"
#include "qg_ten_reference.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <vector>

// FRAKTALFAKTUR QG 477..486 / conditional finite-map algebra.
// All native orbit, partial-time, domain and Adaptive/Echo update operations
// are inherited unchanged. This module computes observables only.
// No physical spin-two quantization, SU(2) gauge field or Einstein equation.
namespace qft::geometry_new_ten {
using Q=qgten::Qubit;
using V=qgten::Vec;
inline constexpr double SpatialH=.01;
inline constexpr double ExcisionH=.015;
inline constexpr double ExcisionRatio=.5;
inline constexpr double OscillatorOmega=1.5;
inline constexpr double OscillatorCoupling=.8;
inline constexpr double VortexRadius=.02;

struct Trace {
    C z{},memory{},p{},s{};
    Q last{};
    bool complete=false,hasDerivative=false,oscillatorValid=true;
    int accepted=0,steps=0,escaped=-1,samples=0;
    C sum{};
    qgten::MonodromyStream monodromy{};
    qgten::Oscillator oscillator{{},{},true};
};

// Shared binary64 input step schedule. No independent orbit-time arithmetic.
inline Trace trace(C rawSeed,int mode,const PhaseSettings& input,int diagnostic) {
    Trace out;
    if(mode<0||mode>1)return out;
    PhaseSettings s=input;
    out.z=phaseDomainSeed(rawSeed,s);
    if(!phaseFinite(out.z))return out;
    out.memory=out.z-s.anchor;
    PhaseTimePlan plan;
    int fullSteps=0;
    if(s.timeEnabled){plan=phaseTimePlan(s);out.steps=plan.stepCount();fullSteps=plan.fullSteps;}
    else {if(!s.matchedStep)s.continuousMemory=false;out.steps=std::max(1,s.iterations);}
    Q prev{},prev2{};
    int streak=0;
    for(int k=0;k<out.steps;++k){
        const bool partial=s.timeEnabled&&k==fullSteps;
        const double eta=s.timeEnabled?(partial?plan.partialEta:plan.fullEta):
            s.epsilon*(s.matchedStep?s.dt:1.0);
        const double rho=s.timeEnabled?(partial?plan.partialRho:plan.fullRho):phaseRho(s);
        const double interval=s.timeEnabled?(partial?plan.remainder:s.dt):
            (s.matchedStep?s.dt:1.0);
        const C oldZ=out.z,oldMemory=out.memory;
        const auto step=gravity::differentialStep(oldZ,oldMemory,mode,eta,rho,s);
        if(!step.result.valid||!phaseFinite(step.result.value)||
           std::abs(step.result.value-s.anchor)>s.escapeRadius){
            out.escaped=k+1;out.hasDerivative=false;break;
        }
        out.z=step.result.value;out.memory=step.memory;
        ++out.accepted;
        const C dr=out.z-oldZ,dm=out.memory-oldMemory;
        if(diagnostic==4){ // 481: actual post-update memory increment.
            const auto t=qgten::memoryTorsion(oldZ,out.z,oldMemory,out.memory);
            if(t.valid){out.sum+=C(t.normalized,std::tanh(t.orientedArea));++out.samples;}
            continue;
        }
        const Q state=step.differentialValid?qgten::qubit(step.dz,step.dzbar):Q{};
        out.hasDerivative=state.valid;
        out.last=state;
        if(state.valid){out.p=step.dz;out.s=step.dzbar;}
        if(!state.valid){
            streak=0;prev={};prev2={};out.monodromy.reset();
            if(diagnostic==8)out.oscillatorValid=false;
            continue;
        }
        if(diagnostic==3){ // 480: O(1) bounded-history monodromy.
            out.monodromy.push(state);
        }else if(diagnostic==5 && streak>=1){ // 482: oriented SU(2) commutator.
            const auto c=qgten::commutator(prev,state);
            if(c.valid){out.sum+=C(c.generator.z,std::hypot(c.generator.x,c.generator.y));++out.samples;}
        }else if(diagnostic==6 && streak>=2){ // 483: cubic chirality.
            const auto c=qgten::chirality(prev2,prev,state);
            if(c.valid){out.sum+=C(c.value,0);++out.samples;}
        }else if(diagnostic==7){ // 484: three genuine phases; undefined dm remains UNCOMPUTED.
            const auto c=qgten::clockFromFrame(qgten::spin2(state),dr,dm);
            if(c.valid){out.sum+=C(c.defect/9.0,0);++out.samples;}
        }else if(diagnostic==8){ // 485: independent piecewise-constant forced oscillator.
            if(out.oscillatorValid){
                out.oscillator=qgten::oscillatorStep(out.oscillator,OscillatorOmega,
                    OscillatorCoupling,qgten::spin2(state),interval);
                out.oscillatorValid=out.oscillator.valid;
            }
        }
        prev2=prev;prev=state;streak=std::min(streak+1,2);
    }
    out.complete=(out.accepted==out.steps&&out.escaped==-1);
    return out;
}

struct Diagnostic {
    C value{};
    bool valid=false;
    int samples=0;
    qgten::Winding winding{};
    double polar=0; // Caustic rank defect (479)
};
inline Diagnostic make(C value,int samples){return {value,phaseFinite(value),samples,{},{}};}
inline Q finalQubit(C rawSeed,int mode,const PhaseSettings& s){
    const auto path=trace(rawSeed,mode,s,0);
    return path.complete&&path.hasDerivative?path.last:Q{};
}
inline Diagnostic evaluate(C rawSeed,int mode,const PhaseSettings& s,int diagnostic) {
    if(diagnostic<0||diagnostic>=10)return {};
    if(diagnostic==0){ // 477: positive square holonomy (exact finite loop).
        const C h(SpatialH,0),iv(0,SpatialH);
        const std::array<Q,4> q{{finalQubit(rawSeed,mode,s),
            finalQubit(rawSeed+h,mode,s),finalQubit(rawSeed+h+iv,mode,s),
            finalQubit(rawSeed+iv,mode,s)}};
        const auto w=qgten::berry(q);
        return w.valid?make(w.value-C(1,0),4):Diagnostic{};
    }
    if(diagnostic==1){ // 478: central discrete tangent Fisher/Berry pair.
        const Q center=finalQubit(rawSeed,mode,s);
        const C dx(SpatialH,0),dy(0,SpatialH);
        const Q xp=finalQubit(rawSeed+dx,mode,s),xm=finalQubit(rawSeed-dx,mode,s);
        const Q yp=finalQubit(rawSeed+dy,mode,s),ym=finalQubit(rawSeed-dy,mode,s);
        if(!center.valid||!xp.valid||!xm.valid||!yp.valid||!ym.valid)return {};
        const V hx=(1/(2*SpatialH))*(qgten::bloch(xp)-qgten::bloch(xm));
        const V hy=(1/(2*SpatialH))*(qgten::bloch(yp)-qgten::bloch(ym));
        const auto f=qgten::fisher(qgten::bloch(center),hx,hy);
        return f.valid?make(C(f.flux,std::sqrt(f.det)),5):Diagnostic{};
    }
    if(diagnostic==9){ // 486: f(seed+s,t) along real seed direction.
        const Q q0=finalQubit(rawSeed,mode,s);
        const Q qh=finalQubit(rawSeed+C(ExcisionH,0),mode,s);
        const Q q1=finalQubit(rawSeed+C(ExcisionH*ExcisionRatio,0),mode,s);
        const Q q2=finalQubit(rawSeed+C(ExcisionH*ExcisionRatio*ExcisionRatio,0),mode,s);
        if(!q0.valid||!qh.valid||!q1.valid||!q2.valid)return {};
        const auto e=qgten::excise(qgten::spin2(q0),qgten::spin2(qh),
            qgten::spin2(q1),qgten::spin2(q2),ExcisionRatio,ExcisionH);
        if(!e.valid)return {};
        const double magnitude=std::abs(e.thirdSignal);
        return make(e.thirdSignal/(1+magnitude),4);
    }
    const auto t=trace(rawSeed,mode,s,diagnostic);
    if(diagnostic==2){ // 479: rank loss, spin-2 direction and optional polygon degree.
        if(!t.hasDerivative||!t.complete)return {};
        const auto c=qgten::caustic(t.p,t.s);
        if(!c.valid)return {};
        Diagnostic d=make(c.c,1);d.polar=c.z;
        // Optional winding only near the caustic. Explicit polygonal degree,
        // never a claim about an unsampled continuous-loop winding.
        if(std::abs(c.z)<.12){
            constexpr int K=8;
            std::vector<C> ring;ring.reserve(K);
            bool allValid=true;
            for(int i=0;i<K;++i){
                const double a=(2*Pi*i)/K;
                const auto q=finalQubit(rawSeed+std::polar(VortexRadius,a),mode,s);
                if(!q.valid){allValid=false;break;}
                ring.push_back(qgten::spin2(q));
            }
            if(allValid)d.winding=qgten::polygonWinding(ring);
        }
        return d;
    }
    if(diagnostic==3){ // 480
        const auto w=t.monodromy.value();
        return w.valid?make(w.value-C(1,0),t.monodromy.length):Diagnostic{};
    }
    if(diagnostic>=4&&diagnostic<=7){ // 481..484: per accepted interval average.
        return t.samples>0?make(t.sum/double(t.samples),t.samples):Diagnostic{};
    }
    if(diagnostic==8){ // 485: causal H starts from exactly zero.
        if(!t.oscillatorValid)return {};
        const C h=t.oscillator.h;
        if(!phaseFinite(h))return {};
        return make(h/(1+std::abs(h)),t.accepted);
    }
    return {};
}
} // namespace qft::geometry_new_ten
