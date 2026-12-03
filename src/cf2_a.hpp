#pragma once
// CLOWNFIESTA second round 1..10. Finite exploratory iterations; no NSE proof.
#include "a48_spec.hpp"
#include "twenty_common.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace cf2_a {
using C=twenty_common::C; using Result=twenty_common::Result;
inline constexpr int count=10;
inline constexpr a48_common::Spec specs[count]={
 {"CF2 Heat Product Defect","c+s(H_t(z)^2-H_2t(z))",0.,0.,4.,1.4,128,true,true,true,true,false,"Heat time t",.1,2.,1.,-.2,.35,1},
 {"CF2 Heat Odd Difference","c+s(H_t(z)-H_t(-z))",0.,0.,4.,1.5,128,true,true,true,true,false,"Heat time t",.1,2.,1.,-.3,.3,1},
 {"CF2 Heat Reciprocal Product","c+s H_t(z)H_t(-z)",0.,0.,4.,.246909,128,true,true,true,true,false,"Heat time t",.1,2.,1.66592,1.38292,.281246,1},
 {"CF2 Heat Logarithmic Jet","c+s H_t'(z)/H_t(z)",0.,0.,4.,-1.88559,128,true,true,true,true,false,"Heat time t",.1,2.,1.84041,-.883177,-.0842795,0},
 {"CF2 Heat Slab Newton","z-s(H_t(z)-c)/H_t'(z)",0.,0.,5.,1.,128,true,true,true,true,false,"Heat time t",.1,2.,1.,.3,.15,1},
 {"CF2 Q Clock Quotient","c+s f_N(qz)/f_N(z), N=6",0.,0.,4.,1.3,128,true,true,true,true,false,"Shell ratio q",.2,.8,.5,-.3,.35,1},
 {"CF2 Q Logarithmic Jet","c+s z f_N'(z)/f_N(z), N=6",0.,0.,4.,1.2,128,true,true,true,true,false,"Shell ratio q",.2,.8,.5,-.3,.35,1},
 {"CF2 Q Shell Newton","z-s(Pi_2(z)-c)/Pi_2'(z), N=6",0.,0.,4.,1.,128,true,true,true,true,false,"Shell ratio q",.2,.8,.5,.1,.1,1},
 {"CF2 Q Shell Product","c+s Pi_1(z)Pi_2(z), N=6",0.,0.,4.,1.,128,true,true,true,true,false,"Shell ratio q",.2,.8,.5,-.4,.35,1},
 {"CF2 Q Shell Ratio","c+s Pi_2(z)/(1+Pi_1(z)), N=6",0.,0.,4.,-1.92473,128,true,true,true,true,false,"Shell ratio q",.2,.8,.507886,-.880167,-.515936,0}
};
struct Prepared {int mode=-1;C selected=0.;bool julia=true,valid=false;double strength=0.,aux=1.,q6=0.,a1=0.,a2=0.;};
inline bool finite(C z){return twenty_common::finite(z);}
inline Prepared prepare(int mode,C selected,bool julia,double strength,double aux){
 Prepared p;p.mode=mode;p.selected=selected;p.julia=julia;p.strength=strength;p.aux=aux;
 if(mode<0||mode>=count||!finite(selected)||!std::isfinite(strength)||!std::isfinite(aux)||strength < -2.||strength>2.||aux<specs[mode].aux_lo||aux>specs[mode].aux_hi)return p;
 if(mode>=5){p.q6=std::pow(aux,6);p.a1=1./(1.-aux);p.a2=p.a1*aux/(1.-aux*aux);}p.valid=true;return p;
}
enum class Step {ok,pole,cutoff};
// Stable analytic entire kernel and derivative, including H_t(0)=t.
inline bool heat(C z,double t,C& h,C& dh){
 C x=-t*z;if(!finite(x))return false;
 if(std::abs(x)<1.){
  C term=1.,dterm=0.,sum=1.,dsum=0.;
  for(int k=1;k<=40;++k){
   dterm=(dterm*x+term)/double(k+1);term*=x/double(k+1);sum+=term;dsum+=dterm;
   if(k>=5&&std::abs(term)<=2e-16*(1.+std::abs(sum))&&
      std::abs(dterm)<=2e-16*(1.+std::abs(dsum)))break;
  }
  h=t*sum;dh=-t*t*dsum;
 }else{
  if(x.real()>700.)return false;
  const C e=std::exp(x);h=(1.-e)/z;dh=((1.+t*z)*e-1.)/(z*z);
 }
 return finite(h)&&finite(dh);
}
inline Step quotient(C num,C den,C& out){if(!finite(num)||!finite(den))return Step::cutoff;if(std::abs(den)<1e-12)return Step::pole;out=num/den;return finite(out)?Step::ok:Step::cutoff;}
// Return f_N and its logarithmic derivative on the original product domain.
inline Step clock(C z,double q,C& f,C& logder){
 C prod=1.;logder=0.;double powq=1.;
 for(int j=0;j<6;++j){const C d=1.+powq*z;if(!finite(d))return Step::cutoff;if(std::abs(d)<1e-12)return Step::pole;prod*=d;logder-=powq/d;powq*=q;}
 if(!finite(prod)||!finite(logder))return Step::cutoff;
 if(std::abs(prod)<1e-300)return Step::cutoff;
 f=1./prod;return finite(f)?Step::ok:Step::cutoff;
}
inline Step step(const Prepared& p,C z,C c,C& next,bool& root){
 root=false;C f=0.,d=0.,v=0.;const double s=p.strength,t=p.aux;
 if(p.mode<5){
  C h,dh;if(!heat(z,t,h,dh))return Step::cutoff;
  if(p.mode==0){C h2,dummy;if(!heat(z,2.*t,h2,dummy))return Step::cutoff;v=h*h-h2;}
  else if(p.mode==1||p.mode==2){C other,dummy;if(!heat(-z,t,other,dummy))return Step::cutoff;v=p.mode==1?h-other:h*other;}
  else if(p.mode==3){const Step st=quotient(dh,h,v);if(st!=Step::ok)return st;}
  else {f=h-c;d=dh;}
 }else{
  C f0,ld;Step st=clock(z,t,f0,ld);if(st!=Step::ok)return st;
  const C pi1=p.a1*z*f0,pi2=p.a2*z*z*f0;
  switch(p.mode){
   case 5:{C fq,lq;st=clock(t*z,t,fq,lq);if(st!=Step::ok)return st;st=quotient(fq,f0,v);if(st!=Step::ok)return st;break;}
   case 6:v=z*ld;break;
   case 7:f=pi2-c;d=p.a2*f0*(2.*z+z*z*ld);break;
   case 8:v=pi1*pi2;break;
   default:st=quotient(pi2,1.+pi1,v);if(st!=Step::ok)return st;break;
  }
 }
 if(p.mode==4||p.mode==7){
  if(!finite(f)||!finite(d))return Step::cutoff;
  if(std::abs(d)<1e-12)return Step::pole;
  if(f==C(0.,0.)){root=true;next=z;return Step::ok;}
  const C correction=f/d;
  if(std::abs(f)<1e-10*(1.+std::abs(c))&&std::abs(correction)<1e-9*(1.+std::abs(z))){root=true;next=z;return Step::ok;}
  next=z-s*correction;
 }else next=c+s*v;
 return finite(next)?Step::ok:Step::cutoff;
}
inline int phaseBin(C z){constexpr double pi=3.14159265358979323846;return std::clamp(int(std::floor(16.*(std::arg(z)+pi)/(2.*pi))),0,15);}
inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations,double bailout){
 Result out;C z=p.julia?pixel:C(.37,.19),c=p.julia?p.selected:pixel;out.final_z=z;
 if(!p.valid||!finite(pixel)||!finite(c)||!std::isfinite(bailout)){out.cutoff=true;return out;}
 const int nmax=twenty_common::limit(iterations);const double cap=twenty_common::cutoff(bailout);C prev=0.;bool havePrev=false;
 for(int n=0;n<nmax;++n){out.iterations=n;if(!finite(z)){out.cutoff=true;break;}if(std::abs(z)>cap){out.escaped=true;break;}out.trap=std::min(out.trap,std::abs(z));
  C next;bool root=false;const Step st=step(p,z,c,next,root);if(st!=Step::ok){out.pole=st==Step::pole;out.cutoff=st==Step::cutoff;break;}
  if(root){out.converged=true;out.basin=phaseBin(z);break;}
  if(std::abs(next)>cap){z=next;out.escaped=true;out.iterations=n+1;break;}
  if(p.mode!=4&&p.mode!=7&&n>=4&&(std::abs(next-z)<=1e-9*(1.+std::abs(next))||(havePrev&&std::abs(next-prev)<=1e-9*(1.+std::abs(next))))){z=next;out.converged=true;out.basin=phaseBin(z);out.iterations=n+1;break;}
  prev=z;havePrev=true;z=next;out.iterations=n+1;
 }out.final_z=z;return out;
}
inline Result evaluate(int mode,C pixel,C selected,bool julia,double strength,double aux,int iterations,double bailout){return evaluatePrepared(pixel,prepare(mode,selected,julia,strength,aux),iterations,bailout);}
} // namespace cf2_a
