#pragma once
// Finite exploratory renderings. A finite cutoff is not a proof of escape.
#include "twenty_common.hpp"

namespace twenty_a {
using twenty_common::C;
using twenty_common::Result;

inline bool uses_c(int index) { return index>=0 && index<5 && index!=3; }
inline bool uses_lambda(int index) { return index>=0 && index<5 && index!=2; }

// For index 3, c is the pixel-dependent parameter w, not the GUI's c.
// Returns false at a numerical pole or non-finite evaluation.
inline bool step(int index,C z,C c,double lambda,C &next) {
  const C z2=z*z;
  switch(index) {
    case 0: { // McMullen reciprocal cubic
      C reciprocal=0.;
      if(lambda!=0.) {
        if(std::abs(z2)<1e-12) return false;
        reciprocal=lambda/z2;
      }
      next=z2*z+reciprocal+c;
      break;
    }
    case 1: { // cubic Blaschke-type rational dynamics
      const C denominator=1.-std::conj(c)*z;
      if(std::abs(denominator)<1e-12) return false;
      next=z2*(z-c)/denominator+lambda;
      break;
    }
    case 2: { // Newton map for reciprocal quartic
      const C p=z2*z2+c*z2+1.;
      const C dp=4.*z2*z+2.*c*z;
      if(std::abs(dp)<1e-12) return false;
      next=z-p/dp;
      break;
    }
    case 3: // parameter c is w; critical starting point computed in evaluate
      next=z2*z-3.*lambda*z+c;
      break;
    case 4: {
      const C denominator=1.+lambda*z2;
      if(std::abs(denominator)<1e-12) return false;
      next=(z2*z+c)/denominator;
      break;
    }
    default:return false;
  }
  return twenty_common::finite(next);
}

// Numerically classify the four explicit reciprocal quartic roots, including
// collisions. Basin labels identify the closest analytic root approximation.
inline int nearest_root(C z,C c,double &distance) {
  const C disc=std::sqrt(c*c-C(4.,0.));
  const C r=std::sqrt((-c+disc)/2.);
  const C s=std::sqrt((-c-disc)/2.);
  const C roots[4]={r,-r,s,-s};
  int best=0;distance=std::abs(z-roots[0]);
  for(int j=1;j<4;++j) {
    const double d=std::abs(z-roots[j]);
    if(d<distance){distance=d;best=j;}
  }
  return best;
}

inline Result evaluate(int index,C pixel,C c,double lambda,int iterations,double bailout) {
  Result out;
  const int nmax=twenty_common::limit(iterations);
  const double threshold=twenty_common::cutoff(bailout);
  // This image is a parameter portrait: one tracked critical point
  // z0=sqrt(lambda) for F_w(z)=z^3-3lambda*z+w. It does not track both.
  C z=index==3 ? std::sqrt(C(lambda,0.)) : pixel;
  const C map_c=index==3 ? pixel : c;
  for(int k=0;k<nmax;++k) {
    if(!twenty_common::finite(z)) {out.pole=true;out.iterations=k;break;}
    if(index!=2 && std::abs(z)>threshold) {
      out.escaped=true;out.iterations=k;break;
    }
    // Newton points can return after large excursions; mark an extreme
    // numerical overflow guard separately as indeterminate.
    if(index==2 && std::abs(z)>1e70) {out.pole=true;out.iterations=k;break;}
    out.trap=std::min(out.trap,std::abs(z));
    if(index==2) {
      const C z2=z*z, p=z2*z2+c*z2+1.;
      if(twenty_common::finite(p) && std::abs(p)<1e-9) {
        double distance=0.;const int basin=nearest_root(z,c,distance);
        if(distance<1e-5) {
          out.iterations=k;out.converged=true;out.basin=basin;break;
        }
      }
    }
    C next;
    if(!step(index,z,map_c,lambda,next)) {out.iterations=k;out.pole=true;break;}
    z=next;out.iterations=k+1;
  }
  out.final_z=z;
  return out;
}
} // namespace twenty_a
