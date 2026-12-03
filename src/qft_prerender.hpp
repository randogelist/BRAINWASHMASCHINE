#pragma once
// Pure time-grid and completed-frame contracts for the native QFT prerender.
// Scheduling, revision admission, RAM/VRAM budgets and presentation remain with
// the native runner and its existing bounded cache/pool implementations.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace qft_prerender {
inline bool sameDouble(double a,double b) noexcept {
    // Preserve signed zero at branch-sensitive labels. Compare each scalar,
    // never padding bytes of State, Camera, or std::complex.
    return std::memcmp(&a,&b,sizeof(double))==0;
}
template<class Complex> inline bool sameComplex(const Complex& a,const Complex& b) noexcept {
    return sameDouble(a.real(),b.real())&&sameDouble(a.imag(),b.imag());
}

// WORKFLOW[WF05]: this is a QFT-only scene key. Time selects a cache slot;
// playback rate and preset labels do not change its pixels. Every remaining
// QFT model, coordinate and baked-paint input is compared conservatively.
// Do not use this partial State key for an unrelated renderer family.
template<class State> inline bool sameScene(const State& a,const State& b) {
    if(a.family!=26||b.family!=26||a.generation!=b.generation||a.plane!=b.plane||
       a.qftTimeEnabled!=b.qftTimeEnabled||a.method!=b.method||a.orbitMode!=b.orbitMode||
       a.iterations!=b.iterations||a.spectralOrder!=b.spectralOrder||a.palette!=b.palette||
       !sameComplex(a.c,b.c)||!sameComplex(a.alpha,b.alpha)||!sameComplex(a.seed,b.seed)||
       !sameDouble(a.spectralD,b.spectralD)||!sameDouble(a.spectralWeight,b.spectralWeight)||
       !sameDouble(a.bands,b.bands)||!sameDouble(a.displayExposure,b.displayExposure)||
       !sameDouble(a.qftColorCycles,b.qftColorCycles)||!sameDouble(a.qftColorShift,b.qftColorShift)||
       !sameDouble(a.qftColorSaturation,b.qftColorSaturation)||!sameDouble(a.qftColorGamma,b.qftColorGamma)||
       !sameDouble(a.qftColorBlack,b.qftColorBlack)||!sameDouble(a.qftColorWhite,b.qftColorWhite)||
       !sameDouble(a.qftDrivePhase,b.qftDrivePhase)||!sameDouble(a.qftLinearGain,b.qftLinearGain)||
       !sameDouble(a.qftQuadraticGain,b.qftQuadraticGain)||!sameDouble(a.qftPoleGain,b.qftPoleGain)||
       !sameDouble(a.qftStepRelaxation,b.qftStepRelaxation)||!sameDouble(a.qftIncrementPhase,b.qftIncrementPhase)||
       !sameDouble(a.qftSourceGain,b.qftSourceGain)||!sameDouble(a.qftSourcePhase,b.qftSourcePhase)||
       !sameDouble(a.qftCubicGain,b.qftCubicGain)||!sameDouble(a.qftCubicPhase,b.qftCubicPhase)||
       !sameDouble(a.qftConjugateGain,b.qftConjugateGain)||!sameDouble(a.qftConjugatePhase,b.qftConjugatePhase)||
       !sameDouble(a.qftDomainRotation,b.qftDomainRotation)||!sameDouble(a.qftDomainScale,b.qftDomainScale)||
       !sameDouble(a.qftDomainAspect,b.qftDomainAspect)||!sameDouble(a.qftDomainShear,b.qftDomainShear)||
       !sameDouble(a.qftRadialPower,b.qftRadialPower)||!sameDouble(a.qftAngularTwist,b.qftAngularTwist)||
       !sameDouble(a.hue,b.hue))return false;
    for(std::size_t i=0;i<3;++i)
        if(!sameDouble(a.cameras[i].x,b.cameras[i].x)||
           !sameDouble(a.cameras[i].y,b.cameras[i].y)||
           !sameDouble(a.cameras[i].span,b.cameras[i].span))return false;
    return true;
}

// Inclusive, strictly increasing timestamps. Multiplication follows the
// bounded ratio so a finite horizon cannot overflow in an intermediate i*H.
// The exact supplied horizon is retained, including represented grid horizons.
inline std::vector<double> sampleTimes(double horizon,std::size_t count) {
    if(!(horizon>0)||!std::isfinite(horizon)||count<2)
        throw std::invalid_argument("QFT prerender requires a finite positive horizon and at least two frames");
    std::vector<double> times(count);
    times.front()=0.;
    const double intervals=static_cast<double>(count-1);
    for(std::size_t i=1;i+1<count;++i)
        times[i]=horizon*(static_cast<double>(i)/intervals);
    times.back()=horizon;
    for(std::size_t i=1;i<count;++i)
        if(!std::isfinite(times[i])||!(times[i]>times[i-1]))
            throw std::invalid_argument("QFT prerender timestamps are not distinct in double precision");
    return times;
}

// Play resumes a finite cursor strictly before the inclusive final endpoint.
// At or beyond the horizon it replays from t=0. Negative/nonfinite cursors
// also restart at t=0; zero is canonicalized to +0 for exact frame matching.
// No tolerance is used: the representable value immediately below H resumes.
inline double playbackStartTime(double cursor,double horizon) {
    if(!(horizon>0)||!std::isfinite(horizon))
        throw std::invalid_argument("QFT playback requires a finite positive horizon");
    return std::isfinite(cursor)&&cursor>0.&&cursor<horizon?cursor:0.;
}

// times is the immutable ascending finite grid returned by sampleTimes.
// Midpoint ties select the earlier frame. NaN and -infinity select t=0;
// +infinity selects the final frame. Callers display the selected frame's
// actual timestamp, never the unsampled requested time.
inline std::size_t nearestIndex(const std::vector<double>& times,double time) {
    if(times.empty()||!std::isfinite(times.front())||!std::isfinite(times.back())||
       times.front()>times.back())
        throw std::invalid_argument("QFT prerender time grid is empty or invalid");
    if(std::isnan(time)||time<=times.front())return 0;
    if(time>=times.back())return times.size()-1;
    const auto upper=std::lower_bound(times.begin(),times.end(),time);
    const std::size_t index=static_cast<std::size_t>(upper-times.begin());
    if(index==0)return 0;
    if(index>=times.size())return times.size()-1;
    return time-times[index-1]<=times[index]-time?index-1:index;
}

// This checks image content identity, not asynchronous admission. The existing
// cache must separately reject stale generation/stateRevision before insertion.
// GPU metadata-only slots have no CPU pixels and therefore cannot satisfy this
// predicate until a matching completed image has actually been read back.
template<class Frame,class State>
inline bool exactFrame(const Frame& frame,const State& state,int width,int height) {
    if(width<2||height<1||frame.w!=width||frame.h!=height||
       frame.targetW!=width||frame.targetH!=height||frame.stride!=1||
       !std::isfinite(state.qftTime)||!std::isfinite(frame.state.qftTime)||
       !sameScene(frame.state,state)||!sameDouble(frame.state.qftTime,state.qftTime))return false;
    const auto w=static_cast<std::size_t>(width),h=static_cast<std::size_t>(height);
    if(h>std::numeric_limits<std::size_t>::max()/w)return false;
    return frame.pixels.size()==w*h;
}

inline bool isGpuBackend(const std::string& backend) {
    // Match the actual backend prefix, not an embedded rejected-GPU diagnostic
    // inside a CPU-fallback label.
    constexpr const char* prefix="GPU D3D11";
    constexpr std::size_t length=9;
    return backend.compare(0,length,prefix)==0&&
        (backend.size()==length||backend[length]==' '||backend[length]=='/');
}
} // namespace qft_prerender
