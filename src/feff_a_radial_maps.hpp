#pragma once
// Fefferman-A radial-jet and nonlinear-Q2 models. Newton/Halley iterations
// are added numerical dynamics, not Navier-Stokes physical time evolution.
#include "twenty_common.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace feff_a_radial {
using C = twenty_common::C;
using Result = twenty_common::Result;
constexpr double pi=3.141592653589793238462643383279502884;
inline bool finite(C z) { return twenty_common::finite(z); }
inline bool uses_c(int) { return false; }
inline bool uses_lambda(int i) { return i==0 || i==1; }
inline int derivative_order(double lambda) {
  return int(std::lround(std::clamp(lambda,2.0,12.0)));
}
inline int phase_bin(C z) {
  // Center phase bins on integral multiples, so conjugate n=2 roots do not
  // lie on a numerical color boundary. Bins remain visualization labels.
  const int bin=int(std::floor(24.0*(std::arg(z)+pi)/(2*pi)+0.5));
  return (bin%24+24)%24;
}
// E_n(x)=sum_{j=0}^n x^j/j!, along with the sum of magnitudes;
// n<=12 keeps these elementary expressions well within double range.
inline void exponential_polynomials(C x,int n,C& en,C& en1,double& bound,double& bound1) {
  C term=1.; en=term; bound=1.;
  double weight=1.;
  for(int j=1;j<=n;++j) { term*=x/double(j); weight*=std::abs(x)/double(j); en+=term; bound+=weight; }
  term*=x/double(n+1); weight*=std::abs(x)/double(n+1);
  en1=en+term; bound1=bound+weight;
}
// P_n(z)=z^n E_n(1/z), evaluated by a stable small-degree Horner form.
inline void reciprocal_polynomials(C z,int n,C& pn,C& pn1,double& bound,double& bound1) {
  pn=1.; bound=1.; double inverse_factorial=1.;
  for(int j=1;j<=n;++j) {
    inverse_factorial/=double(j); pn=pn*z+inverse_factorial;
    bound=bound*std::abs(z)+inverse_factorial;
  }
  inverse_factorial/=double(n+1);
  pn1=z*pn+inverse_factorial; bound1=std::abs(z)*bound+inverse_factorial;
}
inline Result radial_newton(C z,int order,int iterations,bool reciprocal_chart) {
  Result out;
  constexpr double max_radius=1e4; // numerical guard, not proof of divergence
  for(int k=0;k<twenty_common::limit(iterations);++k) {
    if(!finite(z)||std::abs(z)>max_radius) {out.escaped=true;out.iterations=k;break;}
    out.trap=std::min(out.trap,std::abs(z));
    C next;
    if(!reciprocal_chart) {
      const C x=1.+z; C en,en1; double bound,bound1;
      exponential_polynomials(x,order,en,en1,bound,bound1);
      const C den=double(order+1)*en1;
      if(!finite(den)||!std::isfinite(bound1)) {out.escaped=true;out.iterations=k;break;}
      if(std::abs(den)<1e-14*std::max(1.,double(order+1)*bound1)) {out.pole=true;out.iterations=k;break;}
      const C step=x*en/den;
      if(std::abs(en)<1e-10*bound && std::abs(step)<1e-7) {
        out.converged=true;out.basin=phase_bin(x);out.iterations=k;break;
      }
      next=z+step;
    } else {
      C pn,pn1;double bound,bound1;
      reciprocal_polynomials(z,order,pn,pn1,bound,bound1);
      const C den=double(order+1)*pn1+z*pn;
      const double den_bound=double(order+1)*bound1+std::abs(z)*bound;
      if(!finite(den)||!std::isfinite(den_bound)) {out.escaped=true;out.iterations=k;break;}
      if(std::abs(den)<1e-14*den_bound) {out.pole=true;out.iterations=k;break;}
      next=z*(double(order+1)*pn1)/den;
      // The chart origin is the original infinity, not a root of E_n.
      if(std::abs(z)>1e-10 && std::abs(pn)<1e-10*bound && std::abs(next-z)<1e-7) {
        out.converged=true;out.basin=phase_bin(C(1.)/z);out.iterations=k;break;
      }
    }
    if(!finite(next)) {out.escaped=true;out.iterations=k+1;break;}
    z=next;out.iterations=k+1;
  }
  out.final_z=z;return out;
}
inline Result halley(C z,int iterations,bool square_chart,bool orbit_trap=false) {
  Result out; constexpr double max_radius=1e60;
  constexpr double critical_imag=0.408248290463863016366214012450982;
  double critical_distance=1e12;
  for(int k=0;k<twenty_common::limit(iterations);++k) {
    if(!finite(z)||std::abs(z)>max_radius) {out.escaped=true;out.iterations=k;break;}
    out.trap=std::min(out.trap,std::abs(z));
    if(orbit_trap) critical_distance=std::min(critical_distance,
      std::min(std::abs(z-C(0.,critical_imag)),std::abs(z+C(0.,critical_imag))));
    if(std::abs(z)<1e-8) {out.converged=true;out.basin=0;out.iterations=k;break;}
    if(square_chart) {
      if(std::abs(z-1.)<1e-8) {out.converged=true;out.basin=1;out.iterations=k;break;}
      const C den=6.*z*z-3.*z+1.;
      const double den_scale=6.*std::norm(z)+3.*std::abs(z)+1.;
      if(std::abs(den)<1e-14*den_scale) {out.pole=true;out.iterations=k;break;}
      // H(w)^2 = s * [s*(3s+1)/(6s^2-3s+1)]^2, s=w^2.
      const C ratio=z*(3.*z+1.)/den;
      const C next=z*ratio*ratio;
      if(!finite(next)){out.escaped=true;out.iterations=k+1;break;}
      z=next;
    } else {
      if(std::abs(z-1.)<1e-8 || std::abs(z+1.)<1e-8) {
        out.converged=true;out.basin=std::abs(z-1.)<std::abs(z+1.)?1:2;out.iterations=k;break;
      }
      const C z2=z*z, den=6.*z2*z2-3.*z2+1.;
      const double den_scale=6.*std::norm(z2)+3.*std::abs(z2)+1.;
      if(std::abs(den)<1e-14*den_scale) {out.pole=true;out.iterations=k;break;}
      const C ratio=z2*(3.*z2+1.)/den;
      const C next=z*ratio;
      if(!finite(next)){out.escaped=true;out.iterations=k+1;break;}
      z=next;
    }
    out.iterations=k+1;
  }
  if(orbit_trap && !out.pole) {
    // A numerical orbit-trap field at the Schwarzian zeros, not a proof of
    // basin membership or a claim of actual NSE time evolution.
    out.field=true;out.value=1.0/(1.0+8.0*critical_distance);
  }
  out.final_z=z;return out;
}
inline Result evaluate(int i,C pixel,C /*c*/,double lambda,int iterations,double /*bailout*/) {
  if(!finite(pixel)||!std::isfinite(lambda)||i<0||i>4) {Result out;out.pole=true;out.final_z=pixel;return out;}
  if(i<2)return radial_newton(pixel,derivative_order(lambda),iterations,i==1);
  return halley(pixel,iterations,i==3,i==4);
}
} // namespace feff_a_radial
