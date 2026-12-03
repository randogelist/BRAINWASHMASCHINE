#pragma once
// Finite-mode heat/Gram/correlation-derived synthetic torus transport maps.
// FTLE-style colors below measure one chosen tangent direction for finite N;
// they are not a proof of chaos, fractality, or an NSE fluid trajectory.
#include "torus_cross_ten.hpp"
#include <array>
#include <algorithm>
#include <cmath>

namespace id20_b {
using C=twenty_common::C;
using Result=twenty_common::Result;
using torus_cross_ten::Spectrum;
constexpr int modes=torus_cross_ten::modes;
constexpr double pi=torus_cross_ten::pi;
constexpr double q=torus_cross_ten::q;
inline constexpr a48_common::Spec specs[10]={
 {"Heat Cocycle Cross", "H_gamma D_t; V_delta Q_t", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time t",.1,2.5,.5,0.,0.,1},
 {"Heat Cocycle Commutator", "H_gamma D_t V_delta Q_t H_-gamma D_t V_-delta Q_t", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time t",.1,2.5,.5,0.,0.,1},
 {"Heat Cocycle Harmonic", "H_gamma D_t; V_delta Q_t(2x+1/8)", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time t",.1,2.5,.5,0.,0.,1},
 {"Orthogonal Heat Cross", "H_gamma D_t; V_delta G_t", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time t",.1,2.5,.5,0.,0.,1},
 {"Orthogonal Heat Commutator", "H_gamma D_t V_delta G_t H_-gamma D_t V_-delta G_t", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time t",.1,2.5,.5,0.,0.,1},
 {"Orthogonal Heat Diagonal", "(1,-1)D_t(x+y); (-1,-1)G_t(X-Y)", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time t",.1,2.5,.5,0.,0.,1},
 {"Parabolic Correlation Cross", "H_gamma P_t; V_delta P_t", .5,.5,1.2,.15,100,false,false,true,true,false,"Heat time t",.1,2.5,.5,0.,0.,1},
 {"Parabolic Mixed Heat", "H_gamma D_t; V_delta P_t", .5,.5,1.2,.7,100,false,false,true,true,false,"Heat time t",.1,2.5,.5,0.,0.,1},
 {"Parabolic Correlation Commutator", "H_gamma P_t V_delta P_t H_-gamma P_t V_-delta P_t", .5,.5,1.2,.15,100,false,false,true,true,false,"Heat time t",.1,2.5,.5,0.,0.,1},
 {"Parabolic Correlation Harmonic", "H_gamma P_t; V_delta P_t(2x+1/8)", .5,.5,1.2,.15,100,false,false,true,true,false,"Heat time t",.1,2.5,.5,0.,0.,1}
};

struct Prepared {
 int candidate=-1;
 double gamma=0.,delta=0.,aux=0.;
 Spectrum first{},second{};
 // P_t(u) = sum weight_k sin(pi*k*u)^2; weights sum to two.
 std::array<double,modes> pweight{};
 double gram_beta=0., gram_scale=0.;
 bool valid=false;
};

inline Prepared prepare(int candidate,double gamma,double delta,double aux) {
 Prepared p;p.candidate=candidate;p.gamma=gamma;p.delta=delta;p.aux=aux;
 if(candidate<0||candidate>=10||!std::isfinite(gamma)||!std::isfinite(delta)||
    !std::isfinite(aux)||aux<.1||aux>2.5)return p;
 p.first=torus_cross_ten::spectrum(aux);
 long double energy=0.;
 for(double b:p.first.a)energy+=static_cast<long double>(b)*b;
 if(!(energy>1e-300L)||!std::isfinite(energy))return p;
 for(int j=0;j<modes;++j){const long double b=p.first.a[std::size_t(j)];p.pweight[std::size_t(j)]=double(2*b*b/energy);}
 if(candidate<=2) {
  // Q_t=2D_t-D_2t: direct positive coefficients avoid subtracting saturated sums.
  double qk=1.;
  for(int k=1;k<=modes;++k){qk*=q;const double k2=double(k)*k,u=-std::expm1(-aux*k2),w=qk*u*u/k2;
   const auto i=std::size_t(k-1);p.second.a[i]=w;p.second.d[i]=-2*pi*k*w;p.second.d2[i]=-4*pi*pi*k2*w;}
 } else if(candidate<=5) {
  // D_(t+1)-D_t evaluated as one small band, rather than subtraction of
  // nearly equal saturated modes; orthogonal projection uses long double.
  std::array<long double,modes> band{};long double qk=1.,cross=0.;
  for(int k=1;k<=modes;++k){qk*=static_cast<long double>(q);const long double k2=static_cast<long double>(k)*k;
   const auto i=std::size_t(k-1);band[i]=qk*std::exp(-static_cast<long double>(aux)*k2)*(-std::expm1(-k2))/k2;
   cross+=static_cast<long double>(p.first.a[i])*band[i];}
  const long double beta=cross/energy;std::array<long double,modes> residual{};long double norm2=0.;
  for(int j=0;j<modes;++j){const auto i=std::size_t(j);residual[i]=band[i]-beta*static_cast<long double>(p.first.a[i]);norm2+=residual[i]*residual[i];}
  if(!(norm2>0.)||!std::isfinite(norm2))return p;
  const long double scale=std::sqrt(energy/norm2);
  if(!std::isfinite(scale)||scale>1e100L)return p;
  p.gram_beta=double(beta);p.gram_scale=double(scale);
  for(int k=1;k<=modes;++k){const auto i=std::size_t(k-1);const double w=double(scale*residual[i]);
   if(!std::isfinite(w))return p;
   p.second.a[i]=w;p.second.d[i]=-2*pi*k*w;p.second.d2[i]=-4*pi*pi*double(k)*k*w;}
 }
 p.valid=true;return p;
}

// Direct sin^2 evaluation preserves P_t(0)=P'_t(0)=0 and avoids cancellation
// of 1-cos(theta) near the parabolic fixed point.
inline void parabolic(const Prepared& p,double x,double& value,double& deriv) {
 const double angle=pi*torus_cross_ten::wrap(x),s=std::sin(angle),c=std::cos(angle);
 double sk=s,ck=c;value=deriv=0.;
 for(int j=0;j<modes;++j){const auto i=std::size_t(j);const double w=p.pweight[i];
  value+=w*sk*sk;deriv+=w*(2*pi*double(j+1))*sk*ck;
  const double sn=sk*c+ck*s;ck=ck*c-sk*s;sk=sn;}
}

inline bool step(const Prepared& p,double& x,double& y,double& vx,double& vy) {
 if(!p.valid||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(vx)||!std::isfinite(vy))return false;
 const bool firstP=p.candidate>=6&&p.candidate!=7,secondP=p.candidate>=6;
 const auto get=[&](bool useP,const Spectrum& s,double u,double& value,double& deriv) {
   if(useP)parabolic(p,u,value,deriv);else {double ignored=0.;torus_cross_ten::series(s,u,value,deriv,ignored);}
 };
 const auto H=[&](double scale){double v=0.,d=0.;get(firstP,p.first,y,v,d);x=torus_cross_ten::wrap(x+scale*v);vx+=scale*d*vy;};
 const auto V=[&](double scale){double v=0.,d=0.;get(secondP,p.second,x,v,d);y=torus_cross_ten::wrap(y+scale*v);vy+=scale*d*vx;};
 switch(p.candidate){
 case 0:case 3:case 6:case 7:H(p.gamma);V(p.delta);break;
 case 1:case 4:case 8:V(-p.delta);H(-p.gamma);V(p.delta);H(p.gamma);break;
 case 2:case 9:{H(p.gamma);double v=0.,d=0.;get(secondP,p.second,2*x+.125,v,d);y=torus_cross_ten::wrap(y+p.delta*v);vy+=2*p.delta*d*vx;break;}
 case 5:{double v=0.,d=0.;get(false,p.first,x+y,v,d);const double t=p.gamma*d*(vx+vy);
  x=torus_cross_ten::wrap(x+p.gamma*v);y=torus_cross_ten::wrap(y-p.gamma*v);vx+=t;vy-=t;
  get(false,p.second,x-y,v,d);const double u=p.delta*d*(vx-vy);
  x=torus_cross_ten::wrap(x-p.delta*v);y=torus_cross_ten::wrap(y-p.delta*v);vx-=u;vy-=u;break;}
 default:return false;
 }
 return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(vx)&&std::isfinite(vy);
}

inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations) {
 Result out;out.final_z=pixel;
 if(!p.valid||!twenty_common::finite(pixel)){out.cutoff=true;return out;}
 double x=torus_cross_ten::wrap(pixel.real()),y=torus_cross_ten::wrap(pixel.imag());
 double vx=1.,vy=0.,sum=0.;const int count=twenty_common::limit(iterations);
 for(int n=0;n<count;++n){
  if(!step(p,x,y,vx,vy)){out.cutoff=true;out.iterations=n;break;}
  const double norm=std::hypot(vx,vy);
  if(!(norm>0.)||!std::isfinite(norm)){out.cutoff=true;out.iterations=n;break;}
  sum+=std::log(norm);vx/=norm;vy/=norm;if(!std::isfinite(sum)){out.cutoff=true;out.iterations=n;break;}out.iterations=n+1;
 }
 out.final_z=C(x,y);if(out.cutoff)return out;
 const double rate=sum/double(count);
 // Candidate-specific contrast is optical only, not a change of dynamics.
 constexpr double scale[10]={3.,3.,3.,3.,.8,.5,.8,1.2,.5,.5};
 const double factor=scale[p.candidate];
 out.field=true;out.value=.5+.5*std::tanh(factor*rate);return out;
}
inline Result evaluate(int candidate,C pixel,double gamma,double delta,double aux,int iterations) {
 return evaluatePrepared(pixel,prepare(candidate,gamma,delta,aux),iterations);
}
} // namespace id20_b
