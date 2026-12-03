#pragma once
#include <algorithm>
#include <cmath>
#include <complex>

// Circular selected-c motion. Time is supplied by the caller's monotonic
// clock. The audio signal modulates frequency, not the renderer's iteration
// rule. This helper has no dependency on Windows or the capture worker.
namespace audio_circle {
using Complex=std::complex<double>;
constexpr double tau=6.283185307179586476925286766559;

struct Config {
    double radius=0.25;
    double base_hz=0.10;
    double depth=0.5;
};
inline bool valid(const Config& c) {
    return std::isfinite(c.radius)&&c.radius>=0.&&c.radius<=4.&&
           std::isfinite(c.base_hz)&&c.base_hz>=0.&&c.base_hz<=2.&&
           std::isfinite(c.depth)&&c.depth>=0.&&c.depth<=1.;
}
inline bool finite(Complex z) {return std::isfinite(z.real())&&std::isfinite(z.imag());}

class Motion {
    Config settings_{};
    Complex center_{},point_{};
    double phase_=0.,last_=0.;
    bool running_=false;
public:
    // At activation the current selected c is exactly the starting point.
    // Thus the initial center is c-R on the real axis, and no jump occurs.
    bool start(Complex current,Config settings,double now_seconds) {
        if(!valid(settings)||!finite(current)||!std::isfinite(now_seconds))return false;
        const Complex center=current-Complex(settings.radius,0.);
        if(!finite(center))return false;
        settings_=settings;center_=center;point_=current;phase_=0.;last_=now_seconds;running_=true;
        return true;
    }
    // A radius edit translates the center to keep the current c fixed.
    bool configure(Config settings) {
        if(!valid(settings))return false;
        if(running_ && settings.radius!=settings_.radius) {
            const Complex center=point_-std::polar(settings.radius,phase_);
            if(!finite(center))return false;
            center_=center;
        }
        settings_=settings;return true;
    }
    // Audio inactive or invalid: neutral rate. For active finite input,
    // level 0, .5, 1 means a multiplier 1-depth, 1, 1+depth.
    double frequency(double level,bool audio_active) const {
        const double a=audio_active&&std::isfinite(level)?std::clamp(level,0.,1.):.5;
        return settings_.base_hz*(1.+settings_.depth*(2.*a-1.));
    }
    Complex advance(double now_seconds,double level,bool audio_active) {
        if(!running_||!std::isfinite(now_seconds))return point_;
        const double elapsed=now_seconds-last_;
        // Recover from an invalid or non-monotonic caller clock without
        // inventing elapsed time; subsequent monotonic ticks can continue.
        last_=now_seconds;
        if(!std::isfinite(elapsed)||elapsed<=0.)return point_;
        const double hz=frequency(level,audio_active);
        if(hz==0.)return point_;
        // Reduce elapsed time before multiplying, including for very long
        // stalls, so phase remains bounded and the actual elapsed time is
        // retained rather than capped to an artificial frame interval.
        const double period=1./hz;
        const double cycles=std::isfinite(period)?std::fmod(elapsed,period)*hz:elapsed*hz;
        if(!std::isfinite(cycles))return point_;
        phase_=std::remainder(phase_+tau*cycles,tau);
        point_=center_+std::polar(settings_.radius,phase_);
        return point_;
    }
    void stop(){running_=false;}
    // Explicit caller-controlled pause: rebase the monotonic clock without
    // changing phase or selected c. Invalid timestamps leave it untouched.
    void syncClock(double now_seconds) {
        if(running_ && std::isfinite(now_seconds))last_=now_seconds;
    }
    bool running() const{return running_;}
    Complex current() const{return point_;}
    Complex center() const{return center_;}
    double phase() const{return phase_;}
    Config config() const{return settings_;}
};
}
