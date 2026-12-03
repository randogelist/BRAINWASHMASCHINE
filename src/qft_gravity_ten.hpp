#pragma once
#include "qft_gravity_five.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

// Ten further QFT-GR finite-map diagnostics derived from the exact real-linear
// differential dF(v)=p*v+s*conj(v) of the existing QFT kick.  The pullback
// metric J^T J supplies an exact planar trace, oriented-area and spin-2 split.
// Discrete transport quantities are then formed only from accepted finite-map
// steps.  No Einstein equation, graviton quantization or continuum claim is
// introduced by these visual diagnostics.
namespace qft::gravity10 {

struct MetricSplit {
    C spin2{};                 // normalized STF pullback-metric component
    double trace=0;            // normalized trace perturbation
    double area=0;             // normalized oriented-area defect
    double fierzPauli=0;       // normalized planar Fierz-Pauli quadratic density
    bool valid=false;
};

inline MetricSplit metricSplit(const gravity::DifferentialStep& step) {
    MetricSplit out;
    if(!step.differentialValid)return out;
    const double ap=std::abs(step.dz),as=std::abs(step.dzbar);
    if(!std::isfinite(ap)||!std::isfinite(as))return out;

    // Scale before squaring so pole-adjacent but finite differentials cannot
    // overflow.  D=(1+|p|^2+|s|^2) is represented after division by scale^2.
    const double scale=std::max({1.0,ap,as});
    const C pn=step.dz/scale,sn=step.dzbar/scale;
    const double inv=1.0/scale,inv2=inv*inv;
    const double p2=std::norm(pn),s2=std::norm(sn),den=inv2+p2+s2;
    if(!(den>0)||!std::isfinite(den))return out;

    out.spin2=2.0*std::conj(pn)*sn/den;
    out.trace=(p2+s2-inv2)/den;
    out.area=(p2-s2-inv2)/den;
    // For normalized metric perturbation trace T=2*trace and STF component
    // H=spin2, one half of h_ij h_ij-(tr h)^2 is |H|^2-trace^2.
    out.fierzPauli=std::norm(out.spin2)-out.trace*out.trace;
    out.valid=phaseFinite(out.spin2)&&std::isfinite(out.trace)&&
        std::isfinite(out.area)&&std::isfinite(out.fierzPauli);
    return out;
}

inline C spinFrame(C v) {
    return std::conj(v)*std::conj(v)/(.04+std::norm(v));
}

// Finite BKQR form-factor response.  f_{q,L}(x)=prod_{n=0}^{L-1}
// (1+q^n x)^(-1), with x=|H|^2 and L=8.  Multiplication by H preserves
// the spin-2 phase; subtraction of 1 makes the identity differential vanish.
inline C qDressingResponse(C spin2,double q) {
    const double x=std::norm(spin2);
    double qn=1,factor=1;
    for(int n=0;n<8;++n){
        factor/=1+qn*x;
        qn*=q;
    }
    return spin2*(factor-1);
}

struct Diagnostics {
    C z{},memory{};
    C metricShear{},ttRadiation{},covariantDrift{},waveResidual{},memoryGeometrySlip{},qDressing{};
    double metricTrace=0,areaDefect=0,fierzPauliDensity=0,helicityCurrent=0;
    int accepted=0,differentials=0,transportSamples=0,waveSamples=0,escaped=-1;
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

    C previousSpin{},previousFrame{},secondPreviousFrame{};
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
        const auto local=metricSplit(step);
        if(!local.valid){history=0;continue;}

        const C radialFrame=spinFrame(relative);
        const C memoryFrame=spinFrame(out.memory);
        const C displacement=out.z-oldZ;
        const C propagationFrame=spinFrame(displacement);
        const C framed=local.spin2*radialFrame;

        out.metricShear+=local.spin2;
        out.metricTrace+=local.trace;
        out.areaDefect+=local.area;
        out.fierzPauliDensity+=local.fierzPauli;
        out.ttRadiation+=local.spin2*propagationFrame;
        out.memoryGeometrySlip+=.5*local.spin2*(radialFrame-memoryFrame);
        out.qDressing+=qDressingResponse(local.spin2,phaseQ(s.q));

        if(history>=1){
            out.helicityCurrent+=std::imag(std::conj(previousSpin)*local.spin2);
            out.covariantDrift+=.5*(framed-previousFrame);
            ++out.transportSamples;
        }
        if(history>=2){
            out.waveResidual+=.25*(framed-2.0*previousFrame+secondPreviousFrame);
            ++out.waveSamples;
        }
        secondPreviousFrame=previousFrame;
        previousFrame=framed;
        previousSpin=local.spin2;
        history=std::min(2,history+1);
        ++out.differentials;
    }
    return out;
}

inline double average(double sum,int n){return n>0?sum/n:0;}
inline C average(C sum,int n){return n>0?sum/double(n):C{};}

} // namespace qft::gravity10
