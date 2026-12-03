#pragma once
// v0.3.33: last-stage audio cleanup, independent of renderer and sonic controls.
// Suppresses ultrasonic quantization/sample-hold artifacts, DC drift, clipping
// and one-sample discontinuities. Retains the audible tonal band and stereo.
// Bounded fixed state; no allocations, locks, or time-dependent host calls.
#include <algorithm>
#include <array>
#include <cmath>

namespace visual_sonification {
class StereoCleanOutput {
    struct Channel {
        double oldInput=0.,dc=0.;
        double fir1=0.,fir2=0.;
        double z1=0.,z2=0.;
    } channels_[2]{};
    // Butterworth LP at 8 kHz, fs=48 kHz, Q=1/sqrt(2).
    // RBJ bilinear transform; real coefficients computed once per instance.
    const double b0_,b1_,b2_,a1_,a2_;
    static constexpr double kHighPass=.998430438; // approximately 12 Hz
    static double softLimit(double x) noexcept {
        // Exact identity in the normal 0..0.70 range; C1 at the knee.
        constexpr double t=.70,head=.28;
        if(x>t)return t+head*std::tanh((x-t)/head);
        if(x<-t)return -t+head*std::tanh((x+t)/head);
        return x;
    }
public:
    StereoCleanOutput() noexcept
        :b0_((1.-.5)*.5/(1.+std::sqrt(3.)/std::sqrt(8.))),
         b1_((1.-.5)/(1.+std::sqrt(3.)/std::sqrt(8.))),
         b2_(b0_),
         a1_(-1./(1.+std::sqrt(3.)/std::sqrt(8.))),
         a2_((1.-std::sqrt(3.)/std::sqrt(8.))/(1.+std::sqrt(3.)/std::sqrt(8.))){}
    void reset() noexcept {for(auto& ch:channels_)ch={};}
    std::array<double,2> process(double left,double right) noexcept {
        const double x[2]={left,right};
        std::array<double,2> y{};
        for(int i=0;i<2;++i){
            Channel& ch=channels_[i];
            if(!std::isfinite(x[i])){ch={};y[static_cast<std::size_t>(i)]=0.;continue;}
            // Same-channel discrete differentiation rejects DC while preserving
            // all tones in the useful sonification band.
            double high=x[i]-ch.oldInput+kHighPass*ch.dc;
            ch.oldInput=x[i];ch.dc=high;
            // Three-tap linear-phase de-click filter (1 sample latency).
            // Unlike a hard slew limiter this does not create aliased
            // harmonics when a sharp but legitimate note is present.
            const double smooth=.25*high+.5*ch.fir1+.25*ch.fir2;
            ch.fir2=ch.fir1;ch.fir1=high;
            // Two-pole LP attenuates digital edges/aliasing from the optional
            // Bit Crush / Sample Hold / Edge Snap postprocessors.
            const double low=b0_*smooth+ch.z1;
            ch.z1=b1_*smooth-a1_*low+ch.z2;
            ch.z2=b2_*smooth-a2_*low;
            y[static_cast<std::size_t>(i)]=softLimit(low);
        }
        return y;
    }
};
} // namespace visual_sonification
