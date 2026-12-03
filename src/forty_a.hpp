#pragma once
// Five finite numerical portraits. Cutoffs and periodicity checks are display
// classifications, not certifications of infinite dynamical behavior.
#include "twenty_common.hpp"

namespace forty_a {
using twenty_common::C;
using twenty_common::Result;
inline bool uses_c(int i) {return i>=1 && i<5;}
inline bool uses_lambda(int i) {return i>=2 && i<5;}
inline bool finite(C z) {return twenty_common::finite(z);}
inline int phase_bin(C z) {
  constexpr double pi=3.141592653589793238462643383279502884;
  return std::clamp(int(std::floor(12.*(std::arg(z)+pi)/(2.*pi))),0,11);
}
inline int nearest_cubic_root(C z,double &dist) {
  constexpr double h=.866025403784438646763723170752936183;
  const C roots[3]={C(1.,0.),C(-.5,h),C(-.5,-h)};
  int best=0;dist=std::abs(z-roots[0]);
  for(int j=1;j<3;++j) {const double d=std::abs(z-roots[j]);
    if(d<dist){dist=d;best=j;}}
  return best;
}

inline Result evaluate(int i,C pixel,C c,double lambda,int iterations,double bailout) {
  Result out;
  if(i<0 || i>=5){out.pole=true;out.final_z=pixel;return out;}
  const int nmax=twenty_common::limit(iterations);
  const double threshold=twenty_common::cutoff(bailout);
  // Magnet is a seeded parameter portrait: the pixel is w, initial z is 0.
  C z=i==0 ? C(0.,0.) : pixel;
  C old=i==1 ? pixel : C(0.,0.);
  if(i==1)z=pixel+c; // second, displaced secant seed
  C auxiliary=i==3 ? c : C(0.,0.);
  C previous=0.;bool have_previous=false;
  for(int k=0;k<nmax;++k) {
    if(!finite(z) || (i==1 && !finite(old)) || (i==3 && !finite(auxiliary))) {
      out.pole=true;out.iterations=k;break;
    }
    if(i!=1 && (std::abs(z)>threshold || (i==3 && std::abs(auxiliary)>threshold))) {
      out.escaped=true;out.iterations=k;break;
    }
    // The secant method may return from large excursions, so use an extreme
    // numerical guard rather than claiming mathematical divergence.
    if(i==1 && std::max(std::abs(z),std::abs(old))>1e70) {
      out.pole=true;out.iterations=k;break;
    }
    out.trap=std::min(out.trap,std::abs(z));
    if(i==0 && std::abs(z-C(1.,0.))<1e-8) {
      // Check the original denominator first; otherwise an indeterminate
      // fixed-point candidate at a removable or non-removable singularity
      // could silently be classified as convergence.
      if(std::abs(2.*z+pixel-2.)<1e-12) out.pole=true;
      else {out.converged=true;out.basin=0;}
      out.iterations=k;break;
    }
    if(i==1) {
      const C p=z*z*z-1.;
      if(finite(p) && std::abs(p)<1e-9) {
        double distance=0.;const int root=nearest_cubic_root(z,distance);
        if(distance<1e-5){out.converged=true;out.basin=root;out.iterations=k;break;}
      }
    }
    C next;
    if(i==0) {
      const C numerator=z*z+pixel-1., denominator=2.*z+pixel-2.;
      if(std::abs(denominator)<1e-12){out.pole=true;out.iterations=k;break;}
      const C ratio=numerator/denominator;next=ratio*ratio;
    } else if(i==1) {
      const C p=z*z*z-1.,q=old*old*old-1.,denominator=p-q;
      if(!finite(p)||!finite(q)||std::abs(denominator)<1e-12){out.pole=true;out.iterations=k;break;}
      next=z-p*(z-old)/denominator;old=z;
    } else if(i==2) {
      const C g=z*z+c;
      if(std::abs(z)<=1.) next=g;
      else if(lambda==0.) next=0.;
      else if(std::abs(g)<1e-12){out.pole=true;out.iterations=k;break;}
      else next=lambda/g;
    } else if(i==3) {
      // Both updates use the old pair (z,auxiliary).
      next=z*z+auxiliary;
      const C new_aux=(2.8+.5*lambda)*auxiliary*(1.-auxiliary);
      if(!finite(new_aux)){out.pole=true;out.iterations=k;break;}
      auxiliary=new_aux;
    } else {
      if(std::abs(z.imag())>600.){out.pole=true;out.iterations=k;break;}
      next=lambda*std::cos(z)+c;
    }
    if(!finite(next)){out.pole=true;out.iterations=k;break;}
    if(i==2 || i==4) {
      const double scale=1.+std::max(std::abs(next),std::abs(z));
      const bool fixed=std::abs(next-z)<1e-8*scale;
      const bool two=have_previous && !fixed && std::abs(next-previous)<1e-8*scale;
      if(fixed || two){z=next;out.iterations=k+1;out.converged=true;
        out.basin=phase_bin(z)+(two?12:0);break;}
      previous=z;have_previous=true;
    }
    z=next;out.iterations=k+1;
  }
  out.final_z=z;return out;
}
} // namespace forty_a
