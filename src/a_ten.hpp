#pragma once
// Fefferman-A data-derived synthetic complex systems. Not NSE time evolution.
// Fixed numerical cutoffs classify only finite computed orbits.
#include "twenty_common.hpp"
#include "a_fourier_stream.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace a_ten {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline bool finite(C z){return twenty_common::finite(z);}
inline bool uses_c(int i){return i==8 || i==9;}
inline bool uses_lambda(int i){return i==0;}
inline bool tiny_denominator(C z){return std::abs(z)<1e-14;}
constexpr double a1=755./9., a2=12632581./69183.;
constexpr double b1=495., b2=3443776./891.;
// P(z)=det(I-z J3/25), derivative and G(z)=e1'(I-z J3/25)^-1 e1.
inline C p3(C z){return ((-3313511964./264240625.*z+1489885488./52848125.)*z-2240649./192175.)*z+1.;}
inline C dp3(C z){return (-3.*3313511964./264240625.*z+2.*1489885488./52848125.)*z-2240649./192175.;}
inline C numerator3(C z){return (1.-a1*z/25.)*(1.-a2*z/25.)-b2*z*z/625.;}
inline bool g3(C z,C& out){C d=p3(z);if(!finite(d)||tiny_denominator(d))return false;out=numerator3(z)/d;return finite(out);}
inline int phase(C z){return a_fourier_stream::phase_bin(z);}
inline Result evaluate(int i,C pixel,C c,double lambda,int iterations,double bailout,bool julia=true){
  Result out; C z=pixel; out.final_z=z;
  if(!finite(z)||!finite(c)||!std::isfinite(lambda)){out.pole=true;return out;}
  const int limit=twenty_common::limit(iterations);
  C tau(lambda,0.);
  if(i==0 && !julia){
    tau=pixel;
    if(tiny_denominator(tau)){out.pole=true;return out;}
    z=std::sqrt((1.+tau)/(3.*tau));
  }
  if(i==9 && !julia){c=pixel;z=c;}
  double cap=std::max(8.,twenty_common::cutoff(bailout));
  if(i==0 && std::abs(tau)>1e-15)
    cap=std::max(cap,std::sqrt((std::abs(1.+tau)+1.)/std::abs(tau))+1.);
  if(i==4)cap=80.;
  if(i==4)z=0.; // parameter-plane pixel; no separate c control
  C w=c, previous=0.;
  bool has_previous=false;
  const C energy(700.,100.);
  for(int n=0;n<limit;++n){
    out.iterations=n;
    if(!finite(z)){out.escaped=true;break;}
    // Survivor sets have mathematically fixed domains, independent of bailout.
    if(i==2 && std::abs(z)>4.){out.escaped=true;break;}
    if(i==6 && std::abs(z)>3.){out.escaped=true;break;}
    if(i==7 && std::abs(z)>10.){out.escaped=true;break;}
    if(i!=2 && i!=6 && i!=7 && i!=9 && (std::abs(z)>cap || (i==8 && std::abs(w)>cap))){out.escaped=true;break;}
    out.trap=std::min(out.trap,std::abs(z));
    C next=z;
    if(i==0){
      if(std::abs(1.+tau)<1. && std::abs(z)<1e-9){out.converged=true;out.basin=0;break;}
      if(std::abs(1.-2.*tau)<1. && std::abs(z-1.)<1e-9){out.converged=true;out.basin=1;break;}
      if(std::abs(1.-2.*tau)<1. && std::abs(z+1.)<1e-9){out.converged=true;out.basin=2;break;}
      next=(1.+tau)*z-tau*z*z*z;
    }else if(i==1){
      if(tiny_denominator(z+3.)){out.pole=true;break;}
      next=z+2.*(z+2.)/(z+3.);
    }else if(i==2){
      const C u=z+2.; if(tiny_denominator(u)){out.pole=true;break;}
      next=29.5-1./u-1.5/(u*u);
    }else if(i==3){
      static const C roots[]={C(1.5213797068045676,0),C(-.7606898534022838,.857873626595178),C(-.7606898534022838,-.857873626595178)};
      bool found=false;for(int j=0;j<3;++j)if(std::abs(z-roots[j])<1e-7){out.converged=true;out.basin=j;found=true;break;}
      if(found)break;
      C den=3.*z*z-1.;if(tiny_denominator(den)){out.pole=true;break;}
      next=2.*(z*z*z+1.)/den;
    }else if(i==4){
      C g,dg;double mass;
      if(std::abs(z)>80. || !a_fourier_stream::theta(z,g,dg,mass)){out.pole=true;break;} // numerical indeterminacy
      if(std::abs(g)<1e-13*std::max(1e-300,mass)){out.pole=true;break;}
      next=pixel-4.*dg/g;
      if(std::abs(next-z)<1e-9){z=next;out.converged=true;out.basin=phase(z);out.iterations=n+1;break;}
    }else if(i==5){
      static const double roots[]={.1173019663,.3906587426,1.7402362257};
      bool found=false;for(int j=0;j<3;++j)if(std::abs(z-roots[j])<1e-8){out.converged=true;out.basin=j;found=true;break;}
      if(found)break;
      const C den=dp3(z);if(tiny_denominator(den)){out.pole=true;break;}
      next=z-p3(z)/den;
    }else if(i==6){
      C g;if(!g3(z,g)){out.pole=true;break;}next=128.+g;
    }else if(i==7){
      if(tiny_denominator(z)){out.escaped=true;break;}
      C u1=energy-a1-b1/z, u2=energy-a2-b2/z;
      const bool hit1=finite(u1) && std::abs(u1)<=10.;
      const bool hit2=finite(u2) && std::abs(u2)<=10.;
      if(hit1==hit2){out.escaped=true;break;} // no hit; disjoint images give at most one
      next=hit1?u1:u2;
    }else if(i==8){
      // The fixed curve w=0 has transverse multiplier -1/z^2.
      // Mark finite proximity only in its locally attracting region.
      if(std::abs(w)<1e-8 && std::abs(z)>1.0001){
        out.converged=true;out.basin=phase(z);break;
      }
      C r=z*z+w*w, den=z*r;
      if(tiny_denominator(den)||tiny_denominator(r)){out.pole=true;break;}
      const C nextw=-w/r;
      next=(r*r+w*w)/den;
      w=nextw;
    }else if(i==9){
      if(tiny_denominator(c)){out.pole=true;break;} // c=0 is degree-degenerate
      // Infinity maps to zero: large |z| is not an escape criterion.
      // The reciprocal form avoids overflow for large finite coordinates.
      const C den=z*z+c*c;
      if(std::abs(z)<=1. && tiny_denominator(den)){out.pole=true;break;}
      if(std::abs(z)>1.) {
        const C d=z+c*c/z;
        if(tiny_denominator(d)){out.pole=true;break;}
        next=-1./d;
      } else next=-z/den;
      auto derivative=[&](C v){
        if(std::abs(v)>1e70){const C u=1./v, q=c*u;return u*u*(1.-q*q)/((1.+q*q)*(1.+q*q));}
        const C d=v*v+c*c;return (v*v-c*c)/(d*d);
      };
      const C multiplier=derivative(z);
      if(std::abs(next-z)<1e-9 && std::abs(multiplier)<1.){
        z=next;out.converged=true;out.basin=phase(z);out.iterations=n+1;break;
      }
      if(has_previous && std::abs(next-previous)<1e-9 &&
         std::abs(multiplier*derivative(previous))<1.){
        z=next;out.converged=true;out.basin=phase(z);out.iterations=n+1;break;
      }
      previous=z;has_previous=true;
    }else{out.pole=true;break;}
    if(!finite(next)){out.escaped=true;break;}
    z=next;out.iterations=n+1;
  }
  out.final_z=z;
  // Projective mode: visualize the finite terminal chart angle, including
  // points near the attracting fixed curve. This is a numerical observable.
  if(i==8 && !out.escaped && !out.pole && finite(z)){
    out.field=true;out.value=.5+std::arg(z)/(2.*a_fourier_stream::pi);
  }
  return out;
}
} // namespace a_ten
