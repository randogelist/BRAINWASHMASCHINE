#pragma once
// Ten exploratory 2D complex dynamics. All escape/attractor classifications
// are finite numerical diagnostics; basin numbers are phase bins, not proofs.
#include "a48_spec.hpp"
#include "twenty_common.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>

namespace broad_a {
using C=twenty_common::C;
using Result=twenty_common::Result;
constexpr double pi=3.141592653589793238462643383279502884;
constexpr double base=0.367879441171442321595523770161460867;
inline constexpr a48_common::Spec specs[10]={
 {"Sine Fourier Shear", "sin(z)+c+s R_a(z)", 0.,0.,4.,.24,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,-.16,.19,1},
 {"Exponential Feedback", "exp(s z)-1+c+t z^2", 0.,0.,4.,1.,100,true,true,true,true,false,"Quadratic feedback t",-1.,1.,.15,-.24,.24,1},
 {"Burning Reciprocal", "(|x|+i|y|)^2+c+s R_a(z)", 0.,0.,4.,.3,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,-.4,-.2,1},
 {"Phoenix Memory", "z'=z^2+c+s w+t z; w'=z", 0.,0.,4.,-.4,100,true,true,true,true,false,"Linear feedback t",-1.,1.,.12,-.4,.2,1},
 {"Cayley Fourier Current", "z^2+c+s (R(z)-t)/(1+t R(z))", 0.,0.,4.,.3,100,true,true,true,true,false,"Cayley parameter t",-1.,1.,.3,-.16,.19,1},
 {"Shear Polynomial Newton", "z-(z^3-z+s R_a(z)-c)/(3z^2-1+s R_a'(z))", 0.,0.,4.,.25,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,.2,.15,1},
 {"Quartic Halley Basins", "p=z^4+t z^2+c z-1; z'=z-s 2pp'/(2p'^2-pp'')", 0.,0.,4.,1.,100,true,true,true,true,false,"Quadratic coefficient t",-2.,2.,-.5,.2,.15,1},
 {"Relaxed Magnet", "(1-s)z+s ((z^2+c-t)/(2z+c-2t))^2", 0.,0.,4.,1.,100,true,true,true,true,false,"Magnet offset t",-1.,2.,1.,.7,.2,1},
 {"Nova Cubic", "z-s(z^3+t z-1)/(3z^2+t)+c", 0.,0.,4.,1.,100,true,true,true,true,false,"Linear coefficient t",-2.,2.,.5,-.16,.19,1},
 {"Antiholomorphic Rational", "(conj(z)^2+c)/(1+s z)+t conj(z)", 0.,0.,4.,.3,100,true,true,true,true,false,"Antilinear feedback t",-1.,1.,.2,-.1,.2,1}
};
inline bool finite(C z){return twenty_common::finite(z);}
inline int phaseBin(C z){
 const double theta=std::arg(z);return std::clamp(int(std::floor(12.*(theta+pi)/(2.*pi))),0,11);
}
// R_a(z)=a(z^2-2az+1)/(2(1-az)(z-a)).
inline bool shear(C z,double a,C& r,C* derivative=nullptr){
 const C d1=1.-a*z,d2=z-a;
 if(std::abs(d1)<1e-12||std::abs(d2)<1e-12)return false;
 r=.5*(a*z/d1+a/d2);
 if(derivative)*derivative=.5*a*(1./(d1*d1)-1./(d2*d2));
 return finite(r)&&(!derivative||finite(*derivative));
}
inline Result evaluate(int i,C pixel,C selected_c,bool julia,double strength,double aux,int iterations,double bailout,double prepared_a=-1.){
 Result out;
 C c=julia?selected_c:pixel;
 C z=julia?pixel:((i==5||i==6)?C(.37,.19):C(0.,0.));
 C previous=0.;out.final_z=z;
 if(i<0||i>=10||!finite(z)||!finite(c)||!std::isfinite(strength)||!std::isfinite(aux)) {out.cutoff=true;return out;}
 const int count=twenty_common::limit(iterations);
 const double cap=twenty_common::cutoff(bailout);
 // The Fourier radius is scene-constant; callers can provide the precomputed
 // value, and unrelated modes never evaluate an unnecessary exponential.
 const bool need_a=strength!=0.&&(i==0||i==2||i==5);
 const double a=need_a ? ((std::isfinite(prepared_a)&&prepared_a>0.&&prepared_a<1.) ?
   prepared_a : std::exp(-std::clamp(aux,.25,2.5))) : 0.;
 for(int n=0;n<count;++n){
  out.iterations=n;
  if(!finite(z)){out.cutoff=true;break;}
  if(std::abs(z)>cap){out.escaped=true;break;}
  out.trap=std::min(out.trap,std::abs(z));
  C next=0.,r=0.;
  if(i==0||i==2){
   if(strength!=0.&&!shear(z,a,r)){out.pole=true;break;}
   if(i==0)next=std::sin(z)+c+strength*r;
   else {const C folded(std::abs(z.real()),std::abs(z.imag()));next=folded*folded+c+strength*r;}
  }else if(i==1){
   const C arg=strength*z;if(!finite(arg)||arg.real()>700.){out.cutoff=true;break;}
   next=std::exp(arg)-1.+c+aux*z*z;
  }else if(i==3){
   next=z*z+c+strength*previous+aux*z;previous=z;
  }else if(i==4){
   if(strength==0.)next=z*z+c;
   else { // Rational continuation through the old R-poles when aux != 0.
    const C d=(1.-base*z)*(z-base),num=base*(z*z-2.*base*z+1.);
    const C den=2.*d+aux*num;
    if(std::abs(den)<1e-12){out.pole=true;break;}
    next=z*z+c+strength*(num-2.*aux*d)/den;
   }
  }else if(i==5){
   C rd=0.;if(strength!=0.&&!shear(z,a,r,&rd)){out.pole=true;break;}
   const C f=z*z*z-z+strength*r-c,df=3.*z*z-1.+strength*rd;
   if(!finite(f)||!finite(df)){out.cutoff=true;break;}
   if(std::abs(f)<1e-10*(1.+std::abs(c)) &&
      (std::abs(f)==0. || (std::abs(df)>1e-12&&std::abs(f/df)<1e-6))){
    out.converged=true;out.basin=phaseBin(z);break;
   }
   if(std::abs(df)<1e-12){out.pole=true;break;}
   next=z-f/df;
  }else if(i==6){
   const C z2=z*z,f=z2*z2+aux*z2+c*z-1.,df=4.*z2*z+2.*aux*z+c,ddf=12.*z2+2.*aux;
   if(!finite(f)||!finite(df)||!finite(ddf)){out.cutoff=true;break;}
   if(std::abs(f)<1e-10*(1.+std::abs(c)) &&
      (std::abs(f)==0. || (std::abs(df)>1e-12&&std::abs(f/df)<1e-6))){
    out.converged=true;out.basin=phaseBin(z);break;
   }
   if(strength==0.)next=z;
   else {const C den=2.*df*df-f*ddf;if(std::abs(den)<1e-12){out.pole=true;break;}next=z-strength*(2.*f*df)/den;}
  }else if(i==7){
   if(strength==0.)next=z;
   else {const C den=2.*z+c-2.*aux;if(std::abs(den)<1e-12){out.pole=true;break;}
    const C m=(z*z+c-aux)/den;next=(1.-strength)*z+strength*m*m;}
  }else if(i==8){
   if(strength==0.)next=z+c;
   else {const C den=3.*z*z+aux;if(std::abs(den)<1e-12){out.pole=true;break;}
    next=z-strength*(z*z*z+aux*z-1.)/den+c;}
  }else{
   const C den=1.+strength*z;if(std::abs(den)<1e-12){out.pole=true;break;}
   const C zz=std::conj(z);next=(zz*zz+c)/den+aux*zz;
  }
  if(!finite(next)){out.cutoff=true;out.iterations=n+1;break;}
  // Attraction tests are residual-qualified for the exact fixed-point map;
  // Phoenix memory is deliberately excluded from this one-state test.
  if((i==7||i==8)&&std::abs(next-z)<1e-9*(1.+std::abs(z))){
   z=next;out.converged=true;out.basin=phaseBin(z);out.iterations=n+1;break;
  }
  z=next;out.iterations=n+1;
 }
 out.final_z=z;return out;
}
} // namespace broad_a
