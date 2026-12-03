#pragma once
// CLOWNFIESTA round 2 candidates 11--20. Finite synthetic complex maps; not NSE
// trajectories or fractality certificates. Parameter planes start at .37+.19i.
#include "a48_spec.hpp"
#include "twenty_common.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace cf2_b {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline constexpr int count=10;
inline constexpr a48_common::Spec specs[count]={
 {"CF2 Heat Gram Defect","c+s (m0 m2-m1^2)",.5,0.,1.2,-.8,144,true,true,true,false,false,"Unused",0.,0.,0.,.2,.15,1},
 {"CF2 Shifted Moment Gram","c+s (m1 m3-m2^2)",.5,0.,2.,.0025,144,true,true,true,false,false,"Unused",0.,0.,0.,-.18,.26,1},
 {"CF2 Heat Normalized Variance","c+s (m0 m2-m1^2)/m0^2",.2,0.,3.,.6,144,true,true,true,false,false,"Unused",0.,0.,0.,-.25,.18,1},
 {"CF2 Gram Defect Newton","z-s (m0 m2-m1^2-c)/(m1 m2-m0 m3)",.2,0.,3.,1.,144,true,true,true,false,false,"Unused",0.,0.,0.,.1,.05,1},
 {"CF2 Moment Ratio Difference","c+s (m2/m1-m1/m0)",.2,0.,1.2,.8,144,true,true,true,false,false,"Unused",0.,0.,0.,-.35,.45,1},
 {"CF2 Heat Zero Flow Euler","z+s H''/H'; H=e^t cos z+.3e^(4t) cos 2z",0.,0.,5.,.4,144,false,false,true,true,false,"Heat time tau",-.5,.5,.1,0.,0.,1},
 {"CF2 Heat Zero Flow Forcing","c+s H''/H'; H=e^t cos z+.3e^(4t) cos 2z",0.,0.,1.2,-.2,144,true,true,true,true,false,"Heat time tau",-.5,.5,.1,.2,.15,1},
 {"CF2 Heat Zero Flow Square","c+s (H''/H')^2",0.,0.,5.,.5,144,true,true,true,true,false,"Heat time tau",-.5,.5,.1,-.2,.3,1},
 {"CF2 Heat Critical Newton","z-s (H'-c)/H''",0.,0.,5.,1.,144,true,true,true,true,false,"Heat time tau",-.5,.5,.1,.12,.1,1},
 {"CF2 Heat Collision Newton","z-s ((H')^2-c)/(2 H' H'')",0.,0.,5.,1.,144,true,true,true,true,false,"Heat time tau",-.5,.5,.1,.12,.1,1}
};
struct Prepared { int mode=-1; C selected{}; bool julia=true,valid=false; double strength=0.,aux=0.,a=0.,b=0.; };
inline bool finite(C z){return twenty_common::finite(z);}
inline Prepared prepare(int mode,C selected,bool julia,double strength,double aux){
 Prepared p;p.mode=mode;
 if(mode<0||mode>=count||!std::isfinite(strength)||strength< -2.||strength>2.)return p;
 const auto& sp=specs[mode];
 if(sp.uses_c&&!finite(selected))return p;
 if(sp.uses_aux&&(!std::isfinite(aux)||aux<sp.aux_lo||aux>sp.aux_hi))return p;
 p.selected=sp.uses_c?selected:C(0.,0.);p.julia=sp.dual?julia:true;
 p.strength=strength;p.aux=sp.uses_aux?aux:0.;
 if(mode>=5){p.a=std::exp(p.aux);p.b=.3*std::exp(4.*p.aux);}
 p.valid=true;return p;
}
inline int phaseBin(C z){ constexpr double pi=3.14159265358979323846;return std::clamp(int(std::floor(16.*(std::arg(z)+pi)/(2.*pi))),0,15); }
enum class Status {ok,pole,cutoff};
inline Status quotient(C n,C d,C& value){
 if(!finite(n)||!finite(d))return Status::cutoff;
 if(std::abs(d)<1e-12)return Status::pole;
 value=n/d;return finite(value)?Status::ok:Status::cutoff;
}
// Independent single-step primitive, exposed for analytic fixture testing.
// For the two Newton maps: F, F' and the returned next iterate are explicit.
inline Status step(const Prepared& p,C z,C c,C& next,C& residual,C& derivative){
 if(!p.valid||!finite(z)||!finite(c))return Status::cutoff;
 C v=0.;residual=0.;derivative=0.;const double s=p.strength;
 if(p.mode<5){
   C m[4]={0.,0.,0.,0.};
   for(double l:{1.,4.,9.}){
     const C exponent=-l*z;if(exponent.real()>700.)return Status::cutoff;
     const C e=std::exp(exponent);double power=1.;
     for(int k=0;k<4;++k){m[k]+=power*e;power*=l;}
   }
   for(C x:m)if(!finite(x))return Status::cutoff;
   const C gram=m[0]*m[2]-m[1]*m[1];
   switch(p.mode){
   case 0:v=gram;break;
   case 1:v=m[1]*m[3]-m[2]*m[2];break;
   case 2:{const auto st=quotient(gram,m[0]*m[0],v);if(st!=Status::ok)return st;break;}
   case 3:residual=gram-c;derivative=m[1]*m[2]-m[0]*m[3];break;
   case 4:{C x,y;auto st=quotient(m[2],m[1],x);if(st!=Status::ok)return st;
           st=quotient(m[1],m[0],y);if(st!=Status::ok)return st;v=x-y;break;}
   }
 }else{
   if(std::abs(z.imag())>350.)return Status::cutoff;
   const C h1=-p.a*std::sin(z)-2.*p.b*std::sin(2.*z);
   const C h2=-p.a*std::cos(z)-4.*p.b*std::cos(2.*z);
   if(!finite(h1)||!finite(h2))return Status::cutoff;
   if(p.mode==8){residual=h1-c;derivative=h2;}
   else if(p.mode==9){residual=h1*h1-c;derivative=2.*h1*h2;}
   else {const auto st=quotient(h2,h1,v);if(st!=Status::ok)return st;if(p.mode==7)v*=v;}
 }
 if(p.mode==3||p.mode==8||p.mode==9){
   if(!finite(residual)||!finite(derivative))return Status::cutoff;
   // Newton is defined only where F' is nonzero, including at exact roots.
   if(std::abs(derivative)<1e-12)return Status::pole;
   if(residual==C(0.,0.)){next=z;return Status::ok;}
   C correction;const auto st=quotient(residual,derivative,correction);if(st!=Status::ok)return st;
   next=z-s*correction;
 }else if(p.mode==5)next=z+s*v;
 else next=c+s*v;
 return finite(next)?Status::ok:Status::cutoff;
}
inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations,double bailout){
 Result out;C z=p.julia?pixel:C(.37,.19),c=p.julia?p.selected:pixel;out.final_z=z;
 if(!p.valid||!finite(pixel)||!finite(c)||!std::isfinite(bailout)){out.cutoff=true;return out;}
 const int budget=twenty_common::limit(iterations);const double cap=twenty_common::cutoff(bailout);
 C previous=0.;bool hasPrevious=false;const bool root=p.mode==3||p.mode==8||p.mode==9;
 for(int n=0;n<budget;++n){
   out.iterations=n;if(!finite(z)){out.cutoff=true;break;}if(std::abs(z)>cap){out.escaped=true;break;}
   out.trap=std::min(out.trap,std::abs(z));C next,residual,derivative;
   const Status status=step(p,z,c,next,residual,derivative);
   if(status!=Status::ok){out.pole=status==Status::pole;out.cutoff=status==Status::cutoff;break;}
   if(root){
     const double scale=1.+std::abs(c),tol=1e-9*(1.+std::abs(z));
     const bool small=std::abs(residual)<=1e-10*scale;
     const bool correction=residual==C(0.,0.)||(small&&std::abs(derivative)>=1e-12&&std::abs(residual/derivative)<=tol);
     if(small&&correction){out.converged=true;out.basin=phaseBin(z);break;}
   }else if(n>=5){
     const double tol=1e-9*(1.+std::abs(next));
     if(std::abs(next-z)<=tol||(hasPrevious&&std::abs(next-previous)<=tol)){
       z=next;out.iterations=n+1;if(std::abs(z)>cap)out.escaped=true;
       else {out.converged=true;out.basin=phaseBin(z);}break;
     }
   }
   previous=z;hasPrevious=true;z=next;out.iterations=n+1;
   if(std::abs(z)>cap){out.escaped=true;break;}
 }
 out.final_z=z;return out;
}
inline Result evaluate(int mode,C pixel,C selected,bool julia,double strength,double aux,int iterations,double bailout){
 return evaluatePrepared(pixel,prepare(mode,selected,julia,strength,aux),iterations,bailout);
}
} // namespace cf2_b
