#pragma once
// CF3 spectral/moment candidates: finite complex maps derived from the
// three-mode heat Laplace sum. No NSE trajectory or fractality assertion.
#include "a48_spec.hpp"
#include "twenty_common.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>

namespace cf3_c {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline constexpr int count=10;
// m_k(z)=sum_{lambda=1,4,9} lambda^k exp(-t lambda z).
// d/dz m_k=-t m_{k+1}. All t are genuine scene controls.
inline constexpr a48_common::Spec specs[count]={
 {"CF3 Heat Spectrum Sum","c+s m0(z)",.6,0.,1.4,.65,128,true,true,true,true,false,"Heat clock t",.1,2.,.7,-.2,.3,1},
 {"CF3 Spectral Mean","c+s m1/m0",.4,0.,1.8,-.7,128,true,true,true,true,false,"Heat clock t",.1,2.,.7,1.,1.5,1},
 {"CF3 Spectral Covariance","c+s(m0 m3-m1 m2)/m0^2",.7,0.,1.3,.06,128,true,true,true,true,false,"Heat clock t",.1,2.,.7,-.2,.35,1},
 {"CF3 Higher Gram Defect","c+s(m0 m4-m2^2)",.8,0.,1.,.02,128,true,true,true,true,false,"Heat clock t",.1,2.,.7,-.15,.2,1},
 {"CF3 Weighted Spectral Variance","c+s(m1 m3-m2^2)/m1^2",.5,0.,1.6,.8,128,true,true,true,true,false,"Heat clock t",.1,2.,.7,-.3,.4,1},
 {"CF3 Heat Spectrum Newton","z-s(m0-c)/(-t m1)",.5,0.,2.2,1.,144,true,true,true,true,false,"Heat clock t",.1,2.,.7,1.,.2,1},
 {"CF3 Spectral Mean Newton","z-s(m1/m0-c)/[t(m1^2-m0 m2)/m0^2]",.5,0.,2.2,1.,144,true,true,true,true,false,"Heat clock t",.1,2.,.7,3.,.2,1},
 {"CF3 Heat Spectrum Halley","z-s 2(m0-c)(-t m1)/[2(t m1)^2-(m0-c)t^2m2]",.5,0.,2.2,1.,144,true,true,true,true,false,"Heat clock t",.1,2.,.7,1.,.2,1},
 {"CF3 Hankel Triple","c+s det[m_(i+j)]/14400=c+s exp(-14t z)",.7,0.,1.4,.8,128,true,true,true,true,false,"Heat clock t",.1,2.,.7,-.3,.3,1},
 {"CF3 Heat Time Cross","c+s[m0(z)m0(2z)-m0(3z)]",.7,0.,1.4,.4,128,true,true,true,true,false,"Heat clock t",.1,2.,.7,-.2,.3,1}
};
struct Prepared {int mode=-1;C selected=0.;bool julia=true,valid=false;double strength=0.,aux=1.;};
inline bool finite(C z){return twenty_common::finite(z);}
inline Prepared prepare(int mode,C selected,bool julia,double strength,double aux){
 Prepared p;p.mode=mode;p.selected=selected;p.julia=julia;p.strength=strength;p.aux=aux;
 if(mode<0||mode>=count||!finite(selected)||!std::isfinite(strength)||!std::isfinite(aux)||strength< -2.||strength>2.||aux<.1||aux>2.)return p;
 p.valid=true;return p;
}
enum class Status{ok,pole,cutoff};
inline Status ratio(C n,C d,C& out){
 if(!finite(n)||!finite(d))return Status::cutoff;
 if(std::abs(d)<1e-12)return Status::pole;
 out=n/d;return finite(out)?Status::ok:Status::cutoff;
}
inline int phaseBin(C z){constexpr double pi=3.14159265358979323846;return std::clamp(int(std::floor(16.*(std::arg(z)+pi)/(2.*pi))),0,15);}
// Pair formulas preserve exact Gram identities without subtracting nearly equal
// leading moments: m_a m_b-m_c m_d where b-a=d-c etc.
inline Status step(const Prepared& p,C z,C c,C& next,C& residual,C& derivative){
 if(!p.valid||!finite(z)||!finite(c))return Status::cutoff;
 const std::array<double,3> l{{1.,4.,9.}};std::array<C,3> e;std::array<C,5> m{};
 // Bind only the moments this mode uses. Gram pair sums use e directly.
 const int maxMoment=p.mode==1||p.mode==4||p.mode==5 ? 1 :
   p.mode==6||p.mode==7 ? 2 : 0;
 for(std::size_t j=0;j<3;++j){
  C arg=-p.aux*l[j]*z;if(!finite(arg)||arg.real()>700.)return Status::cutoff;
  e[j]=std::exp(arg);double power=1.;for(int k=0;k<=maxMoment;++k){m[k]+=power*e[j];power*=l[j];}
 }
 for(C v:m)if(!finite(v))return Status::cutoff;
 C g13=0.,g24=0.,g03=0.;
 if(p.mode>=2&&p.mode<=4)for(std::size_t i=0;i<3;++i)for(std::size_t j=i+1;j<3;++j){
  const double d=l[i]-l[j],d2=d*d;
  if(p.mode==4)g13+=l[i]*l[j]*d2*e[i]*e[j];
  else if(p.mode==3)g24+=(l[i]*l[i]-l[j]*l[j])*(l[i]*l[i]-l[j]*l[j])*e[i]*e[j];
  else g03+=(l[i]+l[j])*d2*e[i]*e[j];
 }
 C f=0.,fprime=0.,fsecond=0.,v=0.;residual=0.;derivative=0.;Status st=Status::ok;
 switch(p.mode){
 case 0:v=m[0];break;
 case 1:st=ratio(m[1],m[0],v);break;
 case 2:st=ratio(g03,m[0]*m[0],v);break;
 case 3:v=g24;break;
 case 4:st=ratio(g13,m[1]*m[1],v);break;
 case 5:f=m[0];fprime=-p.aux*m[1];break;
 case 6:
  st=ratio(m[1],m[0],f);if(st!=Status::ok)break;
  st=ratio(p.aux*(m[1]*m[1]-m[0]*m[2]),m[0]*m[0],fprime);break;
 case 7:f=m[0];fprime=-p.aux*m[1];fsecond=p.aux*p.aux*m[2];break;
 case 8:v=e[0]*e[1]*e[2];break;
 case 9:{C a=0.,b=0.;for(C x:e){a+=x*x;b+=x*x*x;}v=m[0]*a-b;break;}
 default:return Status::cutoff;
 }
 if(st!=Status::ok)return st;
 if(p.mode==5||p.mode==6||p.mode==7){
  residual=f-c;derivative=fprime;
  if(!finite(residual)||!finite(fprime)||!finite(fsecond))return Status::cutoff;
  C correction;
  if(p.mode==7){
   const C denominator=2.*fprime*fprime-residual*fsecond;
   st=ratio(2.*residual*fprime,denominator,correction);
  }else st=ratio(residual,fprime,correction);
  if(st!=Status::ok)return st;
  next=z-p.strength*correction;
 }else next=c+p.strength*v;
 return finite(next)?Status::ok:Status::cutoff;
}
inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations,double bailout){
 Result out;C z=p.julia?pixel:C(.37,.19),c=p.julia?p.selected:pixel;out.final_z=z;
 if(!p.valid||!finite(pixel)||!finite(c)||!std::isfinite(bailout)){out.cutoff=true;return out;}
 const bool root=p.mode==5||p.mode==6||p.mode==7;const int countIterations=twenty_common::limit(iterations);const double cap=twenty_common::cutoff(bailout);
 C previous=0.;bool hasPrevious=false;
 for(int n=0;n<countIterations;++n){
  out.iterations=n;if(!finite(z)){out.cutoff=true;break;}if(std::abs(z)>cap){out.escaped=true;break;}
  out.trap=std::min(out.trap,std::abs(z));C next=0.,f=0.,df=0.;const Status st=step(p,z,c,next,f,df);
  if(st!=Status::ok){out.pole=st==Status::pole;out.cutoff=st==Status::cutoff;break;}
  if(root){const bool small=std::abs(f)<=1e-10*(1.+std::abs(c));
    const bool rootCorrection=small&&std::abs(df)>=1e-12&&std::abs(f/df)<=1e-9*(1.+std::abs(z));
    if(small&&rootCorrection&&std::abs(next-z)<=1e-9*(1.+std::abs(z))){out.converged=true;out.basin=phaseBin(z);break;}}
  if(std::abs(next)>cap){z=next;out.escaped=true;out.iterations=n+1;break;}
  if(!root&&n>=5){const double tol=1e-9*(1.+std::abs(next));
   if(std::abs(next-z)<=tol||(hasPrevious&&std::abs(next-previous)<=tol)){z=next;out.iterations=n+1;out.converged=true;out.basin=phaseBin(z);break;}}
  previous=z;hasPrevious=true;z=next;out.iterations=n+1;
 }
 out.final_z=z;return out;
}
inline Result evaluate(int mode,C pixel,C selected,bool julia,double strength,double aux,int iterations,double bailout){return evaluatePrepared(pixel,prepare(mode,selected,julia,strength,aux),iterations,bailout);}
}
