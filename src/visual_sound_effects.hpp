#pragma once
// v0.3.16: optional, CPU-bounded stereo post-FX for the existing waveOut
// synthesis thread. Never participates in fractal, GPU, UI, or frame caches.
// Unit-zero parameters are a strict DSP identity; no audio arrives without
// the native synthesizer's original per-frame motion excitation (or F6 test).
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace visual_sonification {
struct EffectsSettings {
    double echo=0.,chorus=0.,drive=0.,pulse=0.;
};
inline EffectsSettings effectsSettings(const std::array<float,4>& units) noexcept {
    return {std::clamp(double(units[0]),0.,1.),
            std::clamp(double(units[1]),0.,1.),
            std::clamp(double(units[2]),0.,1.),
            std::clamp(double(units[3]),0.,1.)};
}

// 48 kHz stereo, two fixed circular delay lines. Preallocate on thread start;
// no heap activity, callbacks, locks, or additional threads in process().
class StereoEffects {
    static constexpr int kRate=48000;
    static constexpr std::size_t kEchoDelay=11520; // ping-pong: 240 ms
    static constexpr std::size_t kChorusCapacity=2048;
    std::vector<std::array<float,2>> echo_{kEchoDelay};
    std::vector<std::array<float,2>> chorus_{kChorusCapacity};
    std::size_t echoPos_=0,chorusPos_=0;
    double echoWet_=0.,chorusWet_=0.,drive_=0.,pulse_=0.;
    double chorusPhase_=0.,pulsePhase_=0.;
    // An interpolated fractional delay avoids quantized chorus pitch steps.
    double chorusAt(unsigned channel,double delay) const noexcept {
        const double where=double(chorusPos_)+double(kChorusCapacity)-delay;
        const double wrapped=where>=kChorusCapacity?where-kChorusCapacity:where;
        const auto i=static_cast<std::size_t>(wrapped);
        const auto j=(i+1)%kChorusCapacity;
        const double f=wrapped-double(i);
        return (1.-f)*chorus_[i][channel]+f*chorus_[j][channel];
    }
public:
    static constexpr int sampleRate() noexcept {return kRate;}
    void reset() noexcept {
        for(auto& x:echo_)x={0.f,0.f};
        for(auto& x:chorus_)x={0.f,0.f};
        echoPos_=chorusPos_=0;
        echoWet_=chorusWet_=drive_=pulse_=chorusPhase_=pulsePhase_=0.;
    }
    std::array<double,2> process(double left,double right,
                                  const EffectsSettings& requested) noexcept {
        // Slider transitions are bounded and smoothed on the audio thread.
        // Neutral controls preserve original PCM arithmetic exactly.
        constexpr double smooth=.0014;
        echoWet_+=(std::clamp(requested.echo,0.,1.)-echoWet_)*smooth;
        chorusWet_+=(std::clamp(requested.chorus,0.,1.)-chorusWet_)*smooth;
        drive_+=(std::clamp(requested.drive,0.,1.)-drive_)*smooth;
        pulse_+=(std::clamp(requested.pulse,0.,1.)-pulse_)*smooth;
        const double dryL=std::clamp(left,-1.,1.);
        const double dryR=std::clamp(right,-1.,1.);
        const double oldL=echo_[echoPos_][0],oldR=echo_[echoPos_][1];
        // Delay memory always follows the direct sound, so an FX slider
        // change never requires a render job or output device restart.
        const double feedback=.61*echoWet_;
        echo_[echoPos_] = {
            float(std::clamp(dryL+feedback*oldR,-1.,1.)),
            float(std::clamp(dryR+feedback*oldL,-1.,1.))};
        if(++echoPos_==kEchoDelay)echoPos_=0;
        if(echoWet_>0.){
            const double wet=.47*echoWet_;
            left=left*(1.-.20*wet)+wet*oldL;
            right=right*(1.-.20*wet)+wet*oldR;
        }
        if(chorusWet_>0.){
            // Two decorrelated modulated 12..25 ms delays create width
            // without altering any of the 24 source spatial voices.
            const double s=std::sin(chorusPhase_),c=std::cos(chorusPhase_);
            const double delayedL=chorusAt(0,785.+245.*s);
            const double delayedR=chorusAt(1,790.+245.*c);
            const double wet=.54*chorusWet_;
            left=left*(1.-.32*wet)+wet*delayedL;
            right=right*(1.-.32*wet)+wet*delayedR;
        }
        chorus_[chorusPos_]={float(dryL),float(dryR)};
        if(++chorusPos_==kChorusCapacity)chorusPos_=0;
        chorusPhase_+=6.2831853071795864769*.71/kRate;
        if(chorusPhase_>=6.2831853071795864769)chorusPhase_-=6.2831853071795864769;
        if(drive_>0.){
            const double strength=1.+8.*drive_;
            const double attenuation=1.+1.8*drive_;
            left=std::tanh(strength*left)/attenuation;
            right=std::tanh(strength*right)/attenuation;
        }
        if(pulse_>0.){
            const double factor=1.-.82*pulse_*(.5+.5*std::sin(pulsePhase_));
            left*=factor;right*=factor;
        }
        pulsePhase_+=6.2831853071795864769*(3.+9.*pulse_)/kRate;
        if(pulsePhase_>=6.2831853071795864769)pulsePhase_-=6.2831853071795864769;
        // Retain v0.3.15 PCM bit-for-bit when all dials are neutral, even
        // with nonunit master volume (clip occurs AFTER volume in Output).
        if(echoWet_==0. && chorusWet_==0. && drive_==0. && pulse_==0.)
            return {left,right};
        return {std::clamp(left,-1.,1.),std::clamp(right,-1.,1.)};
    }
};
} // namespace visual_sonification
