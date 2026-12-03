#pragma once
// D-derived geometric candidates. These are finite numerical observations,
// not the claimed NSE velocity, physical trajectories, or its singular set.
#include "twenty_common.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace nse_d_new {
using C=twenty_common::C;
using Result=twenty_common::Result;
constexpr double pi=3.141592653589793238462643383279502884;
constexpr double h=1.0/102.0; // illustrative h; not the paper's verified value
constexpr double a=0.25;
inline double axial_ratio(){static const double b=std::pow(16.0,-0.5+h);return b;}
inline bool uses_c(int i){return i==3;}
inline bool uses_lambda(int i){return i==2 || i==3 || i==5 || i==6;}
inline bool finite(C z){return twenty_common::finite(z);}

// Inverse coding of C_a x C_b; inclusive outer edges, unique separated cells.
inline Result anisotropic(C point,int iterations) {
  Result out; C z=point; const double b=axial_ratio();
  const int lim=twenty_common::limit(iterations);
  for(int n=0;n<lim;++n){
    double x=z.real(), y=z.imag();
    if(!finite(z)||x<0||x>1||y<0||y>1){out.escaped=true;out.iterations=n;break;}
    int i=x<=a?0:(x>=1-a?1:-1);
    int j=y<=b?0:(y>=1-b?1:-1);
    if(i<0||j<0){out.escaped=true;out.iterations=n;break;}
    // Stable inverse at upper endpoints; roundoff cannot push an accepted
    // boundary just outside its mathematically closed cell.
    const double nx=i ? 1.-(1.-x)/a : x/a;
    const double ny=j ? 1.-(1.-y)/b : y/b;
    z=C(std::clamp(nx,0.,1.),std::clamp(ny,0.,1.));
    out.iterations=n+1;
  }
  out.final_z=z;return out;
}

// Slice y=0 of planar part of the 3D synthetic helical IFS. Axial zero
// belongs to the j=0 branch at every scale. Angle is modeled, not fluid time.
inline Result helical_slice(C z,double kappa,int iterations){
  Result out; const int lim=twenty_common::limit(iterations);
  if(!std::isfinite(kappa)){out.pole=true;out.final_z=z;return out;}
  const double coefficient=kappa*std::expm1(h*std::log(16.0))/h;
  for(int n=0;n<lim;++n){
    if(!finite(z)||std::abs(z)>1.+1e-12){out.escaped=true;out.iterations=n;break;}
    const C v0=z-C(-.75,0),v1=z-C(.75,0);
    int d=std::abs(v0)<=a?-1:(std::abs(v1)<=a?1:0);
    if(!d){out.escaped=true;out.iterations=n;break;}
    const double phase=coefficient*std::exp(n*h*std::log(16.0));
    if(!std::isfinite(phase)){out.pole=true;out.iterations=n;break;}
    const double theta=std::remainder(-d*phase,2*pi);
    z=(z-C(.75*d,0.))*C(std::cos(theta),std::sin(theta))/a;
    out.iterations=n+1;
  }
  out.final_z=z;return out;
}

// Three similarity branches with the D radial scaling a=1/4.
inline Result triangle(C z,int iterations){
  Result out; const int lim=twenty_common::limit(iterations);
  const C roots[3]={C(1,0),C(-.5,std::sqrt(3.)/2.),C(-.5,-std::sqrt(3.)/2.)};
  for(int n=0;n<lim;++n){
    if(!finite(z)||std::abs(z)>1.+1e-12){out.escaped=true;out.iterations=n;break;}
    int branch=-1;for(int j=0;j<3;++j)if(std::abs(z-.75*roots[j])<=a){branch=j;break;}
    if(branch<0){out.escaped=true;out.iterations=n;break;}
    // This algebraic form preserves each exact stored fixed vertex.
    z=roots[branch]+(z-roots[branch])/a;out.iterations=n+1;
  }
  out.final_z=z;return out;
}

inline C ipow50(C z) { C p=1.;for(int k=0;k<50;++k)p*=z;return p; }
// h=1/102 => m=51, P(z)=z^51-c^2*z-tau. For |z|>1,
// divide P and P' by z^50 to avoid overflow. Phase bins are labels only.
inline Result similarity_newton(C z,C c,double lambda,int iterations,double bailout){
  Result out; const int lim=twenty_common::limit(iterations);
  const double cap=std::max(32.,twenty_common::cutoff(bailout));
  if(!std::isfinite(lambda)||std::abs(lambda)>300. || !finite(c)){
    out.pole=true;out.final_z=z;return out;
  }
  const double tau=std::exp(lambda); const C coeff=c*c;
  if(!finite(coeff)){out.pole=true;out.final_z=z;return out;}
  for(int n=0;n<lim;++n){
    if(!finite(z)||std::abs(z)>cap){out.escaped=true;out.iterations=n;break;}
    out.trap=std::min(out.trap,std::abs(z));
    C num,den;
    if(std::abs(z)>1.){
      C q50=ipow50(C(1,0)/z);
      num=z-coeff*z*q50-tau*q50;
      den=51.-coeff*q50;
    } else {
      C z50=ipow50(z);
      num=z*z50-coeff*z-tau;
      den=51.*z50-coeff;
    }
    if(!finite(num)||!finite(den)){out.escaped=true;out.iterations=n;break;}
    if(std::abs(den)<1e-13){out.pole=true;out.iterations=n;break;}
    const C delta=num/den;
    if(!finite(delta)){out.pole=true;out.iterations=n;break;}
    if(std::abs(delta)<1e-9 && std::abs(num)<1e-8){
      out.converged=true;
      out.basin=std::clamp(int(std::floor(51.*(std::arg(z)+pi)/(2*pi))),0,50);
      out.iterations=n;break;
    }
    z-=delta;out.iterations=n+1;
  }
  out.final_z=z;return out;
}

// Orthographic finite-sample projection of the exact cylindrical model's
// depth-N prefractal: X=screen.x, Z=screen.y*cos(theta)+s*sin(theta),
// Y=s*cos(theta)-screen.y*sin(theta), sample s in [-2,2]. A ray hit is
// approximate, not an exact continuum projection; depth and samples are capped.
inline Result cylinder_projection(C pixel,double lambda,int iterations){
  Result out;out.final_z=pixel;
  if(!finite(pixel)||!std::isfinite(lambda)){out.pole=true;return out;}
  const int depth=std::min(12,twenty_common::limit(iterations));
  const double cs=std::cos(lambda),sn=std::sin(lambda);
  constexpr int samples=64; int best=-1, firstHit=-1;
  if(std::abs(pixel.real())>2.){out.escaped=true;return out;}
  for(int j=0;j<samples;++j){
    const double s=-2.+4.*(double(j)+.5)/double(samples);
    const double Y=s*cs-pixel.imag()*sn;
    const double Z=pixel.imag()*cs+s*sn;
    if(Z<0.||Z>1.)continue;
    const double x=std::hypot(pixel.real(),Y)-1.;
    if(x<0.||x>1.)continue;
    auto sample=anisotropic(C(x,Z),depth);
    const int achieved=sample.escaped?sample.iterations:depth;
    if(achieved>best){best=achieved;firstHit=j;}
  }
  if(best<0){out.escaped=true;return out;}
  out.field=true;out.value=std::min(1.,best/5.0);out.iterations=best;
  out.trap=double(firstHit)/double(samples);return out;
}

// Orthographic sampled 3D view of the finite-depth synthetic helical set.
// The same finite branch dynamics are used as helical_slice, now with axial
// digit j and a fixed camera inclination 0.7 radian. lambda is kappa.
inline Result helical_projection(C pixel,double kappa,int iterations){
  Result out;out.final_z=pixel;
  if(!finite(pixel)||!std::isfinite(kappa)){out.pole=true;return out;}
  const int depth=std::min(12,twenty_common::limit(iterations));
  // Cache the phase vectors once per CPU worker and parameter choice, not
  // once per pixel; only the small fixed array is retained between jobs.
  struct PhaseCache {double k=0.;int n=0;C inverse[12]{};};
  static thread_local PhaseCache cached;
  if(cached.n!=depth||cached.k!=kappa){
    const double factor=std::exp(h*std::log(16.0));
    double phase=kappa*std::expm1(h*std::log(16.0))/h;
    C fresh[12];
    for(int n=0;n<depth;++n){
      if(!std::isfinite(phase)){out.pole=true;return out;}
      const double theta=std::remainder(-phase,2*pi);
      fresh[n]=C(std::cos(theta),std::sin(theta));phase*=factor;
    }
    for(int n=0;n<depth;++n)cached.inverse[n]=fresh[n];
    cached.k=kappa;cached.n=depth;
  }
  constexpr int samples=64; const double cs=std::cos(.7),sn=std::sin(.7),b=axial_ratio();
  int best=-1, firstHit=-1;
  if(std::abs(pixel.real())>1.){out.escaped=true;return out;}
  for(int j=0;j<samples;++j){
    const double s=-1.5+3.*(double(j)+.5)/double(samples);
    const double Y=s*cs-pixel.imag()*sn;
    double Z=pixel.imag()*cs+s*sn;
    C w(pixel.real(),Y);
    if(Z<0.||Z>1.||std::abs(w)>1.)continue;
    int level=0;
    for(;level<depth;++level){
      const C left=w-C(-.75,0),right=w-C(.75,0);
      int d=std::abs(left)<=a?-1:(std::abs(right)<=a?1:0);
      int digit=Z<=b?0:(Z>=1-b?1:-1);
      if(!d||digit<0)break;
      const C rot=d==1?cached.inverse[level]:std::conj(cached.inverse[level]);
      w=(w-C(.75*d,0.))*rot/a;
      Z=digit?1.-(1.-Z)/b:Z/b;
      Z=std::clamp(Z,0.,1.);
    }
    if(level>best){best=level;firstHit=j;}
  }
  if(best<0){out.escaped=true;return out;}
  out.field=true;out.value=std::min(1.,best/5.0);out.iterations=best;
  out.trap=double(firstHit)/double(samples);return out;
}

inline Result evaluate(int i,C pixel,C c,double lambda,int iterations,double bailout){
  if(i==0)return anisotropic(pixel,iterations);
  if(i==1){
    // Exact plane Y=0 intersection of (r cos theta,r sin theta,z), r=1+x.
    Result r=anisotropic(C(std::abs(pixel.real())-1.,pixel.imag()),iterations);
    return r;
  }
  if(i==2)return helical_slice(pixel,lambda,iterations);
  if(i==3)return similarity_newton(pixel,c,lambda,iterations,bailout);
  if(i==4)return triangle(pixel,iterations);
  if(i==5)return cylinder_projection(pixel,lambda,iterations);
  if(i==6)return helical_projection(pixel,lambda,iterations);
  Result r;r.pole=true;r.final_z=pixel;return r;
}
}
