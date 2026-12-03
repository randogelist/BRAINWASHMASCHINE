#pragma once
// Ten finite systems. Escape, poles, convergence and membership are numerical
// classifications; a finite picture does not certify an infinite set.
#include "twenty_common.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace eighty_b {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline bool uses_c(int i) { return i>=0 && i<10 && i!=5; }
inline bool uses_lambda(int i) { return i>=0 && i<10 && i!=5; }
inline bool finite(C z) { return twenty_common::finite(z); }
constexpr double pi=3.141592653589793238462643383279502884;
inline int phase(C z) {
  if(!finite(z)) return 0;
  return std::clamp(int(std::floor(12.*(std::arg(z)+pi)/(2.*pi))),0,11);
}
inline Result evaluate(int index,C pixel,C c,double lambda,int iterations,double bailout) {
  Result out; C z=pixel,w=C(0.,.2);
  const int limit=twenty_common::limit(iterations);
  const double cap=twenty_common::cutoff(bailout);
  if(index<0 || index>=10){out.pole=true;out.final_z=z;return out;}
  if(index==5) {
    // Vicsek cross: retain the center and four corner squares of the 3x3 grid.
    // On boundaries floor chooses the higher-index cell, except at 1.
    for(int n=0;n<limit;++n) {
      double x=z.real(),y=z.imag();
      if(!finite(z)||x<0.||x>1.||y<0.||y>1.) {out.escaped=true;out.iterations=n;break;}
      int ix=std::min(2,int(std::floor(3.*x))),iy=std::min(2,int(std::floor(3.*y)));
      if((ix==1)!=(iy==1)) {out.escaped=true;out.iterations=n;break;}
      out.trap=std::min(out.trap,std::abs(z));
      z=C(3.*x-ix,3.*y-iy);out.iterations=n+1;
    }
    out.final_z=z;return out;
  }
  if(index==1 || index==6) w=0.;
  C previous=0.; bool have_previous=false;
  for(int n=0;n<limit;++n) {
    if(!finite(z)||!finite(w)||std::abs(z)>cap||((index==0||index==1||index==6)&&std::abs(w)>cap)) {
      out.escaped=true;out.iterations=n;break;
    }
    out.trap=std::min(out.trap,std::abs(z));
    C next=0.,nextw=w;
    if(index==0) {
      // Slice of quaternion q=z+w*j, with quaternion constant c + (.1 lambda)j.
      next=z*z-std::norm(w)+c;
      nextw=2.*z.real()*w+C(.1*lambda,0.);
    } else if(index==1) {
      // Delay w_n=z_{n-1}; all components use the old state.
      const C t=std::conj(z);next=t*t+c+lambda*w;nextw=z;
    } else if(index==2) {
      // Damped Newton for z exp(z)=c; color bins report observed root phase.
      const C e=std::exp(z),f=z*e-c,df=e*(z+1.);
      if(!finite(e)||!finite(f)||!finite(df)){out.escaped=true;out.iterations=n;break;}
      out.trap=std::min(out.trap,std::abs(f));
      if(std::abs(f)<1e-9){out.converged=true;out.basin=phase(z);out.iterations=n;break;}
      if(std::abs(df)<1e-12){out.pole=true;out.iterations=n;break;}
      next=z-lambda*f/df;
    } else if(index==3) {
      // Damped Halley for z^4+c*z+1; denominator is 2 f'^2-f f''.
      const C z2=z*z,f=z2*z2+c*z+1.,df=4.*z2*z+c,ddf=12.*z2;
      if(!finite(f)||!finite(df)||!finite(ddf)){out.escaped=true;out.iterations=n;break;}
      out.trap=std::min(out.trap,std::abs(f));
      if(std::abs(f)<1e-9){out.converged=true;out.basin=phase(z);out.iterations=n;break;}
      const C den=2.*df*df-f*ddf;
      if(!finite(den)||std::abs(den)<1e-12){out.pole=true;out.iterations=n;break;}
      next=z-lambda*2.*f*df/den;
    } else if(index==4) {
      // Real-analytic folded Julia with a bounded conjugate feedback.
      next=z*z+c+lambda*std::conj(z)/(1.+std::norm(z));
    } else if(index==6) {
      // Moving denominator with a separately evolved rational memory.
      if(lambda==0.) next=z*z+c;
      else {
        const C den=1.+lambda*w,wd=1.+z*z;
        if(std::abs(den)<1e-12||std::abs(wd)<1e-12){out.pole=true;out.iterations=n;break;}
        next=(z*z+c)/den;nextw=z/wd;
      }
    } else if(index==7) {
      // Trace polynomial of a cubic Chebyshev form plus a two-pole force.
      if(lambda==0.) next=z*z*z-3.*z;
      else {
        C den=z*z-c;
        if(std::abs(den)<1e-12){out.pole=true;out.iterations=n;break;}
        next=z*z*z-3.*z+lambda/den;
      }
    } else if(index==8) {
      // Aitken acceleration of two quadratic steps. Preserve the fixed-point
      // case explicitly rather than evaluating an artificial 0/0.
      const C z1=z*z+c,z2=z1*z1+c,delta=z1-z,den=z2-2.*z1+z;
      if(!finite(z1)||!finite(z2)||!finite(den)){out.escaped=true;out.iterations=n;break;}
      if(std::abs(delta)<1e-12){out.converged=true;out.basin=phase(z);out.iterations=n;break;}
      if(std::abs(den)<1e-12){out.pole=true;out.iterations=n;break;}
      next=z-lambda*delta*delta/den;
    } else {
      // Quadratic reciprocal with linear feedback.
      const C den=z*z+c;
      if(std::abs(den)<1e-12){out.pole=true;out.iterations=n;break;}
      next=1./den+lambda*z;
    }
    if(!finite(next)||!finite(nextw)){out.escaped=true;out.iterations=n+1;z=next;break;}
    if(index==9) {
      // Classify numerical candidates for fixed points and 2-cycles in this
      // non-escaping rational system; all other finite orbits stay unresolved.
      const bool fixed=std::abs(next-z)<1e-8;
      const bool cycle=have_previous&&!fixed&&std::abs(next-previous)<1e-8;
      if(fixed||cycle){z=next;out.converged=true;out.basin=phase(z)+(cycle?12:0);out.iterations=n+1;break;}
      previous=z;have_previous=true;
    }
    z=next;w=nextw;out.iterations=n+1;
  }
  out.final_z=z;return out;
}
} // namespace eighty_b
