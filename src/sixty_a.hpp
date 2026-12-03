#pragma once
// Finite exploratory dynamics; threshold, pole and basin labels are numerical.
#include "twenty_common.hpp"

namespace sixty_a {
using twenty_common::C;
using twenty_common::Result;
inline bool uses_c(int i) {return i>=1 && i<5;}
inline bool uses_lambda(int i) {return i==1 || i==3;}
inline bool finite(C z) {return twenty_common::finite(z);}
constexpr double pi=3.141592653589793238462643383279502884;

inline int nearest_cube_root(C z,double &dist) {
  constexpr double h=.866025403784438646763723170752936183;
  const C roots[3]={C(1.,0.),C(-.5,h),C(-.5,-h)};
  int best=0;dist=std::abs(z-roots[0]);
  for(int j=1;j<3;++j){const double d=std::abs(z-roots[j]);if(d<dist){dist=d;best=j;}}
  return best;
}
// Roots of sin(z)=c are asin(c)+2k*pi and pi-asin(c)+2k*pi.
// The modular root index is only used as a colour label.
inline int sine_root(C z,C c,double &distance) {
  const C r=std::asin(c),s=pi-r;
  const double kr=std::round((z.real()-r.real())/(2.*pi));
  const double ks=std::round((z.real()-s.real())/(2.*pi));
  const double dr=std::abs(z-(r+2.*pi*kr));
  const double ds=std::abs(z-(s+2.*pi*ks));
  const bool second=ds<dr;
  distance=second?ds:dr;
  const double ki=second?ks:kr;
  const int mod=int(std::fmod(std::abs(ki),6.));
  return (second?6:0)+mod;
}
inline Result evaluate(int i,C pixel,C c,double lambda,int iterations,double bailout) {
  Result out;
  if(i<0 || i>=5){out.pole=true;out.final_z=pixel;return out;}
  const int limit=twenty_common::limit(iterations);
  const double cap=twenty_common::cutoff(bailout);
  // Burning Ship is a parameter portrait with the pixel as w and z0=0.
  C z=i==0?C(0.,0.):pixel;
  for(int n=0;n<limit;++n) {
    if(!finite(z)){out.pole=true;out.iterations=n;break;}
    if(i!=2 && i!=4 && std::abs(z)>cap){out.escaped=true;out.iterations=n;break;}
    // Newton iterates can return after an excursion; guard only extreme values.
    if((i==2 && (std::abs(z.imag())>300. || std::abs(z.real())>1e7)) ||
       (i==4 && std::abs(z)>1e60)) {out.pole=true;out.iterations=n;break;}
    out.trap=std::min(out.trap,std::abs(z));
    C next;
    if(i==0) {
      const C folded(std::abs(z.real()),std::abs(z.imag()));
      next=folded*folded+pixel;
    } else if(i==1) {
      const C t=lambda*z;
      if(t.real()>600.) {out.escaped=true;out.iterations=n;break;}
      next=std::exp(t)+c;
    } else if(i==2) {
      const C f=std::sin(z)-c,df=std::cos(z);
      if(!finite(f)||!finite(df)){out.pole=true;out.iterations=n;break;}
      if(std::abs(f)<1e-9 && std::abs(df)>1e-12 && std::abs(f/df)<1e-7) {
        double distance=0.;const int basin=sine_root(z,c,distance);
        if(distance<1e-5){out.converged=true;out.basin=basin;out.iterations=n;break;}
      }
      if(std::abs(df)<1e-12){out.pole=true;out.iterations=n;break;}
      next=z-f/df;
    } else if(i==3) {
      const C z2=z*z,den=2.*z2-1.;
      if(std::abs(den)<1e-12){out.pole=true;out.iterations=n;break;}
      next=(4.*z2*z-3.*z+lambda)/den+c;
    } else {
      const C z2=z*z,z3=z2*z,den=3.*z2*(1.-c);
      // The original rational function is undefined when z^3=c, including
      // removable cases; don't mislabel those points as converged roots.
      if(std::abs(z3-c)<1e-12 || std::abs(1.-c)<1e-12) {
        out.pole=true;out.iterations=n;break;
      }
      if(std::abs(z3-1.)<1e-9) {
        double distance=0.;const int basin=nearest_cube_root(z,distance);
        if(distance<1e-5){out.converged=true;out.basin=basin;out.iterations=n;break;}
      }
      if(std::abs(den)<1e-12){out.pole=true;out.iterations=n;break;}
      next=z-((z3-1.)*(z3-c))/den;
    }
    if(!finite(next)){out.pole=true;out.iterations=n;break;}
    z=next;out.iterations=n+1;
  }
  out.final_z=z;return out;
}
} // namespace sixty_a
