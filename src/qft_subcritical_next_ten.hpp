#pragma once
#include "qft_subcritical_ten.hpp"
#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>

// QFT-SUB II, catalogue 497..506. Explicit finite-map gates; no claims of
// global contractivity, PDE regularity or physical quantum-gravity closure.
// This module observes exactly the existing F_eta and accepted finite-time
// plan; it does not change the QFT phase map or memory update.
namespace qft::subcritical_next {
using subcritical_ten::Tangent;
using subcritical_ten::Rates;
using subcritical_ten::rates;
using subcritical_ten::compose;
using subcritical_ten::margin;
using subcritical_ten::spinTwo;

struct Nonnegative2 {
    double a=0,b=0,c=0,d=0;
    bool valid=false;
};
inline Nonnegative2 multiply(Nonnegative2 later,Nonnegative2 earlier) {
    Nonnegative2 result;
    if(!later.valid||!earlier.valid)return result;
    result.a=later.a*earlier.a+later.b*earlier.c;
    result.b=later.a*earlier.b+later.b*earlier.d;
    result.c=later.c*earlier.a+later.d*earlier.c;
    result.d=later.c*earlier.b+later.d*earlier.d;
    result.valid=std::isfinite(result.a)&&std::isfinite(result.b)&&
        std::isfinite(result.c)&&std::isfinite(result.d);
    return result;
}
// Perron root for a nonnegative 2x2 matrix; equals its spectral radius.
// This is a bound for the coupled complex Echo tangent, not the exact
// spectral radius of the 4-dimensional real derivative.
inline double perron(Nonnegative2 m) {
    if(!m.valid||m.a<0||m.b<0||m.c<0||m.d<0)
        return std::numeric_limits<double>::quiet_NaN();
    const double discriminant=std::hypot(m.a-m.d,2*std::sqrt(m.b)*std::sqrt(m.c));
    return .5*(m.a+m.d+discriminant);
}
inline Nonnegative2 echoMajorant(double planar,double incoming,double rho,int mode) {
    Nonnegative2 m;
    if(!(planar>=0)||!std::isfinite(planar))return m;
    if(mode==0){m.a=planar;m.valid=true;return m;}
    if(mode!=1||!(rho>=0&&rho<=1)||!std::isfinite(rho)||
        !(incoming>=0)||!std::isfinite(incoming))return m;
    m.a=planar;m.b=incoming;m.c=1-rho;m.d=rho;m.valid=true;
    return m;
}
// Real spectrum of v -> p*v+s*conj(v): eigenvalues are
// Re(p) +/- sqrt(|s|^2-Im(p)^2).  In the nonreal branch their modulus
// is hypot(Re(p), sqrt(Im(p)^2-|s|^2)).
//
// Do NOT form trace^2-4*det: at repeated eigenvalues it subtracts two
// rounded quantities of similar magnitude and can manufacture a false
// positive discriminant, especially for nonnormal Schur-stable matrices.
inline double schurRadius(C p,C s) {
    const auto r=rates(p,s);
    if(!r.valid)return std::numeric_limits<double>::quiet_NaN();
    const double shear=std::abs(s),rotation=std::abs(p.imag());
    // Factored discriminant avoids subtracting rounded squared norms.
    const double split=(shear-rotation)*(shear+rotation);
    if(!std::isfinite(split))return std::numeric_limits<double>::quiet_NaN();
    if(split>=0)return std::abs(p.real())+std::sqrt(split);
    return std::hypot(p.real(),std::sqrt(-split));
}
// P_2=I+J^T J+(J²)^T J². Telescoping gives
// P_2-J^T P_2 J=I-(J³)^T J³. Therefore ||J³||<1 certifies a
// strictly dissipative quadratic metric for the frozen linearization.
inline double quadraticLyapunovGain(Tangent j) {
    if(!j.valid)return std::numeric_limits<double>::quiet_NaN();
    const auto j2=compose(j,j),j3=compose(j,j2);
    if(!j3.valid)return std::numeric_limits<double>::quiet_NaN();
    const auto r=rates(j3.p,j3.s);
    return r.valid?r.upper:std::numeric_limits<double>::quiet_NaN();
}
inline double beltramiThreshold(C p,C s) {
    const double a=std::abs(p),b=std::abs(s),sum=a+b;
    // 3*b/(a+b)<1 iff b/a<1/2 iff K=(a+b)/(a-b)<3.
    // Finite even for orientation reversing p=0,s!=0.
    if(!(sum>0)||!std::isfinite(sum))return std::numeric_limits<double>::quiet_NaN();
    return 3*b/sum;
}
inline double halfRelaxedGain(C p,C s) {
    // G=(id+F)/2 has dG(v)=((1+p)/2)*v+(s/2)*conj(v).
    const auto r=rates((C(1,0)+p)*.5,s*.5);
    return r.valid?r.upper:std::numeric_limits<double>::quiet_NaN();
}
// Probe two finite secants at one accepted state. The incoming memory is
// *held fixed*: in Echo the memory update of each perturbed z is nevertheless
// performed by differentialStep, matching the planar derivative convention.
// max(|d_xF|,|d_yF|)<1 is sampled-direction decay, NOT a Lipschitz proof.
inline double axisSecantGain(C z,C memory,int mode,double eta,double rho,
                             const PhaseSettings& s) {
    const double h=std::clamp(.004*(1.+std::abs(z-s.anchor)),1e-5,.05);
    auto at=[&](C offset){return gravity::differentialStep(z+offset,memory,mode,eta,rho,s).result;};
    const auto px=at(C(h,0)),mx=at(C(-h,0)),py=at(C(0,h)),my=at(C(0,-h));
    if(!px.valid||!mx.valid||!py.valid||!my.valid||
       !phaseFinite(px.value)||!phaseFinite(mx.value)||
       !phaseFinite(py.value)||!phaseFinite(my.value))
        return std::numeric_limits<double>::quiet_NaN();
    return std::max(std::abs(px.value-mx.value),std::abs(py.value-my.value))/(2*h);
}
inline double memoryDiscrepancy(C nextZ,C nextM,C anchor) {
    const C r=nextZ-anchor;
    const double den=1+std::abs(r)+std::abs(nextM);
    return den>0&&std::isfinite(den)?std::abs(nextM-r)/den:
        std::numeric_limits<double>::quiet_NaN();
}
// Diagnostic of a prescribed finite step and two half steps. The native
// map is not assumed to be a semigroup. For Echo the retention over the
// half interval is sqrt(rho), making the total retention rho.
inline double halfStepDefect(C z,C oldM,C fullZ,C fullM,int mode,
                             double eta,double rho,const PhaseSettings& s) {
    if(eta==0)return 0; // exact zero-kick identity avoids false rounding onset
    if(!(rho>=0&&rho<=1))return std::numeric_limits<double>::quiet_NaN();
    const double halfRho=std::sqrt(rho);
    const auto a=gravity::differentialStep(z,oldM,mode,.5*eta,halfRho,s);
    if(!a.result.valid||!phaseFinite(a.result.value))
        return std::numeric_limits<double>::quiet_NaN();
    const auto b=gravity::differentialStep(a.result.value,a.memory,mode,.5*eta,halfRho,s);
    if(!b.result.valid||!phaseFinite(b.result.value))
        return std::numeric_limits<double>::quiet_NaN();
    const double numerator=std::abs(fullZ-b.result.value)+.5*std::abs(fullM-b.memory);
    const double denominator=1+std::abs(fullZ-s.anchor)+
        std::abs(b.result.value-s.anchor)+.5*(std::abs(fullM)+std::abs(b.memory));
    return denominator>0&&std::isfinite(denominator)?numerator/denominator:
        std::numeric_limits<double>::quiet_NaN();
}
struct Diagnostic {
    C value{};
    bool valid=false,fullHorizon=false,subcritical=false;
    int samples=0,accepted=0,expected=0;
    double peak=0;
};
inline Diagnostic evaluate(C rawSeed,int mode,const PhaseSettings& input,int kind) {
    Diagnostic out;
    if(mode<0||mode>1||kind<0||kind>=10)return out;
    PhaseSettings s=input;
    C z=phaseDomainSeed(rawSeed,s);
    if(!phaseFinite(z))return out;
    C memory=z-s.anchor;
    PhaseTimePlan plan;int fullSteps=0;
    if(s.timeEnabled){plan=phaseTimePlan(s);out.expected=plan.stepCount();fullSteps=plan.fullSteps;}
    else{if(!s.matchedStep)s.continuousMemory=false;out.expected=std::max(1,s.iterations);}
    C accumulator{};
    Nonnegative2 previousMajorant;
    bool allSubcritical=true;
    double peak=0;
    for(int k=0;k<out.expected;++k){
        const bool partial=s.timeEnabled&&k==fullSteps;
        const double eta=s.timeEnabled?(partial?plan.partialEta:plan.fullEta):
            s.epsilon*(s.matchedStep?s.dt:1.0);
        const double rho=s.timeEnabled?(partial?plan.partialRho:plan.fullRho):phaseRho(s);
        const C oldZ=z,oldM=memory;
        const auto step=gravity::differentialStep(oldZ,oldM,mode,eta,rho,s);
        if(!step.result.valid||!phaseFinite(step.result.value)||
            std::abs(step.result.value-s.anchor)>s.escapeRadius)break;
        ++out.accepted;
        z=step.result.value;memory=step.memory;
        if(!step.differentialValid){allSubcritical=false;previousMajorant={};continue;}
        const Tangent j{step.dz,step.dzbar,true};
        const auto ratesNow=rates(j.p,j.s);
        if(!ratesNow.valid){allSubcritical=false;previousMajorant={};continue;}
        const C shear=spinTwo(j.p,j.s);
        double threshold=std::numeric_limits<double>::quiet_NaN();
        C value{};
        switch(kind){
        case 0: { // 497: Schur spectral radius of the frozen real 2x2 Jacobian
            threshold=schurRadius(j.p,j.s);
            value={margin(threshold),.50*shear.imag()};break;
        }
        case 1: { // 498: quadratic Lyapunov metric via J³ telescoping
            threshold=quadraticLyapunovGain(j);
            value={margin(threshold),.55*shear.real()};break;
        }
        case 2: { // 499: optimized Echo weighted small gain (Perron root)
            if(mode==0)threshold=ratesNow.upper;
            else {const auto b=subcritical_ten::incomingEcho(oldZ,memory,eta,rho,s);
                if(b.valid){const auto m=echoMajorant(ratesNow.upper,
                    std::abs(b.p)+std::abs(b.s),rho,mode);threshold=perron(m);}}
            value={margin(threshold),.45*shear.imag()};break;
        }
        case 3: { // 500: two-step product of coupled Echo majorants
            Nonnegative2 current;
            if(mode==0)current=echoMajorant(ratesNow.upper,0,0,mode);
            else {const auto b=subcritical_ten::incomingEcho(oldZ,memory,eta,rho,s);
                if(b.valid)current=echoMajorant(ratesNow.upper,
                    std::abs(b.p)+std::abs(b.s),rho,mode);}
            if(previousMajorant.valid&&current.valid)
                threshold=perron(multiply(current,previousMajorant));
            previousMajorant=current;
            value={margin(threshold),.55*shear.real()};break;
        }
        case 4: { // 501: finite-map quasiconformal K<3 gate
            threshold=beltramiThreshold(j.p,j.s);
            value={margin(threshold),.65*shear.imag()};break;
        }
        case 5: { // 502: the alternative G=(id+F)/2 is locally contractive
            threshold=halfRelaxedGain(j.p,j.s);
            value={margin(threshold),.55*shear.real()};break;
        }
        case 6: { // 503: finite two-axis secant diagnostic, not a full bound
            threshold=axisSecantGain(oldZ,oldM,mode,eta,rho,s);
            value={margin(threshold),.35*shear.imag()};break;
        }
        case 7: { // 504: orbit radius decays relative to fixed anchor
            const C before=oldZ-s.anchor,after=z-s.anchor;
            if(std::abs(before)>1e-12){
                threshold=std::abs(after)/std::abs(before);
                const C turn=std::conj(before)*after;
                value={margin(threshold),.50*turn.imag()/(1.+std::abs(turn))};}
            break;
        }
        case 8: { // 505: absolute memory/position synchronization gate
            const double d=memoryDiscrepancy(z,memory,s.anchor);
            threshold=d/.12; // explicitly chosen numerical visualization gate
            const C r=z-s.anchor;
            value={margin(threshold),.45*std::imag(std::conj(r)*memory)/
                (1.+std::abs(r)*std::abs(memory))};break;
        }
        case 9: { // 506: full-kick versus two half-kicks, defect < .02
            const double defect=halfStepDefect(oldZ,oldM,z,memory,mode,eta,rho,s);
            threshold=defect/.02;
            value={margin(threshold),.45*shear.imag()};break;
        }
        }
        if(std::isfinite(threshold)&&threshold>=0&&phaseFinite(value)){
            accumulator+=value;++out.samples;
            peak=std::max(peak,threshold);
            if(!(threshold<1))allSubcritical=false;
        }else if(!(kind==3&&k==0))allSubcritical=false;
        if(kind!=3)previousMajorant={};
    }
    out.peak=peak;
    out.fullHorizon=(out.accepted==out.expected);
    const int needed=out.accepted-(kind==3?1:0);
    if(out.samples>0){
        out.value=accumulator/double(out.samples);
        out.valid=phaseFinite(out.value);
        out.subcritical=out.valid&&out.fullHorizon&&out.samples==needed&&allSubcritical;
    }
    return out;
}
} // namespace qft::subcritical_next
