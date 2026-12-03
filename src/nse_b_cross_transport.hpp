#pragma once
// Synthetic composition of two periodic-shear displacements.  This is a
// finite-time tangent-growth portrait, not an NSE trajectory or theorem.
#include "twenty_common.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace nse_b_cross_transport {
using C = twenty_common::C;
using Result = twenty_common::Result;
constexpr double q = 0.367879441171442321595523770161460867;
constexpr double pi = 3.141592653589793238462643383279502884;
constexpr int terms = 16;

// The omitted displacement and derivative tails satisfy, for kappa >= 0,
// |tail D| <= q^(K+1)/[(K+1)^2(1-q)] and
// |tail D'| <= 2*pi*q^(K+1)/[(K+1)(1-q)] before multiplication by gamma.
struct Prepared {
  std::array<double,terms> displacement{};
  std::array<double,terms> derivative{};
  bool valid = false;
};

// Build once per scene: no exponentials occur inside the pixel/iteration loop.
inline Prepared prepare(double gamma,double kappa) {
  Prepared out;
  if(!std::isfinite(gamma)||!std::isfinite(kappa)||kappa<0.) return out;
  double qk=1.;
  for(int k=1;k<=terms;++k) {
    qk*=q;
    const double kk=double(k)*double(k);
    const double w=gamma*qk*(-std::expm1(-kappa*kk))/kk;
    if(!std::isfinite(w))return out;
    out.displacement[std::size_t(k-1)]=w;
    out.derivative[std::size_t(k-1)]=-2.*pi*double(k)*w;
    if(!std::isfinite(out.derivative[std::size_t(k-1)]))return out;
  }
  out.valid=true;
  return out;
}

inline double wrap(double x) { return x-std::floor(x); }

// Returns (gamma D_K(y), gamma D'_K(y)), using a harmonic recurrence.
inline void displacement_and_slope(const Prepared& p,double y,double& d,double& slope) {
  const double angle=2.*pi*y;
  const double c=std::cos(angle),s=std::sin(angle);
  double ck=c,sk=s;d=0.;slope=0.;
  for(int k=0;k<terms;++k) {
    d+=p.displacement[std::size_t(k)]*ck;
    slope+=p.derivative[std::size_t(k)]*sk;
    const double nextc=ck*c-sk*s;
    sk=sk*c+ck*s;ck=nextc;
  }
}

// Derivative of (x',y')=(x+gamma D(y),y+gamma D(x')) is
// [[1, v], [u, 1+u*v]], where u=gamma D'(x'), v=gamma D'(y).
// Its determinant is identically one; angular seams are torus chart seams.
inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations) {
  Result out;
  if(!p.valid || !twenty_common::finite(pixel)) {out.cutoff=true;out.final_z=pixel;return out;}
  double x=wrap(pixel.real()),y=wrap(pixel.imag());
  double vx=1.,vy=0.,log_growth=0.;
  const int count=twenty_common::limit(iterations);
  for(int n=0;n<count;++n) {
    double dx,dy,drx,dry;
    displacement_and_slope(p,y,dx,dry);
    const double next_x=x+dx;
    if(!std::isfinite(next_x)||!std::isfinite(dry)) {out.cutoff=true;out.iterations=n;break;}
    x=wrap(next_x);
    displacement_and_slope(p,x,dy,drx);
    const double next_y=y+dy;
    if(!std::isfinite(next_y)||!std::isfinite(drx)) {out.cutoff=true;out.iterations=n;break;}
    y=wrap(next_y);
    const double nx=vx+dry*vy;
    const double ny=vy+drx*nx;
    const double norm=std::hypot(nx,ny);
    if(!std::isfinite(y)||!std::isfinite(norm)||norm<=0.) {out.cutoff=true;out.iterations=n;break;}
    log_growth+=std::log(norm);vx=nx/norm;vy=ny/norm;
    if(!std::isfinite(log_growth)) {out.cutoff=true;out.iterations=n;break;}
    out.iterations=n+1;
  }
  out.final_z=C(x,y);
  if(out.cutoff)return out;
  out.field=true;
  // Neutral tangent growth is the midpoint; finite-time contraction and
  // growth remain distinguishable without claiming asymptotic chaos.
  out.value=.5+.5*std::tanh(3.*log_growth/double(count));
  return out;
}

inline Result evaluate(C pixel,double gamma,double kappa,int iterations,double /*bailout*/=4.) {
  return evaluatePrepared(pixel,prepare(gamma,kappa),iterations);
}
} // namespace nse_b_cross_transport
