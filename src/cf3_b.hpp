#pragma once
// Finite q-clock, six factors. Proposed maps are numerical complex iterations.
// The two-clock quotient retains f_N(z), f_N(q^2 z) poles under cancellation;
// the shifted shell depends only on the original f_N(q z) domain.
#include "cf2_a.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace cf3_b {
using C=twenty_common::C;using Result=twenty_common::Result;
inline constexpr int count=10;
inline constexpr a48_common::Spec specs[count]={
 {"CF3 Third Q Shell","c+s Pi_3(z)",0.,0.,4.,1.2,128,true,true,true,true,false,"Shell ratio q",.2,.8,.5,-.4,.3,1},
 {"CF3 Q Shell Rational Gate","c+s Pi_3(z)/(1+Pi_2(z))",0.,0.,4.,1.4,128,true,true,true,true,false,"Shell ratio q",.2,.8,.5,-.4,.3,1},
 {"CF3 Q Shell Gram Difference","c+s(Pi_1(z)^2-Pi_0(z)Pi_2(z))",0.,0.,4.,1.2,128,true,true,true,true,false,"Shell ratio q",.2,.8,.5,-.4,.3,1},
 {"CF3 First Third Shell Product","c+s Pi_1(z)Pi_3(z)",0.,0.,4.,1.2,128,true,true,true,true,false,"Shell ratio q",.2,.8,.5,-.4,.3,1},
 {"CF3 Shifted Q Shell","c+s z^2 f_N(qz)",0.,0.,4.,1.,128,true,true,true,true,false,"Shell ratio q",.2,.8,.5,-.4,.3,1},
 {"CF3 First Q Shell Newton","z-s(Pi_1(z)-c)/Pi_1'(z)",0.,0.,4.,1.,128,true,true,true,true,false,"Shell ratio q",.2,.8,.5,.1,.1,1},
 {"CF3 Third Q Shell Newton","z-s(Pi_3(z)-c)/Pi_3'(z)",0.,0.,4.,1.,128,true,true,true,true,false,"Shell ratio q",.2,.8,.5,.1,.1,1},
 {"CF3 Two Clock Difference","c+s(f_N(q^2 z)/f_N(z)-1)/z",0.,0.,4.,-2.,128,true,true,true,true,false,"Shell ratio q",.2,.8,.75,-.3,-.5,1},
 {"CF3 Coupled Shell Gate","c+s Pi_2(z)Pi_3(z)/(1+Pi_1(z)^2)",0.,0.,4.,-2.,128,true,true,true,true,false,"Shell ratio q",.2,.8,.5,-1.,.7,1},
 {"CF3 Opposed Shell Product","c+s Pi_1(z)Pi_1(-z)",0.,0.,4.,.5,128,true,true,true,true,false,"Shell ratio q",.2,.8,.3,-.3,.3,0}
};
struct Prepared{int mode=-1;C selected=0.;bool julia=true,valid=false;double strength=0.,aux=0.,a1=0.,a2=0.,a3=0.,q6=0.,q7=0.,q13=0.;};
inline bool finite(C z){return twenty_common::finite(z);}
inline Prepared prepare(int mode,C selected,bool julia,double strength,double aux){
 Prepared p;p.mode=mode;p.selected=selected;p.julia=julia;p.strength=strength;p.aux=aux;
 if(mode<0||mode>=count||!finite(selected)||!std::isfinite(strength)||strength < -2.||strength>2.||!std::isfinite(aux)||aux<.2||aux>.8)return p;
 p.a1=1./(1.-aux);p.a2=p.a1*aux/(1.-aux*aux);p.a3=p.a2*aux*aux/(1.-aux*aux*aux);
 p.q6=std::pow(aux,6);p.q7=p.q6*aux;p.q13=p.q6*p.q7;p.valid=true;return p;
}
enum class Status{ok,pole,cutoff};
inline Status clock(C z,double q,C& f,C& logder){
 const auto r=cf2_a::clock(z,q,f,logder);return r==cf2_a::Step::ok?Status::ok:r==cf2_a::Step::pole?Status::pole:Status::cutoff;
}
inline Status div(C n,C d,C& v){if(!finite(n)||!finite(d))return Status::cutoff;if(std::abs(d)<1e-12)return Status::pole;v=n/d;return finite(v)?Status::ok:Status::cutoff;}
inline Status step(const Prepared& p,C z,C c,C& next,bool& root){
 root=false;if(!p.valid||!finite(z)||!finite(c))return Status::cutoff;
 // This mode depends only on f_N(q z): do not exclude poles of f_N(z)
 // which are regular points of the stated map.
 if(p.mode==4){C f,l;const auto st=clock(p.aux*z,p.aux,f,l);if(st!=Status::ok)return st;next=c+p.strength*z*z*f;return finite(next)?Status::ok:Status::cutoff;}
 C f,l;auto st=clock(z,p.aux,f,l);if(st!=Status::ok)return st;
 const C a=p.a1*z*f,b=p.a2*z*z*f,d=p.a3*z*z*z*f;
 C v=0.,res=0.,der=0.;
 switch(p.mode){
 case 0:v=d;break;
 case 1:st=div(d,1.+b,v);break;
 case 2:v=a*a-f*b;break;
 case 3:v=a*d;break;
 case 5:res=a-c;der=p.a1*f*(1.+z*l);break;
 case 6:res=d-c;der=p.a3*f*(3.*z*z+z*z*z*l);break;
 case 7:{
   C qf,ql;st=clock(p.aux*p.aux*z,p.aux,qf,ql);if(st!=Status::ok)break;
   // Removable z=0: telescoping gives [(1+q-q6-q7)+(q-q13)z]/[(1+q6z)(1+q7z)].
   st=div((1.+p.aux-p.q6-p.q7)+(p.aux-p.q13)*z,(1.+p.q6*z)*(1.+p.q7*z),v);break;
 }
 case 8:st=div(b*d,1.+a*a,v);break;
 case 9:{C other,ol;st=clock(-z,p.aux,other,ol);if(st==Status::ok)v=a*(-p.a1*z*other);break;}
 default:return Status::cutoff;
 }
 if(st!=Status::ok)return st;
 if(p.mode==5||p.mode==6){
  if(!finite(res)||!finite(der))return Status::cutoff;
  if(std::abs(der)<1e-12)return Status::pole;
  C correction=res/der;if(!finite(correction))return Status::cutoff;
  if(std::abs(res)<1e-10*(1.+std::abs(c))&&std::abs(correction)<1e-9*(1.+std::abs(z))){root=true;next=z;return Status::ok;}
  next=z-p.strength*correction;
 }else next=c+p.strength*v;
 return finite(next)?Status::ok:Status::cutoff;
}
inline int phaseBin(C z){constexpr double pi=3.14159265358979323846;return std::clamp(int(std::floor(16.*(std::arg(z)+pi)/(2.*pi))),0,15);}
inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations,double bailout){
 Result out;C z=p.julia?pixel:C(.37,.19),c=p.julia?p.selected:pixel;out.final_z=z;
 if(!p.valid||!finite(pixel)||!finite(c)||!std::isfinite(bailout)){out.cutoff=true;return out;}
 const int budget=twenty_common::limit(iterations);const double cap=twenty_common::cutoff(bailout);C prev=0.;bool have=false;
 for(int n=0;n<budget;++n){out.iterations=n;if(!finite(z)){out.cutoff=true;break;}if(std::abs(z)>cap){out.escaped=true;break;}out.trap=std::min(out.trap,std::abs(z));
  C next;bool root=false;const auto status=step(p,z,c,next,root);if(status!=Status::ok){out.pole=status==Status::pole;out.cutoff=status==Status::cutoff;break;}
  if(root){out.converged=true;out.basin=phaseBin(z);break;}
  if(std::abs(next)>cap){z=next;out.escaped=true;out.iterations=n+1;break;}
  if(p.mode!=5&&p.mode!=6&&n>=4&&(std::abs(next-z)<=1e-9*(1.+std::abs(next))||(have&&std::abs(next-prev)<=1e-9*(1.+std::abs(next))))){z=next;out.converged=true;out.basin=phaseBin(z);out.iterations=n+1;break;}
  prev=z;have=true;z=next;out.iterations=n+1;
 }out.final_z=z;return out;
}
inline Result evaluate(int mode,C pixel,C selected,bool julia,double strength,double aux,int iterations,double bailout){return evaluatePrepared(pixel,prepare(mode,selected,julia,strength,aux),iterations,bailout);}
}
