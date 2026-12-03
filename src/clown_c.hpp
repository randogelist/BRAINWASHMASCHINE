#pragma once
// CLOWNFIESTA candidates21..30: finite spectral/material constructions.
// Exact source identities motivate these proposed maps; no orbit is asserted to
// be a Navier--Stokes solution. Complexification, kicks and feedback are explicit.
#include "a48_spec.hpp"
#include "twenty_common.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>

namespace clown_c {
using C=twenty_common::C;
using Result=twenty_common::Result;
constexpr double pi=3.141592653589793238462643383279502884;
// Source ratio: d_j=sqrt(sqrt(j)-5/(4*pi)), r=(d_1-d_2)/(d_1+d_2).
constexpr double sourceProjectiveRatio=-0.13013411773679970;
inline constexpr a48_common::Spec specs[10]={
 {"C Gram Gradient", "c+z-2s (0,1,2conj(z)) H (1,z,z^2)^T",0.,0.,4.8,1.2,120,true,true,true,false,false,"Unused",0.,0.,0.,-.12,.17,1},
 {"C Theta Log Jet", "c+s z P'(z)/P(z); P=1+6z+12z^2+8z^3+6z^4+24z^5",-.25,0.,1.2,-.04,120,true,true,true,false,false,"Unused",0.,0.,0.,-.2,.1,1},
 {"C Hyperbolic Reciprocal", "c+s/(2 cosh(z))",0.,0.,7.,1.4,120,true,true,true,false,false,"Unused",0.,0.,0.,.2,1.6,1},
 {"C Projective Squared", "c+(z^2+r)/(r z^2+1)",0.,0.,4.,sourceProjectiveRatio,120,true,true,true,false,false,"Unused",0.,0.,0.,-.2,.3,1},
 {"C Moving Projector Cayley", "w=z^2+c; z'=(b z+a w)/(a-b conj(z) w)",0.,0.,4.,.35,120,true,true,true,false,false,"Unused",0.,0.,0.,-.2,.3,1},
 {"C Cotangent Feedback", "p'=p/(1+h(2z-1)); z'=z+h(z^2-z+c+kappa p')",0.,0.,4.,.4,120,true,true,true,true,false,"Feedback kappa",-2.,2.,.4,-.2,.3,1},
 {"C Damped Shear Kick", "q'=q+alpha v; v'=rho v+s sin(q')+c; dt=.25",0.,0.,7.,.8,120,true,true,true,true,false,"Damping lambda",.05,3.,.6,-.2,.15,1},
 {"C Leray Null Cone", "((z^2+c)(z^2+z^4)-t z-z^3)/(1+z^2+z^4)",0.,0.,4.,0.,120,true,true,false,true,false,"Transverse t",-2.,2.,1.,-.2,.3,1},
 {"C Piola Quartic Heat", "c+z exp(-h(1+z^2+t^2 z^4))",0.,0.,4.,.2,120,true,true,true,true,false,"Shear t",.05,2.,.7,-.2,.3,1},
 {"C Reciprocal Stretch Sheets", "c+s(1+z^2/2+(-1)^n sqrt(z^4+4z^2)/2)",0.,0.,4.,1.4,120,true,true,true,false,false,"Unused",0.,0.,0.,-.8,.7,1}
};

inline bool finite(C z){return twenty_common::finite(z);}
enum class Step {ok,pole,cutoff};
inline Step divide(C numerator,C denominator,C& out){
 if(!finite(numerator)||!finite(denominator))return Step::cutoff;
 if(std::abs(denominator)<1e-12)return std::abs(numerator)<1e-12?Step::cutoff:Step::pole;
 out=numerator/denominator;return finite(out)?Step::ok:Step::cutoff;
}
struct Prepared {
 int mode=-1;C selected=0.;bool julia=true,valid=false;
 double strength=0.,aux=0.,rho=0.,alpha=0.;
 std::array<double,9> gram{};
};
inline Prepared prepare(int mode,C selected,bool julia,double strength,double aux){
 Prepared p;p.mode=mode;p.selected=selected;p.julia=julia;p.strength=strength;p.aux=aux;
 if(mode<0||mode>=10||!finite(selected)||!std::isfinite(strength)||!std::isfinite(aux))return p;
 if(specs[mode].uses_aux&&(aux<specs[mode].aux_lo||aux>specs[mode].aux_hi))return p;
 if(specs[mode].uses_lambda){
   const double low=mode==3?-.95:(mode==8?.01:-2.);
   const double high=mode==3?.95:(mode==8?1.:2.);
   if(strength<low||strength>high)return p;
 }
 if(mode==0)for(int i=1;i<=3;++i)for(int j=1;j<=3;++j)
   p.gram[std::size_t(3*(i-1)+j-1)]=(i==j?1./(4.*pi):0.)-1./(8.*pi*pi*pi*std::sqrt(std::sqrt(double(i*j)))*double(i+j));
 if(mode==6){
   // Exact damped-free segment of duration .25, evaluated stably near lambda=0.
   p.rho=std::exp(-.25*aux);p.alpha=-std::expm1(-.25*aux)/aux;
 }
 p.valid=true;return p;
}
inline C parameterSeed(){return C(.37,.19);}
inline C initialMemory(int mode){return mode==5?C(.3,.1):C(0.,0.);}
inline void thetaPolynomial(C z,C& value,C& derivative){
 value=((((24.*z+6.)*z+8.)*z+12.)*z+6.)*z+1.;
 derivative=(((120.*z+24.)*z+24.)*z+24.)*z+6.;
}
// One complete deterministic step. memory is p for mode5, v for mode6;
// parity n starts at zero. For unused modes memory remains exactly unchanged.
inline Step advance(const Prepared& p,C z,C c,C memory,int n,C& next,C& memoryNext){
 if(!p.valid||!finite(z)||!finite(c)||!finite(memory))return Step::cutoff;
 memoryNext=memory;
 switch(p.mode){
 case 0: {
   if(p.strength==0.){next=c+z;break;}
   const C z2=z*z;
   const C row1=p.gram[3]+p.gram[4]*z+p.gram[5]*z2;
   const C row2=p.gram[6]+p.gram[7]*z+p.gram[8]*z2;
   next=c+z-2.*p.strength*(row1+2.*std::conj(z)*row2);break;
 }
 case 1: {
   if(p.strength==0.){next=c;break;}
   C value,derivative,ratio;thetaPolynomial(z,value,derivative);
   const Step st=divide(p.strength*z*derivative,value,ratio);
   if(st!=Step::ok)return st;
   next=c+ratio;break;
 }
 case 2: {
   if(p.strength==0.){next=c;break;}
   if(std::abs(z.real())>700.)return Step::cutoff;
   C ratio;const Step st=divide(C(p.strength,0.),2.*std::cosh(z),ratio);
   if(st!=Step::ok)return st;
   next=c+ratio;break;
 }
 case 3: {
   C ratio;const C z2=z*z;
   const Step st=divide(z2+p.strength,p.strength*z2+1.,ratio);
   if(st!=Step::ok)return st;
   next=c+ratio;break;
 }
 case 4: {
   const C w=z*z+c;
   if(p.strength==0.){next=w;break;}
   const double r=std::norm(z),q=1.+r;
   const double den=q*q+p.strength*p.strength*r;
   if(!std::isfinite(den)||den<=0.)return Step::cutoff;
   const double a=(q*q-p.strength*p.strength*r)/den;
   const double b=2.*p.strength*q/den;
   return divide(b*z+a*w,a-b*std::conj(z)*w,next);
 }
 case 5: {
   if(p.strength==0.){next=z;break;}
   const Step st=divide(memory,1.+p.strength*(2.*z-1.),memoryNext);
   if(st!=Step::ok)return st;
   next=z+p.strength*(z*z-z+c+p.aux*memoryNext);break;
 }
 case 6: {
   next=z+p.alpha*memory;
   if(!finite(next))return Step::cutoff;
   C kick=0.;
   if(p.strength!=0.){
     if(std::abs(next.imag())>700.)return Step::cutoff;
     kick=p.strength*std::sin(next);
   }
   memoryNext=p.rho*memory+kick+c;break;
 }
 case 7: {
   const C z2=z*z,z3=z2*z,z4=z2*z2;
   return divide((z2+c)*(z2+z4)-p.aux*z-z3,1.+z2+z4,next);
 }
 case 8: {
   const C z2=z*z,arg=-p.strength*(1.+z2+p.aux*p.aux*z2*z2);
   if(!finite(arg)||arg.real()>700.)return Step::cutoff;
   next=c+z*std::exp(arg);break;
 }
 case 9: {
   if(p.strength==0.){next=c;break;}
   const C z2=z*z,discriminant=z2*z2+4.*z2;
   if(!finite(discriminant))return Step::cutoff;
   const double sign=(n&1)?-1.:1.;
   next=c+p.strength*(1.+.5*z2+.5*sign*std::sqrt(discriminant));break;
 }
 default:return Step::cutoff;
 }
 return finite(next)&&finite(memoryNext)?Step::ok:Step::cutoff;
}
inline int phaseBin(C z){return std::clamp(int(std::floor(12.*(std::arg(z)+pi)/(2.*pi))),0,11);}
inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations,double bailout){
 Result out;out.final_z=pixel;
 if(!p.valid||!finite(pixel)||!std::isfinite(bailout)){out.cutoff=true;return out;}
 const C c=p.julia?p.selected:pixel;
 C z=p.julia?pixel:parameterSeed(),memory=initialMemory(p.mode),previousZ=0.,previousMemory=0.;
 const int count=twenty_common::limit(iterations);const double cap=twenty_common::cutoff(bailout);
 const bool withMemory=p.mode==5||p.mode==6;bool hasPrevious=false;
 for(int n=0;n<count;++n){
   out.iterations=n;
   if(!finite(z)||!finite(memory)){out.cutoff=true;break;}
   if(std::abs(z)>cap||(withMemory&&std::abs(memory)>cap)){out.escaped=true;break;}
   out.trap=std::min(out.trap,std::abs(z));C next=0.,memoryNext=0.;
   const Step st=advance(p,z,c,memory,n,next,memoryNext);
   if(st!=Step::ok){out.pole=st==Step::pole;out.cutoff=st==Step::cutoff;break;}
   // The last budgeted step is subject to the same full-state bound as every
   // loop-entry state, before a numerical near-return can be classified.
   if(std::abs(next)>cap||(withMemory&&std::abs(memoryNext)>cap)){
     z=next;memory=memoryNext;out.iterations=n+1;out.escaped=true;break;
   }
   // Finite near-return coloring only, not a proof of attraction. Complete
   // companion states must return, and the alternating map requires period2.
   if(n>=7){
     const double tol=1e-9*(1.+std::abs(next));
     const double mtol=1e-9*(1.+std::abs(memoryNext));
     const bool fixed=p.mode!=9&&std::abs(next-z)<=tol&&(!withMemory||std::abs(memoryNext-memory)<=mtol);
     const bool two=hasPrevious&&std::abs(next-previousZ)<=tol&&(!withMemory||std::abs(memoryNext-previousMemory)<=mtol);
     if(fixed||two){z=next;memory=memoryNext;out.converged=true;out.basin=phaseBin(z);out.iterations=n+1;break;}
   }
   previousZ=z;previousMemory=memory;hasPrevious=true;
   z=next;memory=memoryNext;out.iterations=n+1;
 }
 out.final_z=z;return out;
}
inline Result evaluate(int mode,C pixel,C selected,bool julia,double strength,double aux,int iterations,double bailout){
 return evaluatePrepared(pixel,prepare(mode,selected,julia,strength,aux),iterations,bailout);
}
} // namespace clown_c
