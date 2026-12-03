#pragma once
// CLOWNFIESTA CF01--CF10: explicitly proposed finite complex maps.
// Source identities motivate these maps; no NSE flow or proven fractality is
// asserted. CPU double, principal square roots, deterministic initial state.
#include "a48_spec.hpp"
#include "twenty_common.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace clown_a {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline constexpr a48_common::Spec specs[10]={
 {"CF Heat-Gram Poles", "c+s (5z^2+1)/(2z^2(1+z^2))",0.,0.,4.,.3,100,true,true,true,false,false,"Unused",0.,0.,0.,-.35,.25,1},
 {"CF Heat-Slab Entire", "c+s (1-exp(-t z))/z; value at zero=c+s t",0.,0.,4.,-1.8,100,true,true,true,true,false,"Heat interval t",.05,2.,1.,.28,.39,1},
 {"CF Ordered Barrier", "c+z+h z/(1-z)",0.,0.,4.,.5,100,true,true,true,false,false,"Unused",0.,0.,0.,.5,.5,1},
 {"CF Heat-Order Defect", "c+s d/((1-z-d)(1-z))",.8,0.,2.,1.61,100,true,true,true,true,false,"Pulse displacement d",-1.,1.,.375,1.24,.56,1},
 {"CF Slab-Margin Newton", "z-s (p1 p2-c)/(p1' p2+p1 p2'); pj=(z-dj)(1-z)-hj z",0.,0.,4.,1.,100,true,true,true,true,false,"Second slab defect d2",-.5,.5,1./6.,.03,.04,1},
 {"CF Defect Exponential", "c+s z^2 exp(t z^2)",0.,0.,4.,.65,100,true,true,true,true,false,"Heat amplification t",.05,2.,.45,-.2,.3,1},
 {"CF Implicit Barrier Sheet", "(1+z+c-h-sqrt((1+z+c-h)^2-4(z+c)))/2",0.,0.,4.,.25,100,true,true,true,false,false,"Unused",0.,0.,0.,.3,.5,1},
 {"CF Young Optimum Sheet", "c+s (sqrt(z^2+4z)-z)/2",-1.,0.,4.,-2.,100,true,true,true,false,false,"Unused",0.,0.,0.,1.,.15,1},
 {"CF Rational Amplification", "c+s (m/(m-z))^m; m fixed per orbit",0.,0.,4.,.7,100,true,true,true,true,true,"Amplification order m",3.,8.,4.,-.4,.3,1},
 {"CF Cubic Comparison Sheet", "c+s z/sqrt(1-tau z^2)",0.,0.,4.,.9,100,true,true,true,true,false,"Growth clock tau",.05,2.,.4,.12,.21,1}
};

struct Prepared {
 int mode=-1,order=4;
 C selected=0.;
 bool julia=true,valid=false;
 double strength=0.,aux=0.,p1_linear=2./3.,p2_linear=.5;
};
inline bool finite(C z){return twenty_common::finite(z);}
inline Prepared prepare(int mode,C selected,bool julia,double strength,double aux){
 Prepared p;p.mode=mode;p.selected=selected;p.julia=julia;p.strength=strength;p.aux=aux;
 if(mode<0||mode>=10||!finite(selected)||!std::isfinite(strength)||!std::isfinite(aux))return p;
 const auto& spec=specs[mode];
 if(spec.uses_aux&&(aux<spec.aux_lo||aux>spec.aux_hi))return p;
 if(mode==6&&(strength<.05||strength>.95))return p;
 if(mode==8){p.order=int(std::lround(aux));p.aux=double(p.order);}
 // p1=-z^2+(1+d1-h1)z-d1; p2 similarly. d1=1/12,
 // h1=1/4,h2=1/3; d2 is the named auxiliary. No per-pixel setup.
 p.p1_linear=1.+1./12.-1./4.;
 p.p2_linear=1.+aux-1./3.;
 p.valid=true;return p;
}
inline int phaseBin(C z){
 constexpr double pi=3.141592653589793238462643383279502884;
 return std::clamp(int(std::floor(12.*(std::arg(z)+pi)/(2.*pi))),0,11);
}
inline C intPower(C z,int exponent){
 C out=1.;while(exponent>0){if(exponent&1)out*=z;exponent>>=1;if(exponent)z*=z;}return out;
}
// The entire heat-slab kernel. The small-argument series avoids cancellation
// at the removable singularity; its value at zero is exactly t.
inline bool heatSlab(C z,double t,C& out){
 const C w=-t*z;
 if(!finite(w))return false;
 if(std::abs(w)<.5){
  C term=1.,sum=1.;
  for(int n=1;n<=18;++n){term*=w/double(n+1);sum+=term;}
  out=t*sum;return finite(out);
 }
 if(w.real()>700.)return false;
 out=(1.-std::exp(w))/z;return finite(out);
}
// Principal-root solution. Rationalization is used only where it avoids
// subtracting nearly equal terms; it preserves the same sheet.
inline bool implicitBarrier(C v,double h,C& out){
 const C a=1.+v-h,disc=a*a-4.*v;
 if(!finite(a)||!finite(disc))return false;
 const C root=std::sqrt(disc),plus=a+root,minus=a-root;
 if(std::abs(plus)>std::abs(minus)&&std::abs(plus)>0.)out=2.*v/plus;
 else out=.5*minus;
 return finite(out);
}
inline C youngSheet(C z){
 if(z==C(0.,0.))return C(0.,0.);
 const C root=std::sqrt(z*z+4.*z),plus=root+z,minus=root-z;
 return std::abs(plus)>std::abs(minus)&&std::abs(plus)>0. ? 2.*z/plus : .5*minus;
}

inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations,double bailout){
 Result out;
 C z=p.julia?pixel:C(.37,.19),c=p.julia?p.selected:pixel;
 out.final_z=z;
 if(!p.valid||!finite(pixel)||!finite(c)||!std::isfinite(bailout)){out.cutoff=true;return out;}
 const int count=twenty_common::limit(iterations);const double cap=twenty_common::cutoff(bailout);
 C previous=0.;bool hasPrevious=false;
 for(int n=0;n<count;++n){
  out.iterations=n;
  if(!finite(z)){out.cutoff=true;break;}
  if(std::abs(z)>cap){out.escaped=true;break;}
  out.trap=std::min(out.trap,std::abs(z));
  C next=0.,den=1.;
  const double s=p.strength,t=p.aux;
  switch(p.mode){
   case 0: {
    if(s==0.){next=c;break;}
    const C z2=z*z;den=2.*z2*(1.+z2);
    if(std::abs(den)<1e-12){out.pole=true;break;}
    next=c+s*(5.*z2+1.)/den;break;
   }
   case 1: {
    if(s==0.){next=c;break;}C kernel;
    if(!heatSlab(z,t,kernel)){out.cutoff=true;break;}
    next=c+s*kernel;break;
   }
   case 2:
    if(s==0.)next=c+z;
    else {den=1.-z;if(std::abs(den)<1e-12){out.pole=true;break;}next=c+z+s*z/den;}
    break;
   case 3:
    if(s==0.||t==0.)next=c;
    else {den=(1.-z-t)*(1.-z);if(std::abs(den)<1e-12){out.pole=true;break;}next=c+s*t/den;}
    break;
   case 4: {
    const C f1=(-z+p.p1_linear)*z-1./12.,f2=(-z+p.p2_linear)*z-t;
    const C d1=p.p1_linear-2.*z,d2=p.p2_linear-2.*z;
    const C f=f1*f2-c,df=d1*f2+f1*d2;
    if(!finite(f)||!finite(df)){out.cutoff=true;break;}
    if(std::abs(f)<1e-10*(1.+std::abs(c))&&
       (f==C(0.,0.)||(std::abs(df)>1e-12&&std::abs(f/df)<1e-6*(1.+std::abs(z))))){
     out.converged=true;out.basin=phaseBin(z);break;
    }
    if(s==0.){next=z;break;}
    if(std::abs(df)<1e-12){out.pole=true;break;}
    next=z-s*f/df;break;
   }
   case 5: {
    if(s==0.){next=c;break;}const C z2=z*z,arg=t*z2;
    if(!finite(arg)||arg.real()>700.){out.cutoff=true;break;}
    next=c+s*z2*std::exp(arg);break;
   }
   case 6:
    if(!implicitBarrier(z+c,s,next))out.cutoff=true;
    break;
   case 7:
    if(s==0.)next=c;
    else next=c+s*youngSheet(z);
    break;
   case 8: {
    if(s==0.){next=c;break;}den=double(p.order)-z;
    if(std::abs(den)<1e-12){out.pole=true;break;}
    next=c+s*intPower(double(p.order)/den,p.order);break;
   }
   case 9:
    if(s==0.)next=c;
    else {den=std::sqrt(1.-t*z*z);if(std::abs(den)<1e-12){out.pole=true;break;}next=c+s*z/den;}
    break;
  }
  if(out.pole||out.cutoff||out.converged)break;
  if(!finite(next)){out.cutoff=true;out.iterations=n+1;break;}
  // The computed endpoint belongs to this iteration, including when it is
  // the final budgeted step. Classify its finite bailout crossing now.
  if(std::abs(next)>cap){
   z=next;out.iterations=n+1;out.escaped=true;break;
  }
  // Finite small-return coloring only; no periodicity or attraction proof.
  // Newton uses its polynomial residual instead, including at strength zero.
  if(p.mode!=4&&n>=4){
   const double tol=1e-10*(1.+std::abs(next));
   if(std::abs(next-z)<=tol||(hasPrevious&&std::abs(next-previous)<=tol)){
    z=next;out.iterations=n+1;out.converged=true;out.basin=phaseBin(z);break;
   }
  }
  previous=z;hasPrevious=true;z=next;out.iterations=n+1;
 }
 out.final_z=z;return out;
}
inline Result evaluate(int mode,C pixel,C selected,bool julia,double strength,double aux,int iterations,double bailout){
 return evaluatePrepared(pixel,prepare(mode,selected,julia,strength,aux),iterations,bailout);
}
} // namespace clown_a
