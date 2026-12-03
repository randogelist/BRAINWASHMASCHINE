#pragma once
#include "visual_sound_clean.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <ostream>
#include <limits>
namespace visual_sound_clean_tests {
inline bool run(std::ostream& out){
    using visual_sonification::StereoCleanOutput;
    bool ok=true;
    const auto check=[&](bool good,const char* label){
        out<<"VISUAL_SOUND_CLEAN_TEST="<<label<<" RESULT="<<(good?"PASS":"FAIL")<<'\n';
        ok=ok&&good;
    };
    constexpr double tau=6.2831853071795864769;
    StereoCleanOutput silence;
    bool zero=true;
    for(int i=0;i<48000;++i){
        auto y=silence.process(0.,0.);
        zero=zero&&y[0]==0.&&y[1]==0.;
    }
    check(zero,"TRUE_SILENCE_ZERO");
    auto measure=[&](double hz){
        StereoCleanOutput filt;
        double in2=0.,out2=0.;
        for(int i=0;i<48000;++i){
            const double x=.20*std::sin(tau*hz*i/48000.);
            const auto y=filt.process(x,0.);
            if(i>=24000){in2+=x*x;out2+=y[0]*y[0];}
        }
        return std::sqrt(out2/in2);
    };
    const auto low=measure(400.),mid=measure(3500.),high=measure(19000.);
    check(low>.95&&low<1.05,"PRESERVE_FUNDAMENTALS");
    check(mid>.83,"PRESERVE_PITCH_AND_HARMONICS");
    check(high<.12,"SUPPRESS_ULTRASONIC_DIGITAL_NOISE");
    StereoCleanOutput impulse;
    double maxStep=0.,last=0.;
    for(int i=0;i<4000;++i){
        const double x=i==100?1.:0.;
        const double y=impulse.process(x,0.)[0];
        maxStep=std::max(maxStep,std::fabs(y-last));
        last=y;
    }
    check(maxStep<.30,"REMOVE_INSTANTANEOUS_CLICKS");
    StereoCleanOutput hard;
    bool bounded=true;
    for(int i=0;i<48000;++i){
        auto y=hard.process((i&1)?4.:-4.,(i%3)?3.:-3.);
        bounded=bounded&&std::isfinite(y[0])&&std::isfinite(y[1])&&
                std::fabs(y[0])<.981&&std::fabs(y[1])<.981;
    }
    check(bounded,"NO_HARD_CLIPPING_AND_FINITE_OUTPUT");
    StereoCleanOutput stereo;
    bool isolated=true;
    for(int i=0;i<48000;++i){
        const double x=.2*std::sin(tau*440.*i/48000.);
        const auto y=stereo.process(x,0.);
        isolated=isolated&&y[1]==0.;
    }
    check(isolated,"STEREO_CHANNEL_ISOLATION");
    StereoCleanOutput symmetric;
    bool symmetry=true;
    for(int i=0;i<20000;++i){
        const double x=.2*std::sin(tau*710.*i/48000.);
        const auto y=symmetric.process(x,-x);
        symmetry=symmetry&&std::fabs(y[0]+y[1])<1e-12;
    }
    check(symmetry,"STEREO_POLARITY_SYMMETRY");
    StereoCleanOutput dc;
    double tail=1.;
    for(int i=0;i<48000;++i)tail=dc.process(.2,.2)[0];
    check(std::fabs(tail)<1e-6,"DC_REJECT");
    dc.reset();
    bool reset=true;
    for(int i=0;i<200;++i){auto y=dc.process(0.,0.);reset=reset&&y[0]==0.&&y[1]==0.;}
    check(reset,"RESET_HAS_NO_RESIDUAL_NOISE");
    StereoCleanOutput poison;
    auto invalid=poison.process(std::numeric_limits<double>::quiet_NaN(),.1);
    check(invalid[0]==0.&&std::isfinite(invalid[1]),"NONFINITE_INPUT_SANITIZED");
    // No clicks when a quiet constant scene ends in exactly zero input.
    StereoCleanOutput trailing;
    double maxRelease=0.,previous=0.;
    for(int i=0;i<48000;++i){
        const double x=i<24000?.24*std::sin(tau*700.*i/48000.):0.;
        const double y=trailing.process(x,x)[0];
        if(i>24000)maxRelease=std::max(maxRelease,std::fabs(y-previous));
        previous=y;
    }
    check(maxRelease<.07,"SMOOTH_SILENCE_TRANSITION");
    return ok;
}
} // namespace visual_sound_clean_tests
