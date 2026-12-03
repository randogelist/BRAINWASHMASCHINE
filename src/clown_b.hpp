#pragma once
// CLOWNFIESTA 11--20: synthetic complex iterations, not a PDE time evolution.
// All convergence, escape and singularity labels are finite numerical diagnostics.
#include "a48_spec.hpp"
#include "twenty_common.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>

namespace clown_b {
using C=twenty_common::C;
using Result=twenty_common::Result;
constexpr double pi=3.141592653589793238462643383279502884;
constexpr double sqrt3=1.732050807568877293527446341505872367;
constexpr double projectedCubic=-1.341640786499873817845504201238765741; // -3/sqrt(5)

// WORKFLOW[WF02] Unspecified identity constants are fixed here at E=2,G=1.
// Modes 13/14 expose alpha>0 as their auxiliary control. Mode 15 exposes t>0
// only; mode 17 has neither strength nor auxiliary control. No extra terms added.
inline constexpr a48_common::Spec specs[10]={
 {"Phi Exponential Clock","c+s Phi(z); Phi=(exp(z)-1-z)/z^2; Phi(0)=1/2",0.,0.,10.,1.5,100,true,true,true,false,false,"",0.,0.,0.,-.35,.2,1},
 {"Phi Newton","z-s(Phi(z)-c)/Phi'(z)",0.,0.,10.,1.,100,true,true,true,false,false,"",0.,0.,0.,.35,.2,1},
 {"Planar Cubic Newton","N_0[q]; q=alpha z^3-2alpha z^2+(2alpha+1)z-1",0.,0.,4.,1.,100,false,false,true,true,false,"alpha (E=2,G=1)",.05,4.,1.,0.,0.,1},
 {"Transcendental Budget Newton","z-s (Q-c exp(-alpha z^2))/(2q); Q=2-2z+z^2",0.,0.,4.,1.,100,true,true,true,true,false,"alpha (E=2,G=1)",.05,4.,1.,1.,.2,1},
 {"Gram Eigen Sheet","c+(T+sqrt(T^2-4t))/2; T=1+t+z^4; principal sqrt",0.,0.,3.,0.,100,true,true,false,true,false,"Gram t",.05,4.,.6,-.6,.15,1},
 {"Two-State Secant Kick","(z,w)'=(c+z-s(z^2+1)/(z+w),z); w0=t+0.1i",0.,0.,4.,1.,100,true,true,true,true,false,"Memory seed Re(w0)",-2.,2.,.3,.1,.12,1},
 {"Closest-Plane Switching","c+b_l+omega^l(z-b_l)^2; l=first nearest anchor",.4,.25,3.,0.,100,true,true,false,false,false,"",0.,0.,0.,-.16,.12,1},
 {"Mixed Projected Cubic","c+s[-3/sqrt(5) z^3+i(z^2+2cz)]",0.,0.,3.,.7,100,true,true,true,false,false,"",0.,0.,0.,-.18,.15,1},
 {"Caloric Gram Newton","z-s(A(z)-c)/A'(z); A=30+40z+45z^2+24z^3+10z^4",-.5,0.,5.,1.,100,true,true,true,false,false,"",0.,0.,0.,.2,.15,1},
 {"Schur Rational","c+s[((z-1)(z-2))/((z+1)(z+2))]^2",0.,0.,5.,.8,100,true,true,true,false,false,"",0.,0.,0.,-.2,.2,1}
};

enum class Step {ok,converged,pole,cutoff};
inline bool finite(C z){return twenty_common::finite(z);}
inline int phaseBin(C z){return std::clamp(int(std::floor(12.*(std::arg(z)+pi)/(2.*pi))),0,11);}
inline Step divide(C n,C d,C& value){
 if(!finite(n)||!finite(d))return Step::cutoff;
 if(std::abs(d)<1e-12)return Step::pole;
 value=n/d;return finite(value)?Step::ok:Step::cutoff;
}

// Phi and Phi' are entire, including the removable point z=0. The derivative
// recurrence avoids dividing series terms by z; no finite differencing is used.
inline bool phi(C z,C& value,C& derivative){
 if(!finite(z))return false;
 if(std::abs(z)<.5){
  C term=.5,dterm=0.;value=term;derivative=0.;
  for(int k=0;k<80;++k){
   dterm=(dterm*z+term)/double(k+3);term*=z/double(k+3);
   value+=term;derivative+=dterm;
   if(std::abs(term)<2e-16*(1.+std::abs(value))&&
      std::abs(dterm)<2e-16*(1.+std::abs(derivative)))return finite(value)&&finite(derivative);
  }
  return false;
 }
 if(z.real()>700.)return false;
 const C e=std::exp(z),z2=z*z;
 value=(e-1.-z)/z2;derivative=((z-2.)*e+z+2.)/(z2*z);
 return finite(value)&&finite(derivative);
}
inline C budgetQ(C z){return (z-2.)*z+2.;}
inline C budgetQPrime(C z){return 2.*z-2.;}
inline C gram(C z){return (((10.*z+24.)*z+45.)*z+40.)*z+30.;}
inline C gramPrime(C z){return ((40.*z+72.)*z+90.)*z+40.;}

// WORKFLOW[WF03] Scene-constant coefficients and memory initialization belong
// in Prepared. Parameter-plane c is supplied per pixel; candidate 13 ignores c
// and always treats its pixel as z0. No persistent state crosses pixel boundaries.
struct Prepared {
 int mode=-1;
 C selected{},memorySeed{.3,.1};
 bool julia=true,valid=false;
 double strength=1.,aux=0.,alpha=1.,qLinear=3.,gramT=.6;
};
inline Prepared prepare(int mode,C selected,bool julia,double strength,double aux){
 Prepared p;p.mode=mode;
 if(mode<0||mode>=10)return p;
 const auto& spec=specs[mode];
 p.selected=spec.uses_c?selected:C(0.,0.);p.julia=spec.dual?julia:true;
 p.strength=spec.uses_lambda?strength:1.;p.aux=spec.uses_aux?aux:0.;
 if((spec.uses_c&&p.julia&&!finite(selected))||!std::isfinite(p.strength)||!std::isfinite(p.aux))return p;
 if(spec.uses_aux&&(aux<spec.aux_lo||aux>spec.aux_hi))return p;
 if(mode==2||mode==3){p.alpha=aux;p.qLinear=2.*aux+1.;}
 if(mode==4)p.gramT=aux;
 if(mode==5)p.memorySeed=C(aux,.1);
 p.valid=true;return p;
}
inline C budgetCubic(C z,const Prepared& p){return ((p.alpha*z-2.*p.alpha)*z+p.qLinear)*z-1.;}
inline C budgetCubicPrime(C z,const Prepared& p){return (3.*p.alpha*z-4.*p.alpha)*z+p.qLinear;}
inline unsigned closestAnchor(C z){
 const std::array<C,3> b{{C(0.,0.),C(1.,0.),C(.5,sqrt3/2.)}};
 unsigned nearest=0;double distance=std::norm(z-b[0]);
 for(unsigned i=1;i<b.size();++i){const double d=std::norm(z-b[i]);if(d<distance){nearest=i;distance=d;}}
 return nearest;
}
inline Step newton(C z,C residual,C derivative,double scale,double strength,C& next){
 if(!finite(residual)||!finite(derivative)||!std::isfinite(scale))return Step::cutoff;
 const double f=std::abs(residual),d=std::abs(derivative);
 // A zero relaxation is never convergence evidence. Exact residual zero is
 // allowed at a multiple root; otherwise require a small unrelaxed correction.
 if(f<=1e-10*scale&&(f==0.||(d>=1e-12&&std::abs(residual/derivative)<=1e-7*(1.+std::abs(z))))){
  next=z;return Step::converged;
 }
 if(strength==0.){next=z;return Step::ok;}
 C correction;const auto status=divide(residual,derivative,correction);
 if(status!=Step::ok)return status;
 next=z-strength*correction;return finite(next)?Step::ok:Step::cutoff;
}

// Candidate index 0 corresponds to identity 11. Memory is explicit even for
// one-state maps so the secant step updates (z,w) simultaneously.
inline Step advance(const Prepared& p,C z,C c,C memory,C& next,C& nextMemory){
 if(!p.valid||!finite(z)||!finite(c)||!finite(memory))return Step::cutoff;
 nextMemory=z;
 switch(p.mode){
 case 0:{
  if(p.strength==0.){next=c;break;}
  C f,df;if(!phi(z,f,df))return Step::cutoff;next=c+p.strength*f;break;
 }
 case 1:{
  C f,df;if(!phi(z,f,df))return Step::cutoff;
  return newton(z,f-c,df,1.+std::abs(c),p.strength,next);
 }
 case 2:return newton(z,budgetCubic(z,p),budgetCubicPrime(z,p),1.,p.strength,next);
 case 3:{
  const C q=budgetQ(z),argument=-p.alpha*z*z;
  if(!finite(argument)||argument.real()>700.)return Step::cutoff;
  const C target=c*std::exp(argument),residual=q-target;
  return newton(z,residual,2.*budgetCubic(z,p),1.+std::abs(q)+std::abs(target),p.strength,next);
 }
 case 4:{
  const C z2=z*z,T=1.+p.gramT+z2*z2;
  const C discriminant=T*T-4.*p.gramT;
  if(!finite(discriminant))return Step::cutoff;
  next=c+.5*(T+std::sqrt(discriminant));break;
 }
 case 5:{
  if(p.strength==0.){next=c+z;break;}
  C correction;const auto status=divide(z*z+1.,z+memory,correction);
  if(status!=Step::ok)return status;
  next=c+z-p.strength*correction;break;
 }
 case 6:{
  const std::array<C,3> b{{C(0.,0.),C(1.,0.),C(.5,sqrt3/2.)}};
  const std::array<C,3> omega{{C(1.,0.),C(-.5,sqrt3/2.),C(-.5,-sqrt3/2.)}};
  const unsigned l=closestAnchor(z);const C d=z-b[l];next=c+b[l]+omega[l]*d*d;break;
 }
 case 7:next=c+p.strength*(projectedCubic*z*z*z+C(0.,1.)*(z*z+2.*c*z));break;
 case 8:return newton(z,gram(z)-c,gramPrime(z),1.+std::abs(c),p.strength,next);
 case 9:{
  if(p.strength==0.){next=c;break;}
  C ratio;const auto status=divide((z-1.)*(z-2.),(z+1.)*(z+2.),ratio);
  if(status!=Step::ok)return status;
  next=c+p.strength*ratio*ratio;break;
 }
 default:return Step::cutoff;
 }
 return finite(next)?Step::ok:Step::cutoff;
}

inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations,double bailout){
 Result out;out.final_z=pixel;
 if(!p.valid||!finite(pixel)||!std::isfinite(bailout)){out.cutoff=true;return out;}
 const C c=p.mode==2?C(0.,0.):(p.julia?p.selected:pixel);
 C z=p.julia?pixel:C(.37,.19),memory=p.memorySeed;
 out.final_z=z;
 const int count=twenty_common::limit(iterations);const double cap=twenty_common::cutoff(bailout);
 for(int n=0;n<count;++n){
  out.iterations=n;
  if(!finite(z)||!finite(memory)){out.cutoff=true;break;}
  if(std::abs(z)>cap){out.escaped=true;break;}
  out.trap=std::min(out.trap,std::abs(z));
  C next=z,nextMemory=memory;const auto status=advance(p,z,c,memory,next,nextMemory);
  if(status==Step::converged){out.converged=true;out.basin=phaseBin(z);break;}
  if(status==Step::pole){out.pole=true;break;}
  if(status==Step::cutoff){out.cutoff=true;break;}
  // Finite fixed-point detection for genuine maps; Newton modes above use
  // residuals instead. The secant map requires both state coordinates to return.
  const bool rootMode=p.mode==1||p.mode==2||p.mode==3||p.mode==8;
  const double tolerance=1e-9*(1.+std::abs(z));
  const bool returned=!rootMode&&std::abs(next-z)<=tolerance&&
    (p.mode!=5||std::abs(nextMemory-memory)<=tolerance);
  z=next;memory=nextMemory;out.iterations=n+1;
  if(std::abs(z)>cap){out.escaped=true;break;}
  if(returned){out.converged=true;out.basin=phaseBin(z);break;}
 }
 out.final_z=z;return out;
}
inline Result evaluate(int mode,C pixel,C selected,bool julia,double strength,double aux,int iterations,double bailout){
 return evaluatePrepared(pixel,prepare(mode,selected,julia,strength,aux),iterations,bailout);
}
} // namespace clown_b
