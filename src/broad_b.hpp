#pragma once
// Synthetic complex maps for finite exploratory dynamical portraits.
// All arithmetic is CPU double; finite escape/pole tests are numerical.
#include "twenty_common.hpp"
#include "a48_spec.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace broad_b {
using C=twenty_common::C;
using Result=twenty_common::Result;

// Julia plane: pixel is z_0, selected_c is c. Parameter plane: pixel is c,
// z_0=0 except reciprocal feedback, which uses 0.5+0.2i. Lambda Atlas is a
// single-plane exception: pixel is complex lambda, selected_c is c, and the
// seed is aux+0.1i; strength scales lambda. All parameter choices are
// exploratory numerical maps, not a theorem or an identified PDE flow.
inline constexpr a48_common::Spec specs[10]={
 {"Blaschke Pair Drift", "c+s B_a(z) B_(-.4)(z); a=.3 exp(i t)",0.,0.,4.,.8,100,true,true,true,true,false,"Pole phase t",-3.141592653589793,3.141592653589793,.4,-.2,.23,1},
 {"Chebyshev Pole Gate", "z^3-3z+c+s/(z^2-t^2)",0.,0.,4.,.15,100,true,true,true,true,false,"Pole distance t",.1,1.8,.7,-.2,.3,1},
 {"Anti-Mobius Garden", "c+s ((conj(z)-a)/(1-conj(a)conj(z)))^2",0.,0.,4.,.9,100,true,true,true,true,false,"Pole phase t",-3.141592653589793,3.141592653589793,.5,.1,.25,1},
 {"Alternating Tricorn", "even: z^2+c+s; odd: conj(z)^2+c+i t",0.,0.,4.,.2,100,true,true,true,true,false,"Odd-step shift t",-1.,1.,.13,0.,.2,1},
 {"Harmonic Conjugate", "z^2+c+s conj(z)/(1+t |z|^2)",0.,0.,4.,.3,100,true,true,true,true,false,"Saturation t",.1,3.,1.,-.3,.3,1},
 {"Spectral Transfer", "(z^2-1)/(z^2+t)+c+s z",0.,0.,4.,-.9,100,true,true,true,true,false,"Pole scale t",.1,2.,.5,-.7,.05,1},
 {"Two-Pole Flow", "z^2+c+s z/(1+t z+z^2)",0.,0.,4.,.25,100,true,true,true,true,false,"Pole balance t",-1.8,1.8,.7,-.25,.15,1},
 {"Cubic Lambda Atlas", "L-plane: z^2+c+s L(z^3-z); z0=t+.1i",0.,0.,4.,1.,100,false,true,true,true,false,"Seed real t",-1.5,1.5,.5,-.2,.3,1},
 {"Square-Root Sheet", "z^2+c+s sqrt(z^2+t), principal branch",0.,0.,4.,.25,100,true,true,true,true,false,"Branch shift t",-1.5,1.5,.5,-.2,.35,1},
 {"Reciprocal Feedback", "c+s(z+1/z)+t z^2",0.,0.,4.,.3,100,true,true,true,true,false,"Quadratic t",-1.5,1.5,.4,-.3,.2,1}
};

enum class Step {ok,pole,cutoff};
inline bool finite(C z){return twenty_common::finite(z);}
inline Step divide(C n,C d,C& out){
 if(!finite(n)||!finite(d))return Step::cutoff;
 if(std::abs(d)<1e-12)return Step::pole;
 out=n/d;return finite(out)?Step::ok:Step::cutoff;
}
// L is only used by mode 7; n starts at zero.
inline Step advance(int i,C z,C c,C L,double s,double t,int n,C& next) {
 if(i<0||i>=10||!finite(z)||!finite(c)||!finite(L)||!std::isfinite(s)||!std::isfinite(t))return Step::cutoff;
 C v=0.,w=0.;Step st=Step::ok;
 switch(i){
 case 0: {
   if(s==0.){next=c;break;}
   const C a=std::polar(.3,t);
   st=divide(z-a,1.-std::conj(a)*z,v);if(st!=Step::ok)return st;
   st=divide(z+.4,1.+.4*z,w);if(st!=Step::ok)return st;
   next=c+s*v*w;break;
 }
 case 1:
   if(s==0.)next=z*z*z-3.*z+c;
   else {st=divide(C(s,0.),z*z-t*t,v);if(st!=Step::ok)return st;next=z*z*z-3.*z+c+v;}
   break;
 case 2: {
   if(s==0.){next=c;break;}
   const C a=std::polar(.3,t),wz=std::conj(z);
   st=divide(wz-a,1.-std::conj(a)*wz,v);if(st!=Step::ok)return st;
   next=c+s*v*v;break;
 }
 case 3:
   if((n&1)==0)next=z*z+c+s;
   else {const C w=std::conj(z);next=w*w+c+C(0.,t);}break;
 case 4: {
   const double d=1.+t*std::norm(z);
   if(!std::isfinite(d)||d<=0.)return Step::cutoff;
   next=z*z+c+s*std::conj(z)/d;break;
 }
 case 5:
   st=divide(z*z-1.,z*z+t,v);if(st!=Step::ok)return st;
   next=v+c+s*z;break;
 case 6:
   if(s==0.)next=z*z+c;
   else {st=divide(s*z,1.+t*z+z*z,v);if(st!=Step::ok)return st;next=z*z+c+v;}
   break;
 case 7: next=z*z+c+s*L*(z*z*z-z);break;
 case 8: next=z*z+c+s*std::sqrt(z*z+t);break;
 case 9:
   if(s==0.)next=c+t*z*z;
   else {st=divide(C(1.,0.),z,v);if(st!=Step::ok)return st;next=c+s*(z+v)+t*z*z;}
   break;
 }
 return finite(next)?Step::ok:Step::cutoff;
}

inline Result evaluate(int i,C pixel,C selected_c,bool julia,double strength,double aux,int iterations,double bailout) {
 Result out;
 if(i<0||i>=10||!finite(pixel)||!finite(selected_c)||!std::isfinite(strength)||!std::isfinite(aux)){
   out.cutoff=true;out.final_z=pixel;return out;
 }
 const auto& spec=specs[i];
 if(aux<spec.aux_lo||aux>spec.aux_hi){out.cutoff=true;out.final_z=pixel;return out;}
 const C c=i==7?selected_c:(julia?selected_c:pixel);
 const C L=i==7?pixel:C(0.,0.);
 C z=i==7?C(aux,.1):(julia?pixel:(i==9?C(.5,.2):C(0.,0.)));
 C previous=0.;bool hasPrevious=false;
 const int count=twenty_common::limit(iterations);const double cap=twenty_common::cutoff(bailout);
 out.final_z=z;
 for(int n=0;n<count;++n){
   out.iterations=n;
   if(!finite(z)){out.cutoff=true;break;}
   if(std::abs(z)>cap){out.escaped=true;break;}
   out.trap=std::min(out.trap,std::abs(z));C next;
   const Step st=advance(i,z,c,L,strength,aux,n,next);
   if(st!=Step::ok){out.pole=st==Step::pole;out.cutoff=st==Step::cutoff;break;}
   if(i==0||i==2||i==5){
     // A finite small-return classification, not a certificate of an
     // attracting cycle. The period-2 check uses the preceding state.
     const double tolerance=1e-9*(1.+std::abs(next));
     const bool fixed=std::abs(next-z)<=tolerance;
     const bool two=hasPrevious&&std::abs(next-previous)<=tolerance;
     if(fixed||two){
       const double pi=3.141592653589793238462643383279502884;
       out.converged=true;
       out.basin=std::clamp(int(std::floor(12.*(std::arg(next)+pi)/(2.*pi))),0,11);
       z=next;out.iterations=n+1;break;
     }
   }
   previous=z;hasPrevious=true;
   z=next;out.iterations=n+1;
 }
 out.final_z=z;return out;
}
} // namespace broad_b
