#pragma once
// CF2 21--30: exploratory finite complex maps; not NSE flow or fractality proofs.
// Original rational domains are retained, even where symbolic cancellation exists.
#include "a48_spec.hpp"
#include "twenty_common.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace cf2_c {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline constexpr int count=10;
inline constexpr double rho=-.25;
inline constexpr a48_common::Spec specs[count]={
 {"CF2 Projective Newton","z-s(R_r(z)-c)/R_r'(z)",0.,0.,4.,1.,144,true,true,true,true,false,"Projective r",-.9,.9,.35,.13,.12,1},
 {"CF2 Reciprocal Projective","c+s(R_r(z)+1/R_r(z))",0.,0.,4.,-.9,144,true,true,true,true,false,"Projective r",-.9,.9,.35,1.,.15,1},
 {"CF2 Projective Derivative","c+s R_r'(z)",0.,0.,4.,1.,144,true,true,true,true,false,"Projective r",-.9,.9,.35,-.3,.3,1},
 {"CF2 Projective Commutator","c+s[R_r(R_rho(z))-R_rho(R_r(z))], rho=-.25",0.,0.,4.,1.,144,true,true,true,true,false,"Projective r",0.,.9,.35,-.3,.3,1},
 {"CF2 Projective Memory","(z',w')=(c+s[R_r(z)-R_r(w)],z), w0=0",0.,0.,4.,-.7,160,true,true,true,true,false,"Projective r",-.9,.9,.35,-.3,0.,1},
 {"CF2 Angular Defect","c+s[1+sqrt(1+z^2)-sqrt(4+z^2)]",0.,0.,5.,2.,144,true,true,true,false,false,"Unused",0.,0.,0.,.15,1.,1},
 {"CF2 Transport Clock","c+s exp(-t D(z)); D=1+sqrt(1+z^2)-sqrt(4+z^2)",0.,0.,5.,2.,144,true,true,true,true,false,"Transport time t",.1,2.,1.,-.8,.6,1},
 {"CF2 Transport Defect","c+s(1-exp(-t D(z)))",0.,0.,5.,-2.,144,true,true,true,true,false,"Transport time t",.1,2.,1.,.15,1.,1},
 {"CF2 Angular Critical Newton","z-s(D'(z)-c)/D''(z)",0.,0.,5.,1.,144,true,true,true,false,false,"Unused",0.,0.,0.,.12,.05,1},
 {"CF2 Transport Memory","(z',w')=(c+s[K_t(z)-K_t(w)],z), w0=0",0.,0.,5.,2.,160,true,true,true,true,false,"Transport time t",.1,2.,1.,-.3,.3,1}
};
struct Prepared{int mode=-1;C selected=0.;bool julia=true,valid=false;double strength=0.,aux=0.;};
inline bool finite(C z){return twenty_common::finite(z);}
inline Prepared prepare(int mode,C selected,bool julia,double strength,double aux){
 Prepared p;p.mode=mode;p.selected=selected;p.julia=julia;p.strength=strength;p.aux=aux;
 if(mode<0||mode>=count||!finite(selected)||!std::isfinite(strength)||!std::isfinite(aux)||strength < -2.||strength > 2.)return p;
 const auto& spec=specs[mode];if(spec.uses_aux&&(aux<spec.aux_lo||aux>spec.aux_hi))return p;
 p.valid=true;return p;
}
enum class Step {ok,pole,cutoff};
inline Step projective(C z,double r,C& out){
 const C z2=z*z,den=1.+r*z2,num=z2+r;
 if(!finite(z2)||!finite(den)||!finite(num))return Step::cutoff;
 if(std::abs(den)<1e-12)return Step::pole;
 out=num/den;return finite(out)?Step::ok:Step::cutoff;
}
inline Step angular(C z,C& value,C& first,C& second,bool derivatives){
 C a=1.+z*z,b=4.+z*z;
 if(!finite(a)||!finite(b))return Step::cutoff;
 C ra=std::sqrt(a),rb=std::sqrt(b);
 value=1.+ra-rb;first=second=0.;
 if(!finite(value))return Step::cutoff;
 if(!derivatives)return Step::ok;
 // Principal sqrt is not holomorphic on its nonpositive real branch cut.
 if((a.imag()==0.&&a.real()<=0.)||(b.imag()==0.&&b.real()<=0.))return Step::cutoff;
 if(std::abs(ra)<1e-12||std::abs(rb)<1e-12)return Step::cutoff;
 first=z/ra-z/rb;second=1./(a*ra)-4./(b*rb);
 return finite(first)&&finite(second)?Step::ok:Step::cutoff;
}
inline int phaseBin(C z){constexpr double pi=3.1415926535897932384626433832795;return std::clamp(int(std::floor(16.*(std::arg(z)+pi)/(2.*pi))),0,15);}
inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations,double bailout){
 Result out;C z=p.julia?pixel:C(.37,.19),c=p.julia?p.selected:pixel,w=0.,previous=0.,previous_w=0.;out.final_z=z;
 if(!p.valid||!finite(pixel)||!finite(c)||!std::isfinite(bailout)){out.cutoff=true;return out;}
 const int budget=twenty_common::limit(iterations);const double cap=twenty_common::cutoff(bailout);bool hasPrevious=false;
 const bool memory=(p.mode==4||p.mode==9),newton=(p.mode==0||p.mode==8);
 for(int n=0;n<budget;++n){
  out.iterations=n;
  if(!finite(z)||!finite(w)){out.cutoff=true;break;}
  if(std::abs(z)>cap||(memory&&std::abs(w)>cap)){out.escaped=true;break;}
  out.trap=std::min(out.trap,std::abs(z));C f=0.,df=0.,next=0.,u=0.,v=0.,a=0.,b=0.;Step st=Step::ok;
  switch(p.mode){
  case 0:{
   st=projective(z,p.aux,f);if(st!=Step::ok)break;
   const C den=1.+p.aux*z*z;df=2.*z*(1.-p.aux*p.aux)/(den*den);break;
  }
  case 1:
   st=projective(z,p.aux,u);if(st!=Step::ok)break;
   if(std::abs(u)<1e-12){st=Step::pole;break;}f=u+1./u;break;
  case 2:{
   const C den=1.+p.aux*z*z;if(!finite(den)){st=Step::cutoff;break;}if(std::abs(den)<1e-12){st=Step::pole;break;}
   f=2.*z*(1.-p.aux*p.aux)/(den*den);break;
  }
  case 3:
   st=projective(z,rho,u);if(st!=Step::ok)break;
   st=projective(u,p.aux,a);if(st!=Step::ok)break;
   st=projective(z,p.aux,v);if(st!=Step::ok)break;
   st=projective(v,rho,b);if(st!=Step::ok)break;
   f=a-b;break;
  case 4:
   st=projective(z,p.aux,u);if(st!=Step::ok)break;
   st=projective(w,p.aux,v);if(st!=Step::ok)break;f=u-v;break;
  case 5:case 6:case 7:case 9:
   st=angular(z,u,a,b,false);if(st!=Step::ok)break;
   if(p.mode==5){f=u;break;}
   if((-p.aux*u).real()>700.){st=Step::cutoff;break;}
   v=std::exp(-p.aux*u);
   if(p.mode==6)f=v;
   else if(p.mode==7)f=1.-v;
   else {C dw,da,db;st=angular(w,dw,da,db,false);if(st!=Step::ok)break;if((-p.aux*dw).real()>700.){st=Step::cutoff;break;}f=v-std::exp(-p.aux*dw);}
   break;
  case 8:
   st=angular(z,u,f,df,true);break;
  default:st=Step::cutoff;break;
  }
  if(st!=Step::ok){out.pole=st==Step::pole;out.cutoff=st==Step::cutoff;break;}
  if(!finite(f)||!finite(df)){out.cutoff=true;break;}
  if(newton){
   // The stated Newton domain excludes derivative zero, including 0/0.
   if(std::abs(df)<1e-12){out.pole=true;break;}
   C correction=(f-c)/df;
   if(!finite(correction)){out.cutoff=true;break;}
   if(std::abs(f-c)<1e-10*(1.+std::abs(c))&&std::abs(correction)<1e-9*(1.+std::abs(z))){out.converged=true;out.basin=phaseBin(z);break;}
   next=z-p.strength*correction;
  }else next=c+p.strength*f;
  if(!finite(next)){out.cutoff=true;out.iterations=n+1;break;}
  C next_w=memory?z:w;
  if(std::abs(next)>cap||(memory&&std::abs(next_w)>cap)){z=next;w=next_w;out.iterations=n+1;out.escaped=true;break;}
  // Finite return classification only. For stateful maps both coordinates return.
  if(!newton&&n>=4){
   const double tol=1e-9*(1.+std::abs(next)),mtol=1e-9*(1.+std::abs(next_w));
   const bool fixed=std::abs(next-z)<=tol&&(!memory||std::abs(next_w-w)<=mtol);
   const bool two=hasPrevious&&std::abs(next-previous)<=tol&&(!memory||std::abs(next_w-previous_w)<=mtol);
   if(fixed||two){z=next;w=next_w;out.iterations=n+1;out.converged=true;out.basin=phaseBin(z);break;}
  }
  previous=z;previous_w=w;hasPrevious=true;z=next;w=next_w;out.iterations=n+1;
 }
 out.final_z=z;return out;
}
inline Result evaluate(int mode,C pixel,C selected,bool julia,double strength,double aux,int iterations,double bailout){return evaluatePrepared(pixel,prepare(mode,selected,julia,strength,aux),iterations,bailout);}
}
