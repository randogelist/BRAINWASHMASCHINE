#pragma once
// Exploratory complex dynamics constructed from the geometric Fourier shear.
// These are finite-orbit portraits, not numerical Navier--Stokes solutions.
#include "twenty_common.hpp"
#include "a48_spec.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace nse_b_ten {
using C = twenty_common::C;
using Result = twenty_common::Result;
// a=exp(-t); t=1 recovers the Fourier weights exp(-k).
// R_a(z)=sum_{k>=1} a^k(z^k+z^-k)/2 in a<|z|<1/a,
// analytically continued to the rational expression used below.
inline constexpr a48_common::Spec specs[10] = {
 {"B Quadratic Shear",      "z^2+c+s R_a(z)",             0.,0.,4.,.30,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,-.16,.19,1},
 {"B Cubic Shear",          "z^3+c+s R_a(z)",             0.,0.,4.,.90,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,.25,.54,1},
 {"B Doubled Harmonic",      "z^2+c+s R_a(z^2)",           0.,0.,4.,.45,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,.15,-.70,1},
 {"B Scale Difference",      "z^2+c+s (R_a(z)-R_(a^2)(z))",  0.,0.,4.,.90,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,.25,.54,1},
 {"B Scale Sum",             "z^2+c+s (R_a(z)+R_(a^2)(z))",  0.,0.,4.,.90,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,.25,.54,1},
 {"B Shear Square",          "z^2+c+s R_a(z)^2",           0.,0.,4.,.65,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,-.70,.27,1},
 {"B Shear Product",         "z^2+c+s z R_a(z)",           0.,0.,4.,1.2,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,-.45,-.45,1},
 {"B Alternating Harmonics", "z^2+c+s R_a(-z)",            0.,0.,4.,.45,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,.15,-.70,1},
 {"B Shifted Newton",        "z-s (R_a(z)-c)/R_a'(z)",    0.,0.,4.,.45,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,.15,-.70,1},
 {"B Shifted Halley",        "z-s 2 f f'/(2 f'^2-f f''), f=R_a(z)-c",  0.,0.,4.,1.7,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,-.16,.19,1}
};
inline bool finite(C z) { return twenty_common::finite(z); }
inline bool rational(C z,double a,C& r) {
  C d1=1.-a*z, d2=z-a;
  if(std::abs(d1)<1e-12 || std::abs(d2)<1e-12) return false;
  r=.5*(a*z/d1+a/d2);
  return finite(r);
}
inline bool derivatives(C z,double a,C& r,C& dr,C& ddr) {
  const C d1=1.-a*z, d2=z-a;
  if(std::abs(d1)<1e-12 || std::abs(d2)<1e-12) return false;
  r=.5*(a*z/d1+a/d2);
  dr=.5*a*(1./(d1*d1)-1./(d2*d2));
  ddr=a*(a/(d1*d1*d1)+1./(d2*d2*d2));
  return finite(r)&&finite(dr)&&finite(ddr);
}
inline int root_basin(C z,C c,double a) {
  // The roots have product one. Handle the degenerate linear equation directly.
  const C A=a*(.5+c), B=-a*a-c*(1.+a*a);
  if(std::abs(A)<1e-14) return 0;
  const C h=-B/(2.*A), d=std::sqrt(h*h-1.);
  return std::abs(z-(h+d)) <= std::abs(z-(h-d)) ? 0 : 1;
}
inline Result evaluate(int i,C pixel,C selected_c,bool julia,double strength,double shape,int iterations,double bailout,double prepared_a=-1.) {
  Result out;
  C c=julia?selected_c:pixel;
  C z=julia?pixel:(i>=8?C(.6,.2):C(0.,0.));
  out.final_z=z;
  if(i<0||i>=10||!finite(z)||!finite(c)||!std::isfinite(strength)||!std::isfinite(shape)) {out.cutoff=true;return out;}
  const double t=std::max(.25,std::min(2.5,shape));
  const double a=(std::isfinite(prepared_a)&&prepared_a>0.&&prepared_a<1.)?prepared_a:std::exp(-t);
  const int count=twenty_common::limit(iterations);
  const double cap=twenty_common::cutoff(bailout);
  for(int n=0;n<count;++n) {
    out.iterations=n;
    if(!finite(z)) {out.cutoff=true;break;}
    if(std::abs(z)>cap) {out.escaped=true;break;}
    C r=0., r2=0., next=0.;
    // At zero strength the rational contribution is absent, including at
    // its former poles. Relaxed Newton/Halley then reduce to the identity.
    if(strength==0.) {
      if(i>=8) {out.iterations=count;break;}
      out.trap=std::min(out.trap,std::abs(z));
      next=(i==1?z*z*z:z*z)+c;
    } else if(i>=8) {
      C dr,ddr;
      if(!derivatives(z,a,r,dr,ddr)) {out.pole=true;break;}
      const C f=r-c;
      out.trap=std::min(out.trap,std::abs(f));
      if(std::abs(f)<1e-9*(1.+std::abs(c))) {
        out.converged=true;out.basin=root_basin(z,c,a);break;
      }
      C den=i==8?dr:2.*dr*dr-f*ddr;
      if(!finite(den)) {out.cutoff=true;break;}
      if(std::abs(den)<1e-12) {out.pole=true;break;}
      next=i==8?z-strength*f/den:z-strength*2.*f*dr/den;
    } else {
      out.trap=std::min(out.trap,std::abs(z));
      const C argument=i==2?z*z:(i==7?-z:z);
      if(!finite(argument)) {out.cutoff=true;break;}
      if(!rational(argument,a,r)) {out.pole=true;break;}
      if((i==3||i==4)&&!rational(z,a*a,r2)) {out.pole=true;break;}
      if(i==3) r-=r2;
      else if(i==4) r+=r2;
      else if(i==5) r*=r;
      else if(i==6) r*=z;
      const C base=i==1?z*z*z:z*z;
      next=base+c+strength*r;
    }
    if(!finite(next)) {out.cutoff=true;out.iterations=n+1;break;}
    z=next;out.iterations=n+1;
  }
  out.final_z=z;
  return out;
}
} // namespace nse_b_ten
