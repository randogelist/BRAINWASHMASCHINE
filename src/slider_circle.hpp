#pragma once
#include <algorithm>
#include <cmath>
#include <complex>

// Slider circles live in the normalized [0,1]^2 coordinates of two distinct
// continuous controls. A phase-zero path starts exactly at the selected
// values; fitting is checked before starting, never by clamping samples.
namespace slider_circle {
struct Axis { double lo=0,hi=0,value=0; };
inline bool valid(const Axis& a) {
    return std::isfinite(a.lo)&&std::isfinite(a.hi)&&std::isfinite(a.value)&&
           a.hi>a.lo&&std::isfinite(a.hi-a.lo)&&a.value>=a.lo&&a.value<=a.hi;
}
inline double normalize(const Axis& a) {return (a.value-a.lo)/(a.hi-a.lo);}
inline bool fits(const Axis& x,const Axis& y,double r,bool flipX=false,bool swap=false) {
    if(!valid(x)||!valid(y)||!std::isfinite(r)||r<=0.||r>.5)return false;
    const double first=normalize(swap?y:x);
    const double u=flipX?1.-first:first,v=normalize(swap?x:y);
    return u-2.*r>=0. && v-r>=0. && v+r<=1.;
}
inline std::complex<double> initial(const Axis& x,const Axis& y,bool flipX=false,bool swap=false) {
    const double first=normalize(swap?y:x);
    return {flipX?1.-first:first,normalize(swap?x:y)};
}
inline bool map(const Axis& x,const Axis& y,std::complex<double> p,double& a,double& b,bool flipX=false,bool swap=false) {
    if(!valid(x)||!valid(y)||!std::isfinite(p.real())||!std::isfinite(p.imag()))return false;
    // Float rounding at a mathematically exact boundary may be a few ulps
    // outside; accept only a tiny tolerance, not arbitrary clipped paths.
    constexpr double tol=1e-12;
    if(p.real() < -tol||p.real()>1.+tol||p.imag() < -tol||p.imag()>1.+tol)return false;
    const double u=flipX ? 1.-std::max(0.,std::min(1.,p.real())) : std::max(0.,std::min(1.,p.real()));
    const double v=std::max(0.,std::min(1.,p.imag()));
    a=x.lo+(x.hi-x.lo)*(swap?v:u);b=y.lo+(y.hi-y.lo)*(swap?u:v);
    return std::isfinite(a)&&std::isfinite(b);
}
}
