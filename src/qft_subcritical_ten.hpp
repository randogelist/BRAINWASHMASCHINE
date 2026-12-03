#pragma once
#include "qft_gravity_five.hpp"
#include "qft_quantum_geometry_ten.hpp"
#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>

// QFT-SUB 487..496. All ten are finite-map *subcriticality diagnostics* on
// the existing QFT update. No PDE regularity, universal contraction, or
// Einstein/QM correspondence is asserted. The full state remains unmodified.
namespace qft::subcritical_ten {
inline constexpr double EchoWeight=.50;  // ||(dz,dm)||_w=max(|dz|,w|dm|)
inline constexpr double ProjectiveThreshold=.25;

struct Tangent {
    C p{},s{};
    bool valid=false;
};
struct Rates {
    double upper=0,lower=0,determinant=0;
    bool valid=false;
};
inline Rates rates(C p,C s) {
    Rates a;
    const double ap=std::abs(p),as=std::abs(s);
    if(!std::isfinite(ap)||!std::isfinite(as))return a;
    a.upper=ap+as;a.lower=std::abs(ap-as);
    a.determinant=(ap-as)*(ap+as); // avoids subtracting two huge squares
    a.valid=std::isfinite(a.upper)&&std::isfinite(a.determinant);
    return a;
}
// Composition of two real-linear maps v -> p*v+s*conj(v), later first.
inline Tangent compose(Tangent later,Tangent earlier) {
    Tangent out;
    if(!later.valid||!earlier.valid)return out;
    out.p=later.p*earlier.p+later.s*std::conj(earlier.s);
    out.s=later.p*earlier.s+later.s*std::conj(earlier.p);
    out.valid=phaseFinite(out.p)&&phaseFinite(out.s);
    return out;
}
inline double margin(double gain) {
    return std::isfinite(gain)&&gain>=0 ? (1.-gain)/(1.+gain) : 0.;
}
inline C spinTwo(C p,C s) {
    const double ap=std::abs(p),as=std::abs(s),big=std::max(ap,as);
    if(!(big>0)||!std::isfinite(big))return {};
    const C a=p/big,b=s/big;
    const double den=std::norm(a)+std::norm(b);
    return den>0?2.*std::conj(a)*b/den:C{};
}
// Exact incoming echo-memory Wirtinger coefficients for the existing shaped
// rational kick; its memory update has already been included in dz/dzbar.
// Writing g=m'=rho*m+(1-rho)*(z-anchor), d(z')/dm=rho*Q_g,
// d(z')/dconj(m)=rho*Q_conjg. A truly independent 4D echo linearization
// requires both coefficients, not just the frozen-memory planar Jacobian.
inline Tangent incomingEcho(C z,C updatedMemory,double eta,double rho,
                            const PhaseSettings& s) {
    Tangent out;
    if(!(rho>=0&&rho<=1)||!std::isfinite(eta)||!phaseFinite(z)||
       !phaseFinite(updatedMemory))return out;
    if(eta==0||rho==0){out.valid=true;return out;}
    const double q=phaseQ(s.q),r=std::sqrt(1-q),b=std::sqrt(q)/std::sqrt(1-q*q);
    const C rot=phaseUnit(s.drivePhase),crot=std::conj(rot);
    const C cg=crot*std::conj(updatedMemory);
    const C source=s.sourceGain*phaseUnit(s.sourcePhase);
    const C cubic=s.cubicGain*phaseUnit(s.cubicPhase);
    const C conjChannel=s.conjugateGain*phaseUnit(s.conjugatePhase);
    const C den=C(1,0)-eta*s.poleGain/r*cg*z;
    if(std::norm(den)<1e-18||!phaseFinite(den))return out;
    const C num=z+eta*s.linearGain*r*rot*updatedMemory-
        eta*s.quadraticGain*b*cg*z*z+eta*(source+cubic*z*z*z+conjChannel*std::conj(z));
    const C denB=-eta*s.poleGain/r*crot*z;
    const C numB=-eta*s.quadraticGain*b*crot*z*z;
    const C relax=s.stepRelaxation*phaseUnit(s.incrementPhase);
    out.p=rho*relax*(eta*s.linearGain*r*rot/den);
    out.s=rho*relax*((numB*den-num*denB)/(den*den));
    out.valid=phaseFinite(out.p)&&phaseFinite(out.s);
    return out;
}
inline double echoBound(double planar,double incoming,double rho,double weight=EchoWeight) {
    // Induced bound in max(|dz|,weight*|dm|); strict <1 is sufficient
    // for a local norm contraction at the current state. Not a global proof.
    if(!(weight>0)||!(rho>=0&&rho<=1)||!std::isfinite(planar)||
       !std::isfinite(incoming))return std::numeric_limits<double>::infinity();
    return std::max(planar+incoming/weight,rho+weight*(1.-rho));
}
inline double projectiveDrift(C p0,C s0,C p1,C s1) {
    const double a=std::hypot(std::abs(p0),std::abs(s0));
    const double b=std::hypot(std::abs(p1),std::abs(s1));
    if(!(a>0&&b>0)||!std::isfinite(a)||!std::isfinite(b))
        return std::numeric_limits<double>::quiet_NaN();
    const C inner=std::conj(p0/a)*(p1/b)+std::conj(s0/a)*(s1/b);
    // Stable for self-comparison by calculating the Gram determinant directly.
    const C wedge=(p0/a)*(s1/b)-(s0/a)*(p1/b);
    const double drift=std::norm(wedge);
    (void)inner;
    return std::clamp(drift,0.,1.);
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
    PhaseTimePlan plan;
    int fullSteps=0;
    if(s.timeEnabled){plan=phaseTimePlan(s);out.expected=plan.stepCount();fullSteps=plan.fullSteps;}
    else {if(!s.matchedStep)s.continuousMemory=false;out.expected=std::max(1,s.iterations);}
    C total{},lastDr{};
    Tangent previous{};
    double worst=0,logSum=0;
    C worstSpin{};int countedLogs=0;
    bool allSubcritical=true;
    
    for(int k=0;k<out.expected;++k){
        const bool partial=s.timeEnabled&&k==fullSteps;
        const double eta=s.timeEnabled?(partial?plan.partialEta:plan.fullEta):
            s.epsilon*(s.matchedStep?s.dt:1.0);
        const double rho=s.timeEnabled?(partial?plan.partialRho:plan.fullRho):phaseRho(s);
        const C oldZ=z,oldMemory=memory;
        const auto step=gravity::differentialStep(oldZ,oldMemory,mode,eta,rho,s);
        if(!step.result.valid||!phaseFinite(step.result.value)||
           std::abs(step.result.value-s.anchor)>s.escapeRadius)break;
        ++out.accepted;z=step.result.value;memory=step.memory;
        if(!step.differentialValid){previous={};lastDr={};allSubcritical=false;continue;}
        const Rates r=rates(step.dz,step.dzbar);
        if(!r.valid){previous={};lastDr={};allSubcritical=false;continue;}
        if(r.upper>=worst){worst=r.upper;worstSpin=spinTwo(step.dz,step.dzbar);}
        if(kind==7&&r.upper>=1)allSubcritical=false;
        const Tangent current{step.dz,step.dzbar,true};
        const C dr=z-oldZ;
        C value{};bool sampled=false;
        double threshold=r.upper;
        switch(kind){
        case 0: // 487: local planar Lipschitz margin, spin-two orientation
            value={margin(r.upper),.65*spinTwo(current.p,current.s).imag()};sampled=true;break;
        case 1: // 488: uniform along-sampled-prefix maximal gain
            value={margin(worst),.45*spinTwo(current.p,current.s).real()};sampled=true;threshold=worst;break;
        case 2: // 489: multiplicative upper bound: exp(sum log L)
            if(r.upper==0)logSum=-std::numeric_limits<double>::infinity();
            else if(std::isfinite(logSum))logSum+=std::log(r.upper);
            ++countedLogs;
            value={std::tanh(-logSum/double(countedLogs)),
                .35*spinTwo(current.p,current.s).imag()};sampled=true;
            threshold=logSum>700?1e300:std::exp(std::clamp(logSum,-700.,700.));
            if(!std::isfinite(logSum)&&logSum<0)threshold=0;
            break;
        case 3: { // 490: two-step planar tangent cocycle, no echo-memory lift
            const auto pair=compose(current,previous);
            if(pair.valid){const auto pr=rates(pair.p,pair.s);
                if(pr.valid){threshold=pr.upper;value={margin(pr.upper),
                    .5*spinTwo(pair.p,pair.s).imag()};sampled=true;}}
            break;
        }
        case 4: // 491: area-subcritical only; NOT operator-norm contraction
            threshold=std::abs(r.determinant);
            value={margin(threshold),.5*spinTwo(current.p,current.s).imag()+
                (r.determinant<0?-.12:.12)};sampled=true;break;
        case 5: { // 492: one contracting singular direction and its frame
            threshold=r.lower;
            const C frame=spinTwo(current.p,current.s);
            value=margin(r.lower)*C(1.+.3*frame.real(),.7*frame.imag());sampled=true;break;
        }
        case 6: { // 493: Echo full (z,m) 4D weighted small-gain
            if(mode==0){threshold=r.upper;value={margin(r.upper),
                .40*spinTwo(current.p,current.s).real()};sampled=true;}
            else{const auto incoming=incomingEcho(oldZ,memory,eta,rho,s);
                if(incoming.valid){const double cross=std::abs(incoming.p)+std::abs(incoming.s);
                    threshold=echoBound(r.upper,cross,rho);
                    value={margin(threshold),.40*cross/(1.+cross)};
                    sampled=std::isfinite(threshold);}}
            break;
        }
        case 7: { // 494: Neumann resolvent only where ||J||<1
            if(r.upper<1){const Rates inverse=rates(C(1,0)-current.p,-current.s);
                if(inverse.valid&&inverse.lower>0){
                    const double susc=1./inverse.lower;
                    // ||(I-J)^(-1)|| <= 1/(1-||J||) by Neumann series.
                    threshold=r.upper;
                    value={susc/(1.+susc),.55*spinTwo(current.p,current.s).imag()};
                    sampled=std::isfinite(susc);}}
            break;
        }
        case 8: { // 495: decreasing actual accepted orbit increments
            if(std::abs(lastDr)>1e-14){
                const double relative=std::abs(dr)/std::abs(lastDr);
                if(std::isfinite(relative)){
                    threshold=relative*relative;
                    const C turn=dr*std::conj(lastDr);
                    const double norm=std::abs(turn);
                    value={margin(relative),norm>0?.5*turn.imag()/norm:0};sampled=true;}}
            break;
        }
        case 9: { // 496: projective drift < 1/4 per accepted kick
            if(previous.valid){const double d=projectiveDrift(previous.p,previous.s,current.p,current.s);
                if(std::isfinite(d)){
                    threshold=d/ProjectiveThreshold;
                    const C frame=std::conj(spinTwo(previous.p,previous.s))*spinTwo(current.p,current.s);
                    value={margin(threshold),.65*frame.imag()};sampled=true;}}
            break;
        }
        }
        if(sampled&&phaseFinite(value)){
            ++out.samples;
            if(!(threshold<1))allSubcritical=false;
            total+=value;
        }else if(kind!=7)allSubcritical=false;
        previous=current;
        lastDr=dr;
    }
    out.peak=worst;
    out.fullHorizon=(out.accepted==out.expected);
    if(out.samples>0){
        out.value=kind==1?C(margin(worst),.45*worstSpin.real()):
            total/double(out.samples);
        out.valid=phaseFinite(out.value);
        out.subcritical=out.valid&&out.fullHorizon&&allSubcritical&&
            ((kind==0||kind==1||kind==2||kind==4||kind==5||kind==6)?out.samples==out.accepted:true);
    }
    return out;
}
} // namespace qft::subcritical_ten
