#pragma once
// Five finite coupled and symbolic numerical experiments. No proof of
// invariant-set membership follows from any finite observation.
#include "twenty_common.hpp"
#include <array>
namespace sixty_b {
using C=twenty_common::C;using Result=twenty_common::Result;
constexpr double pi=3.141592653589793238462643383279502884;
inline bool uses_c(int i){return i>=0 && i<5;}
inline bool uses_lambda(int i){return i>=0 && i<5 && i!=2;}
inline int phase_bin(C z) {
  return std::clamp(int(std::floor(12.*(std::arg(z)+pi)/(2.*pi))),0,11);
}
inline Result evaluate(int idx,C pixel,C c,double lambda,int iterations,double bailout) {
  Result o;const int lim=twenty_common::limit(iterations);
  const double cap=twenty_common::cutoff(bailout);
  if(idx==0) {
    // Damped Newton on F=(z^2+w^2-1, 2*z*w-c). Four exact root
    // candidates follow from (z+w)^2=1+c and (z-w)^2=1-c.
    C z=pixel,w(.1,.2);
    const C a=std::sqrt(C(1.,0.)+c),b=std::sqrt(C(1.,0.)-c);
    for(int n=0;n<lim;++n) {
      if(!twenty_common::finite(z)||!twenty_common::finite(w)||
         std::max(std::abs(z),std::abs(w))>cap) {o.escaped=true;o.iterations=n;break;}
      const C f=z*z+w*w-1.,g=2.*z*w-c;
      const double residual=std::max(std::abs(f),std::abs(g));
      o.trap=std::min(o.trap,residual);
      if(residual<1e-8) {
        int best=-1;double dist=1e100;
        for(int j=0;j<4;++j) {
          const C s=(j&1)?-a:a,t=(j&2)?-b:b;
          const double d=std::max(std::abs(z-(s+t)/2.),std::abs(w-(s-t)/2.));
          if(d<dist){dist=d;best=j;}
        }
        if(dist<1e-5){o.converged=true;o.basin=best;o.iterations=n;break;}
      }
      const C den=2.*(z*z-w*w);
      if(!twenty_common::finite(den)) {o.escaped=true;o.iterations=n;break;}
      if(std::abs(den)<1e-12){o.pole=true;o.iterations=n;break;}
      const C nz=z-lambda*(z*f-w*g)/den,nw=w-lambda*(z*g-w*f)/den;
      if(!twenty_common::finite(nz)||!twenty_common::finite(nw)) {o.escaped=true;o.iterations=n;break;}
      z=nz;w=nw;o.iterations=n+1;
    }
    o.final_z=z;return o;
  }
  if(idx==1) {
    // Four complex sites coupled through the neighboring squared states.
    std::array<C,4> u{{pixel,C(0.,0.),C(0.,.2),C(0.,-.2)}};
    for(int n=0;n<lim;++n) {
      double extent=0.;bool valid=true;
      for(C z:u){valid=valid&&twenty_common::finite(z);extent=std::max(extent,std::abs(z));}
      if(!valid||!std::isfinite(extent)||extent>cap){o.escaped=true;o.iterations=n;break;}
      o.trap=std::min(o.trap,std::abs(u[0]));
      std::array<C,4> next{};
      for(int j=0;j<4;++j)next[j]=(1.-lambda)*u[j]*u[j]+.5*lambda*(u[(j+3)%4]*u[(j+3)%4]+u[(j+1)%4]*u[(j+1)%4])+c;
      u=next;o.iterations=n+1;
    }
    o.final_z=u[0];return o;
  }
  if(idx==2) {
    // Last observed bits form a finite exponentially weighted field; this is
    // not a digit sequence of zeta or a statement of irrationality.
    C z=pixel;double h=0.;
    for(int n=0;n<lim;++n) {
      if(!twenty_common::finite(z)||std::abs(z)>cap){o.escaped=true;o.iterations=n;break;}
      o.trap=std::min(o.trap,std::abs(z));
      h=.5*h+(z.real()>=0.?.5:0.);z=z*z+c;o.iterations=n+1;
    }
    if(!o.escaped && o.iterations==lim){o.field=true;o.value=std::clamp(h,0.,1.);}
    o.final_z=z;return o;
  }
  if(idx==3 || idx==4) {
    C z=pixel,w=0.,pz=0.,pw=0.;bool previous=false;
    for(int n=0;n<lim;++n) {
      if(!twenty_common::finite(z)||!twenty_common::finite(w)||std::max(std::abs(z),std::abs(w))>cap){o.escaped=true;o.iterations=n;break;}
      o.trap=std::min(o.trap,std::abs(z));
      C nz,nw;
      if(idx==3){nz=z*w+c;nw=z+w+lambda;}
      else {
        const C a=1.+z*w,b=1.+lambda*z*w;
        if(!twenty_common::finite(a)||!twenty_common::finite(b)){o.escaped=true;o.iterations=n;break;}
        if(std::abs(a)<1e-12||std::abs(b)<1e-12){o.pole=true;o.iterations=n;break;}
        nz=(z+w+c)/a;nw=(w+z*z)/b;
      }
      if(!twenty_common::finite(nz)||!twenty_common::finite(nw)){o.escaped=true;o.iterations=n;break;}
      if(idx==4){
        const double scale=1.+std::max({std::abs(nz),std::abs(nw),std::abs(z),std::abs(w)});
        const bool fixed=std::max(std::abs(nz-z),std::abs(nw-w))<1e-8*scale;
        const bool two=previous&&!fixed&&std::max(std::abs(nz-pz),std::abs(nw-pw))<1e-8*scale;
        if(fixed||two){z=nz;w=nw;o.converged=true;o.basin=phase_bin(z)+(two?12:0);o.iterations=n+1;break;}
      }
      pz=z;pw=w;previous=true;z=nz;w=nw;o.iterations=n+1;
    }
    if(idx==4 && !o.escaped && !o.pole && !o.converged && o.iterations==lim){o.field=true;o.value=(std::arg(z)+pi)/(2.*pi);}
    o.final_z=z;return o;
  }
  o.pole=true;o.final_z=pixel;return o;
}
} // namespace sixty_b
