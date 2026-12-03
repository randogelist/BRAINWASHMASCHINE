#pragma once
// Finite numerical slices through five complex state/time dynamical systems.
// Magnitude cutoffs are display classifications, not certified escape tests.
#include <algorithm>
#include <cmath>
#include <complex>
#include "twenty_common.hpp"

namespace twenty_b {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline bool finite(C z) {return twenty_common::finite(z);}
inline bool uses_c(int i) { return i>=0 && i<5; }
inline bool uses_lambda(int i) { return i>=0 && i<5 && i!=2; }
// Simultaneous step: z and w on the right are both old states. Return false on
// a floating-point overflow hazard; this is a numerical cutoff, not a pole.
inline bool advance(int index,int n,C c,double lambda,C &z,C &w) {
  if(!finite(z)||!finite(w)||!finite(c)||!std::isfinite(lambda)) return false;
  C nz,nw=w;
  switch(index) {
    case 0: // Complex Henon map from a 2x2 Schur-complement expression.
      nz=c+w-z*z;nw=lambda*z;break;
    case 1: // Two quadratic nodes with antisymmetric linear coupling.
      nz=z*z+c+lambda*w;nw=w*w+c-lambda*z;break;
    case 2: { // Deterministic periodic degree and orientation forcing.
      if((n&1)==0) nz=z*z+c;
      else {const C t=std::conj(z);nz=t*t*t+c;}
      break;
    }
    case 3: { // Complex standard map: simultaneous momentum then position.
      if(std::abs(z.imag())>600.)return false;
      const C np=w-lambda*std::sin(z);nz=z+np;nw=np;break;
    }
    case 4: { // Symmetric two-state exponential Volterra-type update.
      const C e1=lambda*(1.-w),e2=lambda*(z-1.);
      if(e1.real()>600. || e2.real()>600.)return false;
      nz=z*std::exp(e1);nw=w*std::exp(e2);break;
    }
    default:return false;
  }
  if(!finite(nz)||!finite(nw))return false;
  z=nz;w=nw;return true;
}
inline Result evaluate(int index,C pixel,C c,double lambda,int iterations,double bailout) {
  Result out;
  if(index<0||index>=5){out.pole=true;out.final_z=pixel;return out;}
  C z=pixel,w=index==3?c:index==4?1.+c:C(0.,0.);
  const int limit=std::max(1,std::min(4096,iterations));
  const double bail=std::max(2.,std::min(1000.,bailout));
  for(int n=0;n<limit;++n){
    const double sz=std::abs(z),sw=std::abs(w);
    if(!finite(z)||!finite(w)||!std::isfinite(sz)||!std::isfinite(sw)||
       std::max(sz,sw)>bail){out.iterations=n;out.escaped=true;break;}
    out.trap=std::min(out.trap,sz);
    if(!advance(index,n,c,lambda,z,w)) {out.iterations=n;out.escaped=true;break;}
    out.iterations=n+1;
  }
  out.final_z=z;return out;
}
} // namespace twenty_b
