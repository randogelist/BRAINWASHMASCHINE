#pragma once
// Finite numerical dynamical portraits. Cutoffs are not proofs of escape.
#include "twenty_common.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace eighty_a {
using C=twenty_common::C;
using Result=twenty_common::Result;
constexpr double pi=3.141592653589793238462643383279502884;
inline bool uses_c(int i) { return i>=0 && i<10; }
inline bool uses_lambda(int i) { return i>=0 && i<10 && i!=2; }
inline bool finite(C z){return twenty_common::finite(z);}
inline int phase(C z) {
  return std::clamp(int(std::floor(12.*(std::arg(z)+pi)/(2.*pi))),0,11);
}
inline Result evaluate(int idx,C pixel,C c,double lambda,int iterations,double bailout) {
  Result o;
  if(idx<0 || idx>=10){o.pole=true;o.final_z=pixel;return o;}
  const int lim=twenty_common::limit(iterations);
  const double cap=twenty_common::cutoff(bailout);
  C z=idx==7?c:pixel, old1=0.,old2=0., w(0.,.2);
  // Rotation alpha is irrational; finite time uses ordinary floating-point.
  constexpr double alpha=.6180339887498948482;
  for(int n=0;n<lim;++n) {
    if(!finite(z)||(idx==5&&!finite(w))) {o.escaped=true;o.iterations=n;break;}
    double extent=std::abs(z);
    if(idx==5)extent=std::max(extent,std::abs(w));
    // Newton iterates can legitimately return after large excursions.
    if((idx!=2 && extent>cap)||(idx==2 && extent>1e40)) {
      o.escaped=true;o.iterations=n;break;
    }
    o.trap=std::min(o.trap,std::abs(z));
    C next=0.;
    if(idx==0) {
      // Symmetric triple pole field, zero at infinity to first order.
      // lambda=0 means the perturbation is absent, including at its poles.
      C force=0.;
      if(lambda!=0.) {
        if(std::abs(z)<1e-12 || std::abs(z-1.)<1e-12 || std::abs(z+1.)<1e-12) {
          o.pole=true;o.iterations=n;break;
        }
        force=1./(z-1.)+1./(z+1.)-2./z;
      }
      next=z*z+c+lambda*force;
    } else if(idx==1) {
      // Anti-holomorphic rational Julia dynamics.
      const C q=std::conj(z), den=1.+q*q;
      if(lambda!=0. && std::abs(den)<1e-12){o.pole=true;o.iterations=n;break;}
      next=q*q+c+(lambda==0.?C(0.,0.):lambda/den);
    } else if(idx==2) {
      // Newton map for z^3-3z+c; final root phase is a visual basin label.
      const C f=z*z*z-3.*z+c, df=3.*z*z-3.;
      if(!finite(f)||!finite(df)){o.escaped=true;o.iterations=n;break;}
      if(std::abs(f)<1e-9 && std::abs(df)>1e-12 && std::abs(f/df)<1e-7) {
        o.converged=true;o.basin=phase(z);o.iterations=n;break;
      }
      if(std::abs(df)<1e-12){o.pole=true;o.iterations=n;break;}
      next=z-f/df;
    } else if(idx==3) {
      // Two lags carry an initially zero discrete derivative of the past.
      next=z*z+c+lambda*(old1-old2);
      old2=old1; old1=z;
    } else if(idx==4) {
      const double angle=2.*pi*std::fmod(double(n)*alpha,1.);
      next=z*z+c+lambda*C(std::cos(angle),std::sin(angle));
    } else if(idx==5) {
      // Conjugate cross-coupling and multiplicative companion, updated simultaneously.
      next=z*z+c+lambda*std::conj(w);
      const C nw=z*w+c-lambda*w;
      if(!finite(nw)){o.escaped=true;o.iterations=n;break;}
      w=nw;
    } else if(idx==6) {
      // Alternating different maps. c is the complex logistic multiplier.
      next=(n%2==0)?c*z*(1.-z):z*z+lambda;
    } else if(idx==7) {
      // Quartic parameter portrait; critical points satisfy z^3=lambda.
      // c is a selectable starting point, not automatically a critical point.
      const C z2=z*z; next=z2*z2-4.*lambda*z+pixel;
    } else if(idx==8) {
      // Entire transcendental feedback with genuine essential infinity.
      if(std::abs(z.imag())>300.){o.escaped=true;o.iterations=n;break;}
      const C s=std::sin(z);
      next=s*s+c+lambda*z;
    } else {
      // Composition of a quadratic with itself plus linear feedback.
      const C q=z*z+c;
      next=q*q+lambda*z;
    }
    if(!finite(next)){o.escaped=true;o.iterations=n;break;}
    z=next;o.iterations=n+1;
  }
  o.final_z=z;
  return o;
}
} // namespace eighty_a
