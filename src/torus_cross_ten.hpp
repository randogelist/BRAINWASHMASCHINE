#pragma once
// Ten synthetic area-preserving torus maps built from a finite Fourier shear.
// The output is directional finite-time tangent growth, not an NSE solution.
#include "twenty_common.hpp"
#include "a48_spec.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace torus_cross_ten {
using C=twenty_common::C;
using Result=twenty_common::Result;
constexpr int modes=16;
constexpr double pi=3.141592653589793238462643383279502884;
constexpr double q=0.367879441171442321595523770161460867;
inline constexpr a48_common::Spec specs[10]={
 {"Cross Odd-Even", "H_gamma D_odd; V_delta D_even", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time kappa",.05,2.5,.5,0.,0.,1},
 {"Cross Viscous Band", "H_gamma D_k; V_delta (D_(k+1)-D_k)", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time kappa",.05,2.5,.5,0.,0.,1},
 {"Cross Shear Gradient", "H_gamma D_k; V_delta D'_k/(2 pi)", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time kappa",.05,2.5,.5,0.,0.,1},
 {"Cross Double Harmonic", "H_gamma D_.5; V_delta D_1(2x+phase)", .5,.5,1.2,1.5,100,false,false,true,true,false,"Phase (cycles)",0.,1.,.13,0.,0.,1},
 {"Cross Drift", "x'=x+Omega+gamma D_.5(y); y'=y+delta D_.5(x')", .5,.5,1.2,1.5,100,false,false,true,true,false,"Drift Omega",-.5,.5,.11,0.,0.,1},
 {"Cross Commutator", "H_gamma V_delta H_-gamma V_-delta", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time kappa",.05,2.5,.5,0.,0.,1},
 {"Cross Diagonal Currents", "(1,-1)D_k(x+y); (-1,-1)D_(k+.5)(X-Y)", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time kappa",.05,2.5,.5,0.,0.,1},
 {"Cross Cat Shear", "V_delta D_(k+.5) A H_gamma D_k; A=[2 1;1 1]", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time kappa",.05,2.5,.5,0.,0.,1},
 {"Cross Six-Step Resonance", "V_delta D_(k+.5) A6 H_gamma D_k; A6=[1 1;-1 0]", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time kappa",.05,2.5,.5,0.,0.,1},
 {"Cross Phase Driven", "x+=gamma D_.5(y+theta); y+=delta D_1(x-theta); theta+=omega", .5,.5,1.2,1.5,100,false,false,true,true,false,"Phase speed omega",0.,1.,.125,0.,0.,1}
};

struct Spectrum { std::array<double,modes> a{}, d{}, d2{}; };
struct Prepared { int candidate=-1; double gamma=0.,delta=0.,aux=0.; Spectrum first{},second{}; bool valid=false; };
inline double wrap(double x) {return x-std::floor(x);}
inline Spectrum spectrum(double kappa) {
  Spectrum s;double qk=1.;
  for(int j=1;j<=modes;++j) {
    qk*=q;const double k=double(j), k2=k*k;
    const double w=qk*(-std::expm1(-kappa*k2))/k2;
    s.a[std::size_t(j-1)]=w;s.d[std::size_t(j-1)]=-2.*pi*k*w;
    s.d2[std::size_t(j-1)]=-4.*pi*pi*k2*w;
  }
  return s;
}
inline Prepared prepare(int candidate,double gamma,double delta,double aux) {
  Prepared p;p.candidate=candidate;p.gamma=gamma;p.delta=delta;p.aux=aux;
  if(candidate<0||candidate>=10||!std::isfinite(gamma)||!std::isfinite(delta)||!std::isfinite(aux))return p;
  const auto& spec=specs[candidate];
  if(aux<spec.aux_lo||aux>spec.aux_hi)return p;
  const double k=(candidate==3||candidate==4||candidate==9)?.5:aux;
  p.first=spectrum(k);
  p.second=spectrum((candidate==3||candidate==9)?1.:(candidate==1)?k+1.:
                    (candidate>=6&&candidate<=8)?k+.5:k);
  if(candidate==0) {
    for(int j=1;j<=modes;++j) {
      const auto n=std::size_t(j-1);
      if(j%2==0)p.first.a[n]=p.first.d[n]=p.first.d2[n]=0.;
      else p.second.a[n]=p.second.d[n]=p.second.d2[n]=0.;
    }
  } else if(candidate==1) {
    // Direct band coefficients avoid catastrophic cancellation when both
    // D_(k+1) and D_k have saturated at high Fourier mode.
    double qk=1.;
    for(int j=1;j<=modes;++j) {
      qk*=q;const double n=double(j),n2=n*n;
      const double w=qk*std::exp(-k*n2)*(-std::expm1(-n2))/n2;
      const auto m=std::size_t(j-1);
      p.second.a[m]=w;p.second.d[m]=-2.*pi*n*w;p.second.d2[m]=-4.*pi*pi*n2*w;
    }
  }
  p.valid=true;return p;
}
// Evaluates D, D', D'' by a single harmonic recurrence.
inline void series(const Spectrum& s,double x,double& value,double& slope,double& curvature,bool needCurvature=false) {
  const double angle=2.*pi*wrap(x), c=std::cos(angle),si=std::sin(angle);
  double ck=c,sk=si;value=slope=curvature=0.;
  for(int j=0;j<modes;++j) {
    const auto n=std::size_t(j);value+=s.a[n]*ck;slope+=s.d[n]*sk;
    if(needCurvature)curvature+=s.d2[n]*ck;
    const double nc=ck*c-sk*si;sk=sk*c+ck*si;ck=nc;
  }
}
inline void horizontal(double amount,double deriv,double& x,double y,double& vx,double vy) {
  (void)y;x=wrap(x+amount);vx+=deriv*vy;
}
inline void vertical(double amount,double deriv,double x,double& y,double vx,double& vy) {
  (void)x;y=wrap(y+amount);vy+=deriv*vx;
}
// A single map step; tangent is the fixed-initial-phase two-dimensional
// derivative. For the driven map theta is a genuine independently evolving
// state: theta_(n+1)=theta_n+omega. No tangent derivative in theta is drawn.
inline bool step(const Prepared& p,double& x,double& y,double& theta,double& vx,double& vy) {
  if(!p.valid||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(theta)||!std::isfinite(vx)||!std::isfinite(vy))return false;
  double d=0.,dp=0.,ddp=0.;
  const auto H=[&](const Spectrum& s,double scale) {series(s,y,d,dp,ddp);horizontal(scale*d,scale*dp,x,y,vx,vy);};
  const auto V=[&](const Spectrum& s,double scale) {series(s,x,d,dp,ddp);vertical(scale*d,scale*dp,x,y,vx,vy);};
  switch(p.candidate) {
   case 0: case 1: H(p.first,p.gamma);V(p.second,p.delta);break;
   case 2: H(p.first,p.gamma);series(p.second,x,d,dp,ddp,true);vertical(p.delta*dp/(2.*pi),p.delta*ddp/(2.*pi),x,y,vx,vy);break;
   case 3: H(p.first,p.gamma);series(p.second,2.*x+p.aux,d,dp,ddp);vertical(p.delta*d,2.*p.delta*dp,x,y,vx,vy);break;
   case 4: series(p.first,y,d,dp,ddp);horizontal(p.aux+p.gamma*d,p.gamma*dp,x,y,vx,vy);V(p.second,p.delta);break;
   case 5: V(p.second,-p.delta);H(p.first,-p.gamma);V(p.second,p.delta);H(p.first,p.gamma);break;
   case 6: {
     series(p.first,x+y,d,dp,ddp);const double z=p.gamma*dp*(vx+vy);
     x=wrap(x+p.gamma*d);y=wrap(y-p.gamma*d);vx+=z;vy-=z;
     series(p.second,x-y,d,dp,ddp);const double t=p.delta*dp*(vx-vy);
     x=wrap(x-p.delta*d);y=wrap(y-p.delta*d);vx-=t;vy-=t;break;
   }
   case 7: case 8: {
     H(p.first,p.gamma);const double ox=x,oy=y,ovx=vx,ovy=vy;
     if(p.candidate==7) {x=wrap(2.*ox+oy);y=wrap(ox+oy);vx=2.*ovx+ovy;vy=ovx+ovy;}
     else {x=wrap(ox+oy);y=wrap(-ox);vx=ovx+ovy;vy=-ovx;}
     V(p.second,p.delta);break;
   }
   case 9: series(p.first,y+theta,d,dp,ddp);horizontal(p.gamma*d,p.gamma*dp,x,y,vx,vy);
           series(p.second,x-theta,d,dp,ddp);vertical(p.delta*d,p.delta*dp,x,y,vx,vy);
           theta=wrap(theta+p.aux);break;
   default:return false;
  }
  return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(theta)&&std::isfinite(vx)&&std::isfinite(vy);
}
inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations) {
  Result out;out.final_z=pixel;
  if(!p.valid||!twenty_common::finite(pixel)){out.cutoff=true;return out;}
  double x=wrap(pixel.real()),y=wrap(pixel.imag()),theta=0.,vx=1.,vy=0.,growth=0.;
  const int count=twenty_common::limit(iterations);
  for(int n=0;n<count;++n) {
    if(!step(p,x,y,theta,vx,vy)){out.cutoff=true;out.iterations=n;break;}
    const double norm=std::hypot(vx,vy);
    if(!std::isfinite(norm)||norm<=0.){out.cutoff=true;out.iterations=n;break;}
    growth+=std::log(norm);vx/=norm;vy/=norm;
    if(!std::isfinite(growth)){out.cutoff=true;out.iterations=n;break;}
    out.iterations=n+1;
  }
  out.final_z=C(x,y);if(out.cutoff)return out;
  const double rate=growth/double(count);
  // Improve contrast for high-growth modes without changing their dynamics.
  // The cat map's zero-kick expanding log eigenvalue is a useful optical
  // reference; this remains a single-vector finite-time measurement.
  const double optical=p.candidate==3 ? 1.2*rate : p.candidate==6 ? rate :
    p.candidate==7 ? 2.*(rate-std::log((3.+std::sqrt(5.))/2.)) : 3.*rate;
  out.field=true;out.value=.5+.5*std::tanh(optical);return out;
}
inline Result evaluate(int candidate,C pixel,double gamma,double delta,double aux,int iterations) {
  return evaluatePrepared(pixel,prepare(candidate,gamma,delta,aux),iterations);
}
} // namespace torus_cross_ten
