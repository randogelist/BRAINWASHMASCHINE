#pragma once
// v0.3.17: optional, local stereo post-DSP for sharper, bounded sound cuts.
// All controls default to zero: v0.3.16 synthesis is strictly unchanged.
// Real-time-safe: fixed scalar state, no locks, allocations or audio threads.
#include <algorithm>
#include <array>
#include <cmath>

namespace visual_sonification {
struct CutSettings {
    double gate=0.;    // Short release gate; reduces low-level tails
    double snap=0.;    // Local transient/high-frequency edge emphasis
    double bits=0.;    // Stereo quantization / digital edge definition
    double hold=0.;    // Local sample-hold, with bounded decimation
};
inline CutSettings cutSettings(const std::array<float,4>& units) noexcept {
    return {std::clamp(double(units[0]),0.,1.),
            std::clamp(double(units[1]),0.,1.),
            std::clamp(double(units[2]),0.,1.),
            std::clamp(double(units[3]),0.,1.)};
}
class StereoCuts {
    double gate_=0.,snap_=0.,bits_=0.,hold_=0.;
    double detector_=0.,gateGain_=1.;
    double lowL_=0.,lowR_=0.;
    double heldL_=0.,heldR_=0.;
    unsigned count_=0;
    bool gateOpen_=true;
public:
    void reset() noexcept {
        gate_=snap_=bits_=hold_=detector_=lowL_=lowR_=heldL_=heldR_=0.;
        gateGain_=1.;count_=0;gateOpen_=true;
    }
    std::array<double,2> process(double left,double right,
                                  const CutSettings& requested) noexcept {
        constexpr double smooth=.002;
        gate_+=(std::clamp(requested.gate,0.,1.)-gate_)*smooth;
        snap_+=(std::clamp(requested.snap,0.,1.)-snap_)*smooth;
        bits_+=(std::clamp(requested.bits,0.,1.)-bits_)*smooth;
        hold_+=(std::clamp(requested.hold,0.,1.)-hold_)*smooth;
        // Preserve the old PCM source numbers exactly if unused.
        if(gate_==0. && snap_==0. && bits_==0. && hold_==0.)
            return {left,right};
        // High-pass transient accent. The low-pass states are independent
        // per stereo channel, so a one-sided transient stays one-sided.
        if(snap_>0.){
            lowL_+=(left-lowL_)*.11;
            lowR_+=(right-lowR_)*.11;
            left+=1.35*snap_*(left-lowL_);
            right+=1.35*snap_*(right-lowR_);
        }else lowL_=lowR_=0.;
        // Gate follows the stereo envelope rather than individual samples.
        // That avoids chopping each zero crossing of a tonal waveform.
        if(gate_>0.){
            const double peak=std::max(std::fabs(left),std::fabs(right));
            detector_+=(peak-detector_)*(peak>detector_?.038:.00095);
            const double threshold=.002+(.030*gate_*gate_);
            if(detector_>=threshold)gateOpen_=true;
            else if(detector_<.62*threshold)gateOpen_=false;
            const double target=gateOpen_?1.:0.;
            gateGain_+=(target-gateGain_)*(gateOpen_?.058:(.032+.14*gate_));
            const double gain=1.-gate_*(1.-gateGain_);
            left*=gain;right*=gain;
        }else {gateOpen_=true;gateGain_=1.;detector_=0.;}
        // Quantize *after* the gate. A zero sample stays exactly zero.
        if(bits_>0.){
            const int bitDepth=std::clamp(14-int(std::lround(10.*bits_)),4,14);
            const double steps=double((1<<bitDepth)-1);
            const double mix=.94*bits_;
            const auto quantize=[&](double sample){
                return std::nearbyint(std::clamp(sample,-1.,1.)*steps)/steps;
            };
            left+=(quantize(left)-left)*mix;
            right+=(quantize(right)-right)*mix;
        }
        // Two channels share sampling instants, not the values being held.
        // The longest hold is only 32 audio samples (0.67 ms at 48 kHz).
        if(hold_>0.){
            const unsigned period=1u+static_cast<unsigned>(std::lround(31.*hold_*hold_));
            if(count_==0){
                heldL_=left;heldR_=right;count_=period-1;
            }else --count_;
            if(period>1){
                const double mix=.96*hold_;
                left+=(heldL_-left)*mix;
                right+=(heldR_-right)*mix;
            }
        }else count_=0;
        return {std::clamp(left,-1.,1.),std::clamp(right,-1.,1.)};
    }
};
} // namespace visual_sonification
