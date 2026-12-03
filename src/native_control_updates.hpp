#pragma once
#include <algorithm>
#include <cmath>

// WORKFLOW[WF04]: portable canonicalization for the existing extra-mode controls.
// This is a setter helper, not the pending descriptor/transaction framework.
namespace native_control_updates {
enum class Encoding { Real, Integer, Iterations16, GaugeAmplitude2, GaugeAmplitude3, A48Cutoff };
struct Update {
    double value;
    bool changed;
    bool valid;
};
inline bool same_value(double a,double b) {
    // Signed zero can select a different complex branch; do not erase that change.
    return a==b && (a!=0. || std::signbit(a)==std::signbit(b));
}
inline Update prepare(double current,double requested,double lo,double hi,Encoding encoding=Encoding::Real) {
    if(!std::isfinite(requested)||!std::isfinite(lo)||!std::isfinite(hi)||lo>hi)
        return {current,false,false};
    double next=std::clamp(requested,lo,hi);
    switch(encoding) {
    case Encoding::Real:break;
    case Encoding::Integer:next=std::round(next);break;
    case Encoding::Iterations16:
        // The extra-mode UI domain is [32,1024]; bound before integer conversion.
        next=std::clamp(int(std::round(std::clamp(next,32.,1024.)/16))*16,32,1024);break;
    case Encoding::GaugeAmplitude2:next=std::log(next/2.);break;
    case Encoding::GaugeAmplitude3:next=std::log(next/3.);break;
    case Encoding::A48Cutoff:next=std::clamp(.25+std::log2(next/64.)/8.,0.,.49);break;
    }
    if(!std::isfinite(next))return {current,false,false};
    return {next,!same_value(current,next),true};
}
inline bool should_submit(const Update& update,bool forceMaterialize=false) {
    // An explicit prerender slot needs a frame even when it equals the base state.
    return update.valid && (update.changed || forceMaterialize);
}
inline bool feff_order_control(int generation,int id) {
    return id==3 && (generation==126 || generation==127);
}
inline double feff_wheel_step(int generation,int id,double fallback) {
    return feff_order_control(generation,id) ? 1. : fallback;
}
}
