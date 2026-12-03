#pragma once
// CF3 A: entire heat-jet descendants; proposed maps, not NSE trajectories.
// Phi(z)=integral_0^1(1-u)e^(uz)du=(e^z-1-z)/z^2, Phi(0)=1/2.
// Each non-Newton candidate is z'=c+s F(z); 5 and 10 are Newton of F-c;
// 6 is Halley of Phi-c, all with relaxation s. Denominator zero is excluded.
#include "a48_spec.hpp"
#include "twenty_common.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace cf3_a {
using C=twenty_common::C;using Result=twenty_common::Result;
inline constexpr int count=10;
inline constexpr a48_common::Spec specs[count]={
 {"CF3 Phi Odd Jet","c+s(Phi(z)-Phi(-z))",0.,0.,5.,1.5,144,true,true,true,false,false,"Unused",0.,0.,0.,-.3,.3,1},
 {"CF3 Phi Even Jet","c+s(Phi(z)+Phi(-z))",0.,0.,5.,1.5,144,true,true,true,false,false,"Unused",0.,0.,0.,-.3,.3,1},
 {"CF3 Phi Derivative","c+s Phi'(z)",0.,0.,5.,-2.,144,true,true,true,false,false,"Unused",0.,0.,0.,-.3,.3,0},
 {"CF3 Phi Logarithmic Jet","c+s Phi'(z)/Phi(z)",0.,0.,9.,2.,144,true,true,true,false,false,"Unused",0.,0.,0.,-.3,.3,0},
 {"CF3 Phi Derivative Newton","z-s(Phi'(z)-c)/Phi''(z)",0.,0.,5.,1.,144,true,true,true,false,false,"Unused",0.,0.,0.,.2,.15,1},
 {"CF3 Phi Halley","z-s 2(Phi(z)-c)Phi'(z)/(2Phi'(z)^2-(Phi(z)-c)Phi''(z))",0.,0.,5.,1.,144,true,true,true,false,false,"Unused",0.,0.,0.,.2,.15,0},
 {"CF3 Phi Exponential Remainder","c+s z^2 Phi(z)",0.,0.,5.,1.,144,true,true,true,false,false,"Unused",0.,0.,0.,-.3,.3,1},
 {"CF3 Phi Mirror Product","c+s Phi(z)Phi(-z)",0.,0.,5.,-2.,144,true,true,true,false,false,"Unused",0.,0.,0.,-.3,.3,0},
 {"CF3 Phi Time Difference","c+s(Phi(z+t)-Phi(z))/t",0.,0.,5.,1.7,144,true,true,true,true,false,"Difference t",.1,2.,1.,-.3,.3,0},
 {"CF3 Phi Mirror Newton","z-s(Phi(z)Phi(-z)-c)/(Phi'(z)Phi(-z)-Phi(z)Phi'(-z))",0.,0.,5.,1.,144,true,true,true,false,false,"Unused",0.,0.,0.,.3,.15,1}
};
struct Prepared{int mode=-1;C selected=0.;bool julia=true,valid=false;double strength=0.,aux=0.;};
inline bool finite(C z){return twenty_common::finite(z);}
inline Prepared prepare(int mode,C selected,bool julia,double strength,double aux){
 Prepared p;p.mode=mode;p.selected=selected;p.julia=julia;p.strength=strength;p.aux=aux;
 if(mode<0||mode>=count||!finite(selected)||!std::isfinite(strength)||strength< -2.||strength>2.||!std::isfinite(aux))return p;
 const auto& sp=specs[mode];if(sp.uses_aux&&(aux<sp.aux_lo||aux>sp.aux_hi))return p;
 p.valid=true;return p;
}
// Small arguments: analytic Taylor jet; larger arguments: exact quotient jets.
inline bool phi(C z,C& f,C& d,C& dd){
 if(!finite(z))return false;
 if(std::abs(z)<1.){
  C power=1.,dp=0.,ddp=0.;double coefficient=.5;f=d=dd=0.;
  for(int n=0;n<64;++n){
   f+=coefficient*power;d+=coefficient*dp;dd+=coefficient*ddp;
   ddp=ddp*z+2.*dp;dp=dp*z+power;power*=z;coefficient/=double(n+3);
   if(n>=18 && std::abs(coefficient*power)<1e-16 && std::abs(coefficient*dp)<1e-16 && std::abs(coefficient*ddp)<1e-16)break;
  }
 }else{
  if(z.real()>700.)return false;
  const C e=std::exp(z),z2=z*z,z3=z2*z,z4=z2*z2;
  f=(e-1.-z)/z2;d=((z-2.)*e+z+2.)/z3;
  dd=((z2-4.*z+6.)*e-2.*z-6.)/z4;
 }
 return finite(f)&&finite(d)&&finite(dd);
}
enum class Step{ok,pole,cutoff};
inline Step step(const Prepared& p,C z,C c,C& next,bool& root){
 root=false;if(!p.valid||!finite(z)||!finite(c))return Step::cutoff;
 C f,d,dd;if(!phi(z,f,d,dd))return Step::cutoff;
 C v=0.,u=0.,ud=0.,udd=0.,res=0.,den=1.,num=0.;
 switch(p.mode){
 case 0:case 1:case 7:case 9:
  if(!phi(-z,u,ud,udd))return Step::cutoff;
  if(p.mode==0)v=f-u;else if(p.mode==1)v=f+u;else if(p.mode==7)v=f*u;
  else {res=f*u-c;den=d*u-f*ud;}break;
 case 2:v=d;break;
 case 3:den=f;if(std::abs(den)<1e-12)return Step::pole;v=d/den;break;
 case 4:res=d-c;den=dd;break;
 case 5:res=f-c;den=2.*d*d-res*dd;num=2.*res*d;break;
 case 6:v=z*z*f;break;
 case 8:
  if(!phi(z+p.aux,u,ud,udd))return Step::cutoff;
  v=(u-f)/p.aux;break;
 default:return Step::cutoff;
 }
 if(p.mode==4||p.mode==5||p.mode==9){
  if(!finite(den)||!finite(res)||!finite(num))return Step::cutoff;
  if(std::abs(den)<1e-12)return Step::pole;
  const C correction=(p.mode==5?num:res)/den;
  if(!finite(correction))return Step::cutoff;
  // Halley may have stationary non-roots; require residual and true Newton correction.
  const C originalDerivative=p.mode==5?d:den;
  const bool residualSmall=std::abs(res)<1e-10*(1.+std::abs(c));
  const bool rootCorrection=residualSmall&&std::abs(originalDerivative)>=1e-12&&
    std::abs(res/originalDerivative)<1e-9*(1.+std::abs(z));
  if(residualSmall&&rootCorrection&&std::abs(correction)<1e-9*(1.+std::abs(z))){root=true;next=z;return Step::ok;}
  next=z-p.strength*correction;
 }else next=c+p.strength*v;
 return finite(next)?Step::ok:Step::cutoff;
}
inline int phaseBin(C z){constexpr double pi=3.14159265358979323846;return std::clamp(int(std::floor(16.*(std::arg(z)+pi)/(2.*pi))),0,15);}
inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations,double bailout){
 Result out;C z=p.julia?pixel:C(.37,.19),c=p.julia?p.selected:pixel,prev=0.;out.final_z=z;
 if(!p.valid||!finite(pixel)||!finite(c)||!std::isfinite(bailout)){out.cutoff=true;return out;}
 const int budget=twenty_common::limit(iterations);const double cap=twenty_common::cutoff(bailout);bool havePrev=false;
 for(int n=0;n<budget;++n){
  out.iterations=n;if(!finite(z)){out.cutoff=true;break;}if(std::abs(z)>cap){out.escaped=true;break;}out.trap=std::min(out.trap,std::abs(z));
  C next;bool root=false;Step st=step(p,z,c,next,root);
  if(st!=Step::ok){out.pole=st==Step::pole;out.cutoff=st==Step::cutoff;break;}
  if(root){out.converged=true;out.basin=phaseBin(z);break;}
  if(std::abs(next)>cap){z=next;out.escaped=true;out.iterations=n+1;break;}
  if(p.mode!=4&&p.mode!=5&&p.mode!=9&&n>=4&&(std::abs(next-z)<=1e-9*(1.+std::abs(next))||(havePrev&&std::abs(next-prev)<=1e-9*(1.+std::abs(next))))){z=next;out.converged=true;out.basin=phaseBin(z);out.iterations=n+1;break;}
  prev=z;havePrev=true;z=next;out.iterations=n+1;
 }out.final_z=z;return out;
}
inline Result evaluate(int mode,C pixel,C selected,bool julia,double strength,double aux,int iterations,double bailout){return evaluatePrepared(pixel,prepare(mode,selected,julia,strength,aux),iterations,bailout);}
}
