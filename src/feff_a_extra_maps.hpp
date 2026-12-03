#pragma once
// Finite models derived from Fefferman-A's jet polynomials and linear jet.
// All iterated dynamics are added numerical constructions, not NSE time.
#include "twenty_common.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace feff_a_extra_maps {
using C=twenty_common::C;
using Result=twenty_common::Result;
constexpr double pi=3.141592653589793238462643383279502884;
inline bool finite(C z){return twenty_common::finite(z);}
inline bool uses_c(int i){return i==2;}
inline bool uses_lambda(int i){return i==2;}
inline int phase_bin(C z){if(!finite(z))return 0;return std::clamp(int(std::floor(12.*(std::arg(z)+pi)/(2.*pi))),0,11);}
// Stable exp(z)-1 for the small z involved in high-order root convergence.
inline C expm1_complex(C z) {
  if(std::abs(z)>.01)return std::exp(z)-C(1.,0.);
  C term=z,sum=z;
  for(int k=2;k<=16;++k){term*=z/double(k);sum+=term;}
  return sum;
}
inline bool jet_function(C z,C& value,C& derivative) {
  const C zz=z*z, den=1.-zz;
  if(std::abs(den)<1e-13 || zz.real()>600.)return false;
  const C em=expm1_complex(zz), e=em+C(1.,0.), a=zz+em;
  value=(2./3.)*z*a/den;
  derivative=(2./3.)*(a/den+z*(2.*z*(1.+e)*den+2.*z*a)/(den*den));
  return finite(value)&&finite(derivative);
}
inline C gram2(C z,bool& valid) {
  const C den=12375.-53900.*z+31724.*z*z;
  if(std::abs(den)<1e-10){valid=false;return {};}
  C v=(12375.-41525.*z)/den; valid=finite(v);return v;
}
inline Result evaluate(int i,C pixel,C c,double lambda,int iterations,double bailout){
  Result out; C z=pixel;
  if(i<0||i>=8 || !finite(c)||!std::isfinite(lambda)){out.pole=true;out.final_z=z;return out;}
  const int limit=twenty_common::limit(iterations);
  const double cap=i==5?1.5:((i==2)?twenty_common::cutoff(bailout):std::max(128.,twenty_common::cutoff(bailout)));
  const double hroot=std::sqrt(5./3.);
  for(int n=0;n<limit;++n) {
    if(!finite(z)||std::abs(z)>cap){out.escaped=true;out.iterations=n;break;}
    out.trap=std::min(out.trap,std::abs(z));
    C next;
    if(i==0){
      // Newton for w^3-w, following the physical Q2 normalization.
      if(std::abs(z)<1e-9 || std::abs(z-1.)<1e-9 || std::abs(z+1.)<1e-9){
        out.converged=true;out.basin=std::abs(z)<1e-9?0:(z.real()>0?1:2);out.iterations=n;break;}
      C den=3.*z*z-1.; if(std::abs(den)<1e-12){out.pole=true;out.iterations=n;break;}
      next=2.*z*z*z/den;
    }else if(i==1){
      if(std::abs(z)<1e-9 || std::abs(z-1.)<1e-9){out.converged=true;out.basin=std::abs(z)<1e-9?0:1;out.iterations=n;break;}
      C den=3.*z-1.;if(std::abs(den)<1e-12){out.pole=true;out.iterations=n;break;}
      next=4.*z*z*z/(den*den);
    }else if(i==2){
      bool valid=false; const C g=gram2(z,valid);
      if(!valid){out.pole=true;out.iterations=n;break;}
      const C q=std::conj(z); next=q*q+c+lambda*z*(g-1.);
    }else if(i==3){
      if(std::abs(z-C(hroot,0))<1e-9 || std::abs(z+C(hroot,0))<1e-9){out.converged=true;out.basin=z.real()>0?1:2;out.iterations=n;break;}
      const C zz=z*z,den=35.-15.*zz;if(std::abs(den)<1e-12){out.pole=true;out.iterations=n;break;}
      // At z=0 this is the removable Newton continuation, a repelling fixed point.
      next=z*(40.-18.*zz)/den;
    }else if(i==4){
      if(std::abs(z-C(1./6.,0))<1e-9){out.converged=true;out.basin=1;out.iterations=n;break;}
      const C den=10.-30.*z;if(std::abs(den)<1e-12){out.pole=true;out.iterations=n;break;}
      const C r=(11.-36.*z)/den; next=.25*((1.+4.*z)*r*r-1.);
    }else if(i==5){
      C f,df;
      // Original function poles ±1 remain singular for this map.
      if(!jet_function(z,f,df)){out.pole=true;out.iterations=n;break;}
      next=32.+f;
    }else if(i==6){
      if(std::abs(z)<1e-5){out.converged=true;out.basin=0;out.iterations=n;break;}
      // Newton map extends continuously through the original poles ±1.
      if(std::abs(z-1.)<1e-13||std::abs(z+1.)<1e-13){next=z;}
      else {
        C f,df;
        if((z*z).real()>600.){out.escaped=true;out.iterations=n;break;}
        if(!jet_function(z,f,df)){out.pole=true;out.iterations=n;break;}
        if(std::abs(df)<1e-12){out.pole=true;out.iterations=n;break;}
        const C step=f/df;
        if(std::abs(f)<1e-9 && std::abs(step)<1e-7){out.converged=true;out.basin=1+phase_bin(z);out.iterations=n;break;}
        next=z-step;
      }
    }else {
      // Exact squared Newton map: s_next=N_H(sqrt(s))^2; all dependence
      // on the square-root choice cancels. Original poles s=1 are removable.
      if(std::abs(z)<1e-8){out.converged=true;out.basin=0;out.iterations=n;break;}
      const C den0=1.-z;
      if(std::abs(den0)>1e-10 && z.real()<600.){
        C em=expm1_complex(z),a=z+em,e=em+1.;
        C der=e*(2.-z);
        if(std::abs(a)<1e-9 && std::abs(der)>1e-12){out.converged=true;out.basin=1+phase_bin(z);out.iterations=n;break;}
      }
      C numerator,den;
      if(z.real()>0.) {
        C eminus=std::exp(-z);
        den=1.+3.*z-2.*z*z-(z-1.)*(z-1.)*eminus;
        numerator=4.*z*z*z*(2.-z)*(2.-z);
      } else {
        C em=expm1_complex(z),e=em+1.,a=z+em;
        den=a*(1.-z)+2.*z*e*(2.-z);
        numerator=4.*z*z*z*e*e*(2.-z)*(2.-z);
      }
      if(!finite(den)||!finite(numerator)){out.escaped=true;out.iterations=n;break;}
      if(std::abs(den)<1e-13){out.pole=true;out.iterations=n;break;}
      next=numerator/(den*den);
    }
    if(!finite(next)){out.escaped=true;out.iterations=n+1;break;}
    z=next;out.iterations=n+1;
  }
  out.final_z=z;return out;
}
} // namespace feff_a_extra_maps
