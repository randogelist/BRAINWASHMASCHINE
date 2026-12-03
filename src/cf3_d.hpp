#pragma once
// Twenty finite, synthetic iterations suggested by CLOWNFIESTA heat/projective
// identities. Numerical images do not establish an NSE claim or fractality.
#include "a48_spec.hpp"
#include "twenty_common.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace cf3_d {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline constexpr int count=20;
// H=e^t cos z+.3e^(4t)cos(2z); R=(z²+r)/(1+r z²);
// R0 uses rho=-.25; D=1+sqrt(1+z²)-sqrt(4+z²), K=exp(-tD);
// Phi=(exp(z)-1-z)/z², Phi(0)=1/2, Phi'(0)=1/6.
// Unless marked memory: z' = c + s F(z). Memory maps reset w0=0 per
// pixel and update (z',w') simultaneously; F depends on old z,w.
inline constexpr a48_common::Spec specs[count]={
 {"CF3 Heat Zero Square","c+s H(z)^2",0.,0.,5.,.7,144,true,true,true,true,false,"Heat time tau",-.5,.5,.1,-.3,.2,1},
 {"CF3 Heat Third Ratio","c+s H'''/H'",0.,0.,5.,.8,144,true,true,true,true,false,"Heat time tau",-.5,.5,.1,-.3,.2,1},
 {"CF3 Heat Curvature Ratio","c+s H H''/(H')²",0.,0.,5.,.8,144,true,true,true,true,false,"Heat time tau",-.5,.5,.1,-.2,.3,1},
 {"CF3 Heat Logarithmic Square","c+s (H'/H)²",0.,0.,5.,.8,144,true,true,true,true,false,"Heat time tau",-.5,.5,.1,-.2,.3,1},
 {"CF3 Heat Derivative Memory","(z',w')=(c+s[H'(z)-H'(w)],z), w0=0",0.,0.,5.,1.,160,true,true,true,true,false,"Heat time tau",-.5,.5,.1,-.3,.2,1},
 {"CF3 Projective Product","c+s R_r(z)R_rho(z); rho=-.25",0.,0.,4.,1.,144,true,true,true,true,false,"Projective r",.1,.8,.35,-.3,.3,1},
 {"CF3 Projective Quotient","c+s R_r(z)/R_rho(z); rho=-.25",0.,0.,4.,-.75,144,true,true,true,true,false,"Projective r",.1,.8,.25,1.3,.2,1},
 {"CF3 Projective Sum","c+s(R_r(z)+R_rho(z)); rho=-.25",0.,0.,4.,.75,144,true,true,true,true,false,"Projective r",.1,.8,.75,-1.2,.3,1},
 {"CF3 Projective Log Product","c+s R_r(z) R_r'(z)",0.,0.,4.,1.,144,true,true,true,true,false,"Projective r",.1,.8,.35,-.3,.3,1},
 {"CF3 Projective Product Memory","(z',w')=(c+s R_r(z)R_r(w),z), w0=0",0.,0.,4.,1.,160,true,true,true,true,false,"Projective r",.1,.8,.35,-.3,.3,1},
 {"CF3 Angular Defect Square","c+s D(z)^2",0.,0.,5.,2.,144,true,true,true,false,false,"Unused",0.,0.,0.,.2,.8,1},
 {"CF3 Angular Defect Cayley","c+s D(z)/(1+D(z))",0.,0.,5.,-2.,144,true,true,true,false,false,"Unused",0.,0.,0.,-.2,.7,1},
 {"CF3 Angular Defect Jet","c+s z D(z)",0.,0.,5.,1.,144,true,true,true,false,false,"Unused",0.,0.,0.,-.3,.3,1},
 {"CF3 Transport Weighted Defect","c+s D(z)exp(-t D(z))",0.,0.,5.,-1.5,144,true,true,true,true,false,"Transport time t",.1,2.,.25,.2,.8,1},
 {"CF3 Transport Product Memory","(z',w')=(c+s K(z)K(w),z), w0=0",0.,0.,5.,-1.5,160,true,true,true,true,false,"Transport time t",.1,2.,1.5,1.3,.2,1},
 {"CF3 Phi Cubic","c+s Phi(z)^3",0.,0.,5.,1.2,144,true,true,true,false,false,"Unused",0.,0.,0.,-.3,.3,1},
 {"CF3 Phi Weighted Jet","c+s z Phi(z)",0.,0.,5.,1.2,144,true,true,true,false,false,"Unused",0.,0.,0.,-.3,.3,1},
 {"CF3 Phi Quadratic Gate","c+s Phi(z)/(1+z^2)",0.,0.,5.,1.3,144,true,true,true,false,false,"Unused",0.,0.,0.,-.3,.3,1},
 {"CF3 Phi Shift Ratio","c+s Phi(z+1)/Phi(z)",0.,0.,5.,-1.5,144,true,true,true,false,false,"Unused",0.,0.,0.,.2,.8,1},
 {"CF3 Phi Sum Memory","(z',w')=(c+s[Phi(z)+Phi(w)],z), w0=0",0.,0.,5.,1.3,160,true,true,true,false,false,"Unused",0.,0.,0.,-.3,.3,1}
};
struct Prepared {int mode=-1; C selected{}; bool julia=true,valid=false; double strength=0.,aux=0.,a=0.,b=0.;};
inline bool finite(C z){return twenty_common::finite(z);}
inline Prepared prepare(int mode,C c,bool julia,double strength,double aux){
 Prepared p;p.mode=mode;
 if(mode<0||mode>=count||!finite(c)||!std::isfinite(strength)||strength < -2.||strength > 2.)return p;
 const auto& spec=specs[mode];if(spec.uses_aux&&(!std::isfinite(aux)||aux<spec.aux_lo||aux>spec.aux_hi))return p;
 p.selected=c;p.julia=julia;p.strength=strength;p.aux=spec.uses_aux?aux:0.;
 if(mode<5){p.a=std::exp(aux);p.b=.3*std::exp(4.*aux);}p.valid=true;return p;
}
enum class Step {ok,pole,cutoff};
inline Step div(C x,C y,C& z){if(!finite(x)||!finite(y))return Step::cutoff;if(std::abs(y)<1e-12)return Step::pole;z=x/y;return finite(z)?Step::ok:Step::cutoff;}
inline Step projective(C z,double r,C& value){C z2=z*z;return div(z2+r,1.+r*z2,value);}
inline bool angular(C z,C& d){C zz=z*z;if(!finite(zz))return false;d=1.+std::sqrt(1.+zz)-std::sqrt(4.+zz);return finite(d);}
// Entire Phi and analytic Phi' via a cancellation-free Taylor series near0.
inline bool phi(C z,C& v,C& dv){
 if(!finite(z))return false;
 if(std::abs(z)<.5){C term=.5,dt=0.;v=term;dv=0.;for(int k=0;k<80;++k){dt=(dt*z+term)/double(k+3);term*=z/double(k+3);v+=term;dv+=dt;if(std::abs(term)<2e-16*(1.+std::abs(v))&&std::abs(dt)<2e-16*(1.+std::abs(dv)))return finite(v)&&finite(dv);}return false;}
 if(z.real()>700.)return false;
 const C e=std::exp(z),z2=z*z;v=(e-1.-z)/z2;dv=((z-2.)*e+z+2.)/(z2*z);return finite(v)&&finite(dv);
}
inline Step advance(const Prepared& p,C z,C w,C c,C& next,C& nextw){
 if(!p.valid||!finite(z)||!finite(w)||!finite(c))return Step::cutoff;
 C f=0.,u=0.,v=0.,a=0.,b=0.; Step st=Step::ok;
 if(p.mode<5){
  if(std::abs(z.imag())>350.||std::abs(w.imag())>350.)return Step::cutoff;
  const C H=p.a*std::cos(z)+p.b*std::cos(2.*z), H1=-p.a*std::sin(z)-2.*p.b*std::sin(2.*z);
  const C H2=-p.a*std::cos(z)-4.*p.b*std::cos(2.*z),H3=p.a*std::sin(z)+8.*p.b*std::sin(2.*z);
  switch(p.mode){case 0:f=H*H;break;case 1:st=div(H3,H1,f);break;case 2:st=div(H*H2,H1*H1,f);break;case 3:st=div(H1,H,u);if(st==Step::ok)f=u*u;break;case 4:f=H1-(-p.a*std::sin(w)-2.*p.b*std::sin(2.*w));break;}
 }else if(p.mode<10){
  st=projective(z,p.aux,u);if(st!=Step::ok)return st;
  switch(p.mode){case 5:st=projective(z,-.25,v);if(st==Step::ok)f=u*v;break;case 6:st=projective(z,-.25,v);if(st==Step::ok)st=div(u,v,f);break;case 7:st=projective(z,-.25,v);if(st==Step::ok)f=u+v;break;case 8:st=div(2.*z*(1.-p.aux*p.aux),(1.+p.aux*z*z)*(1.+p.aux*z*z),v);if(st==Step::ok)f=u*v;break;case 9:st=projective(w,p.aux,v);if(st==Step::ok)f=u*v;break;}
 }else if(p.mode<15){
  if(!angular(z,u))return Step::cutoff;
  switch(p.mode){case 10:f=u*u;break;case 11:st=div(u,1.+u,f);break;case 12:f=z*u;break;case 13:if((-p.aux*u).real()>700.)return Step::cutoff;f=u*std::exp(-p.aux*u);break;case 14:if(!angular(w,v)||(-p.aux*u).real()>700.||(-p.aux*v).real()>700.)return Step::cutoff;f=std::exp(-p.aux*u)*std::exp(-p.aux*v);break;}
 }else{
  if(!phi(z,u,a))return Step::cutoff;
  switch(p.mode){case 15:f=u*u*u;break;case 16:f=z*u;break;case 17:st=div(u,1.+z*z,f);break;case 18:if(!phi(z+1.,v,b))return Step::cutoff;st=div(v,u,f);break;case 19:if(!phi(w,v,b))return Step::cutoff;f=u+v;break;}
 }
 if(st!=Step::ok)return st;
 if(!finite(f))return Step::cutoff;
 next=c+p.strength*f;nextw=(p.mode==4||p.mode==9||p.mode==14||p.mode==19)?z:w;
 return finite(next)&&finite(nextw)?Step::ok:Step::cutoff;
}
inline int phaseBin(C z){constexpr double pi=3.14159265358979323846;return std::clamp(int(std::floor(16.*(std::arg(z)+pi)/(2.*pi))),0,15);}
inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations,double bailout){
 Result out;C z=p.julia?pixel:C(.37,.19),c=p.julia?p.selected:pixel,w=0.,prev=0.,prevw=0.;out.final_z=z;
 if(!p.valid||!finite(pixel)||!finite(c)||!std::isfinite(bailout)){out.cutoff=true;return out;}
 const int budget=twenty_common::limit(iterations);const double cap=twenty_common::cutoff(bailout);const bool mem=p.mode==4||p.mode==9||p.mode==14||p.mode==19;bool hasPrev=false;
 for(int n=0;n<budget;++n){out.iterations=n;if(!finite(z)||!finite(w)){out.cutoff=true;break;}if(std::abs(z)>cap||(mem&&std::abs(w)>cap)){out.escaped=true;break;}
  out.trap=std::min(out.trap,std::abs(z));C next,nw;const Step st=advance(p,z,w,c,next,nw);if(st!=Step::ok){out.pole=st==Step::pole;out.cutoff=st==Step::cutoff;break;}
  if(std::abs(next)>cap||(mem&&std::abs(nw)>cap)){z=next;w=nw;out.iterations=n+1;out.escaped=true;break;}
  if(n>=5){const double t=1e-9*(1.+std::abs(next)),tw=1e-9*(1.+std::abs(nw));const bool one=std::abs(next-z)<=t&&(!mem||std::abs(nw-w)<=tw);const bool two=hasPrev&&std::abs(next-prev)<=t&&(!mem||std::abs(nw-prevw)<=tw);if(one||two){z=next;w=nw;out.iterations=n+1;out.converged=true;out.basin=phaseBin(z);break;}}
  prev=z;prevw=w;hasPrev=true;z=next;w=nw;out.iterations=n+1;
 }out.final_z=z;return out;
}
inline Result evaluate(int mode,C pixel,C selected,bool julia,double strength,double aux,int it,double bailout){return evaluatePrepared(pixel,prepare(mode,selected,julia,strength,aux),it,bailout);}
} // namespace cf3_d
