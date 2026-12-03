#pragma once
// Finite synthetic transfer portraits calibrated by Fefferman-A linear jets.
// The substitution and discriminant iteration are added dynamics, not NSE time.
#include "twenty_common.hpp"
#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>

namespace a_thue_cantor {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline bool finite(C z) { return twenty_common::finite(z); }
inline bool uses_c(int) { return false; }
inline bool uses_lambda(int i) { return i==0 || i==2; }

constexpr double coupling0=530.0/(27.0*7.4161984870956629487); // sqrt(55)
constexpr double invariant0=14045.0/8019.0;

// A=[[eta,-1],[1,0]], B=[[eta-v,-1],[1,0]], and
// A_{n+1}=A_n B_n, B_{n+1}=B_n A_n.
// tau1=eta(eta-v)-2, tau2=tau1^2-v^2-2,
// tau_{n+2}=tau_n^2(tau_{n+1}-2)+2 for n>=1.
// A finite threshold crossing is a numerical observation, not a proof of
// an unbounded trace orbit. lambda=1 uses the A-jet calibrated coupling.
inline Result energy_trace(C energy,double lambda,int iterations,double bailout) {
  Result out; out.final_z=energy;
  if(!finite(energy)||!std::isfinite(lambda)) {out.pole=true;return out;}
  const C eta=(energy-25.)/std::sqrt(495.);
  const double v=lambda*coupling0;
  if(!std::isfinite(v)){out.pole=true;return out;}
  C x=eta*(eta-v)-2.;
  C y=x*x-v*v-2.;
  const double cap=twenty_common::cutoff(bailout);
  for(int n=0;n<twenty_common::limit(iterations);++n) {
    if(!finite(x)||!finite(y)||std::max(std::abs(x),std::abs(y))>cap) {
      out.escaped=true;out.iterations=n;break;
    }
    out.trap=std::min(out.trap,std::min(std::abs(x),std::abs(y-C(2.,0.))));
    C next=x*x*(y-C(2.,0.))+C(2.,0.);
    x=y;y=next;out.iterations=n+1;
    if(!finite(y)||std::max(std::abs(x),std::abs(y))>cap){out.escaped=true;break;}
  }
  out.final_z=y;
  if(!finite(y))out.escaped=true;
  return out;
}

// Real 2D slice (x,y) of the noninvertible trace map, encoded as pixel
// x+i*y. T(x,2)=(2,2), T^2(0,y)=(2,2); those are critical curves.
inline Result critical_plane(C pixel,int iterations,double bailout) {
  Result out;out.final_z=pixel;
  if(!finite(pixel)){out.pole=true;return out;}
  double x=pixel.real(),y=pixel.imag();
  const double cap=twenty_common::cutoff(bailout);
  for(int n=0;n<twenty_common::limit(iterations);++n) {
    if(!std::isfinite(x)||!std::isfinite(y)||std::max(std::abs(x),std::abs(y))>cap) {
      out.escaped=true;out.iterations=n;break;
    }
    out.trap=std::min(out.trap,std::min(std::abs(x),std::abs(y-2.)));
    const double next=x*x*(y-2.)+2.;
    x=y;y=next;out.iterations=n+1;
    if(!std::isfinite(y)||std::max(std::abs(x),std::abs(y))>cap){out.escaped=true;break;}
  }
  out.final_z=C(x,y);
  if(!finite(out.final_z))out.escaped=true;
  return out;
}

// Iterated discriminant of a separately chosen two-site continuation.
// gamma=2+(v_0*g)^2/4; |g|=1 uses the A-jet Jacobi compression.
// Since R^2-R=gamma, |z|>R implies strict divergence mathematically.
inline Result discriminant_cantor(C z,double lambda,int iterations) {
  Result out;out.final_z=z;
  if(!finite(z)||!std::isfinite(lambda)){out.pole=true;return out;}
  const double gamma=2.+invariant0*lambda*lambda;
  if(!std::isfinite(gamma)){out.pole=true;return out;}
  const double radius=.5*(1.+std::sqrt(1.+4.*gamma));
  if(!std::isfinite(radius)){out.pole=true;return out;}
  // Roundoff slack prevents tiny sub-ulp perturbations at the fixed radius
  // from being recorded as exact escape. Membership remains finite precision.
  const double threshold=radius+16.*std::numeric_limits<double>::epsilon()*std::max(1.,radius);
  for(int n=0;n<twenty_common::limit(iterations);++n) {
    if(!finite(z)||std::abs(z)>threshold){out.escaped=true;out.iterations=n;break;}
    out.trap=std::min(out.trap,std::abs(z));
    z=z*z-gamma;out.iterations=n+1;
    if(!finite(z)||std::abs(z)>threshold){out.escaped=true;break;}
  }
  out.final_z=z;
  if(!finite(z))out.escaped=true;
  return out;
}

inline Result evaluate(int i,C pixel,C /*c*/,double lambda,int iterations,double bailout) {
  if(i==0)return energy_trace(pixel,lambda,iterations,bailout);
  if(i==1)return critical_plane(pixel,iterations,bailout);
  if(i==2)return discriminant_cantor(pixel,lambda,iterations);
  Result out;out.final_z=pixel;out.pole=true;return out;
}
} // namespace a_thue_cantor
