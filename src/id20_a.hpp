#pragma once
// Exploratory finite-time diagnostics of the equal-kick periodic shear.
// These are not proofs of periodicity, nonlinear stability or fractality.
#include "torus_cross_ten.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace id20_a {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline constexpr a48_common::Spec specs[10]={
 {"Identity Return-3", "min_n distance(F^(n+3)p,F^n p); gamma=gamma_3(k)+detune", .5,.5,1.2,0.,100,false,false,true,true,false,"Heat time kappa",.1,2.5,.5,0.,0.,1},
 {"Identity Return-4", "min_n distance(F^(n+4)p,F^n p); gamma=gamma_4(k)+detune", .5,.5,1.2,0.,100,false,false,true,true,false,"Heat time kappa",.1,2.5,.5,0.,0.,1},
 {"Identity Return-5", "min_n distance(F^(n+5)p,F^n p); gamma=gamma_5(k)+detune", .5,.5,1.2,0.,100,false,false,true,true,false,"Heat time kappa",.1,2.5,.5,0.,0.,1},
 {"Identity Return-6", "min_n distance(F^(n+6)p,F^n p); gamma=gamma_6(k)+detune", .5,.5,1.2,0.,100,false,false,true,true,false,"Heat time kappa",.1,2.5,.5,0.,0.,1},
 {"Identity Return-2 Nonfixed", "min_n distance(F^(n+2)p,F^n p), d(Fp,p)>eps", .5,.5,1.2,2.14,100,false,false,true,true,false,"Heat time kappa",.1,2.5,.5,0.,0.,1},
 {"Identity Period-2 Residual", "orbit min dist_Z(f(y)+f(y-f(y)))", .5,.5,1.2,2.14,100,false,false,true,true,false,"Heat time kappa",.1,2.5,.5,0.,0.,1},
 {"Identity Period-2 Degeneracy", "orbit min hypot(dist_Z h, h'/(1+|h'|))", .5,.5,1.2,2.14,100,false,false,true,true,false,"Heat time kappa",.1,2.5,.5,0.,0.,1},
 {"Identity Period-2 Trace Factor", "orbit min hypot(dist_Z h, P/(1+|P|)); P=(a+c)^2-a^2 c^2", .5,.5,1.2,2.14,100,false,false,true,true,false,"Heat time kappa",.1,2.5,.5,0.,0.,1},
 {"Identity Reversing-Line Trap", "orbit min dist(x+y,Z)/sqrt(2)", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time kappa",.1,2.5,.5,0.,0.,1},
 {"Identity Stretch Gap", "[log sigma_max(DF^N)-log ||DF^N e1||]/N", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time kappa",.1,2.5,.5,0.,0.,1}
};
struct Prepared {int candidate=-1; double gamma=0.,gain=1.,kappa=0.; torus_cross_ten::Spectrum spectrum{}; bool valid=false;};
inline Prepared prepare(int candidate,double gamma,double detail,double aux) {
  Prepared p;p.candidate=candidate;p.gamma=gamma;p.kappa=aux;
  if(candidate<0||candidate>=10||!std::isfinite(gamma)||!std::isfinite(detail)||!std::isfinite(aux)||aux<.1||aux>2.5)return p;
  p.gain=std::exp2(std::clamp(detail,-2.,2.));p.spectrum=torus_cross_ten::spectrum(aux);
  if(candidate<4){
    // Locate the positive half-period zero of D_k by bracketed bisection.
    // The resulting gamma_m is the *linear* resonance at the mixed fixed point.
    auto eval=[&](double x,double& value,double& slope){double unused=0.;torus_cross_ten::series(p.spectrum,x,value,slope,unused);};
    double lo=0.,hi=.5,lv=0.,hv=0.,slope=0.;eval(lo,lv,slope);eval(hi,hv,slope);
    if(!(lv>0.)||!(hv<0.)||!std::isfinite(lv)||!std::isfinite(hv))return p;
    for(int n=0;n<60;++n){const double mid=.5*(lo+hi);double v=0.;eval(mid,v,slope);if(!std::isfinite(v))return p;if(v>0.)lo=mid;else hi=mid;}
    double v=0.;eval(.5*(lo+hi),v,slope);
    if(!std::isfinite(slope)||std::abs(slope)<1e-14)return p;
    p.gamma=2.*std::sin(torus_cross_ten::pi/double(candidate+3))/std::abs(slope)+gamma;
    if(!std::isfinite(p.gamma))return p;
  }
  p.valid=true;return p;
}
inline bool uses_delta(int i){return i>=0&&i<10;} // delta is optical detail gain, never a kick.
inline void sample(const Prepared& p,double y,double& f,double& df) {
  double v=0.,d=0.,unused=0.;torus_cross_ten::series(p.spectrum,y,v,d,unused);
  f=p.gamma*v;df=p.gamma*d;
}
inline double wrap(double x){return torus_cross_ten::wrap(x);}
inline double torus_distance(double x,double y,double xx,double yy){return std::hypot(std::remainder(x-xx,1.),std::remainder(y-yy,1.));}
// One common F=V_f o H_f step and its exact tangent matrix.
inline bool advance(const Prepared& p,double& x,double& y,double& a,double& b){
  double f=0.;sample(p,y,f,a);x=wrap(x+f);sample(p,x,f,b);y=wrap(y+f);
  return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(a)&&std::isfinite(b);
}
// h=f(y)+f(y-f(y)); P=h'*(a+c+ac) is a trace factor only on h in Z.
inline void twoData(const Prepared& p,double y,double& h,double& hp,double& factor){
  double f=0.,a=0.,fw=0.,c=0.;sample(p,y,f,a);sample(p,y-f,fw,c);
  h=f+fw;hp=a+c-a*c;factor=hp*(a+c+a*c);
}
inline double fieldMap(double metric,double gain,double scale){return std::clamp(-std::expm1(-gain*scale*std::max(0.,metric)),0.,1.);}
inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations){
  Result out;out.final_z=pixel;
  if(!p.valid||!twenty_common::finite(pixel)){out.cutoff=true;return out;}
  const int count=twenty_common::limit(iterations), id=p.candidate;
  double x=wrap(pixel.real()),y=wrap(pixel.imag()),best=std::numeric_limits<double>::infinity();
  if(id<=4){
    const int lag=id==4?2:id+3;
    std::array<C,8> ring{};ring[0]=C(x,y);
    for(int n=1;n<count+lag;++n){
      double a=0.,b=0.;if(!advance(p,x,y,a,b)){out.cutoff=true;break;}
      const C now(x,y);
      if(n>=lag){
        const int start=n-lag; const C old=ring[std::size_t(start%8)];
        const C next=ring[std::size_t((start+1)%8)];
        const double one=torus_distance(old.real(),old.imag(),next.real(),next.imag());
        if(id!=4||one>1e-5)best=std::min(best,torus_distance(x,y,old.real(),old.imag()));
      }
      ring[std::size_t(n%8)]=now;out.iterations=std::min(n,count);
    }
    if(!std::isfinite(best))best=.5*std::sqrt(2.);
    if(!out.cutoff){out.field=true;out.value=fieldMap(best,p.gain,10.);}
  } else if(id<=8){
    for(int n=0;n<count;++n){
      double metric=0.;
      if(id==8)metric=std::abs(std::remainder(x+y,1.))/std::sqrt(2.);
      else {
        double h=0.,hp=0.,factor=0.;twoData(p,y,h,hp,factor);
        const double residual=std::abs(std::remainder(h,1.));
        if(id==5)metric=residual;
        else if(id==6)metric=std::hypot(residual,hp/(1.+std::abs(hp)));
        else metric=std::hypot(residual,factor/(1.+std::abs(factor)));
      }
      best=std::min(best,metric);double a=0.,b=0.;
      if(!advance(p,x,y,a,b)){out.cutoff=true;break;}out.iterations=n+1;
    }
    // Raw orbit-minimum period-two residuals can be much smaller than the
    // other distances. Increase optical sensitivity only; the map is unchanged.
    if(!out.cutoff){out.field=true;out.value=fieldMap(best,p.gain,id==5?5120.:(id==8?20.:10.));}
  } else {
    // The scalar matrix normalization cancels in the ratio sigma_max / ||M e1||.
    double m00=1.,m01=0.,m10=0.,m11=1.;
    for(int n=0;n<count;++n){
      double a=0.,b=0.;if(!advance(p,x,y,a,b)){out.cutoff=true;break;}
      const double v00=m00+a*m10,v01=m01+a*m11;
      const double v10=b*m00+(1.+a*b)*m10,v11=b*m01+(1.+a*b)*m11;
      const double scale=std::max({std::abs(v00),std::abs(v01),std::abs(v10),std::abs(v11)});
      if(!std::isfinite(scale)||scale<=0.){out.cutoff=true;break;}
      m00=v00/scale;m01=v01/scale;m10=v10/scale;m11=v11/scale;out.iterations=n+1;
    }
    if(!out.cutoff){
      const double A=m00*m00+m10*m10,B=m00*m01+m10*m11,Cc=m01*m01+m11*m11;
      const double top=.5*(A+Cc+std::hypot(A-Cc,2.*B));
      if(!(A>1e-300)||!(top>0.)||!std::isfinite(top)){out.cutoff=true;}
      else {const double gap=std::max(0.,.5*std::log(top/A)/double(count));out.field=true;out.value=fieldMap(gap,p.gain,40.);}
    }
  }
  out.final_z=C(x,y);return out;
}
inline Result evaluate(int candidate,C pixel,double gamma,double detail,double aux,int iterations){
  return evaluatePrepared(pixel,prepare(candidate,gamma,detail,aux),iterations);
}
} // namespace id20_a
