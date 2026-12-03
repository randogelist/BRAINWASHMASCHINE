#pragma once
// Five exploratory complex dynamics with state or time dependence. Thresholds
// and pole tolerances are finite numerical display rules, not proofs.
#include "twenty_common.hpp"

namespace forty_b {
using C=twenty_common::C;
using Result=twenty_common::Result;
constexpr double pi=3.141592653589793238462643383279502884;
inline bool uses_c(int i) {return i>=0 && i<5;}
inline bool uses_lambda(int i) {return i>=0 && i<5;}
struct State { C x=0.,y=0.,z=0.; double theta=0.; };
// All updates use the old state. false signals an overflow or pole; singular
// is true only for a denominator threshold, never just because exp overflows.
inline bool advance(int index,int n,C c,double lambda,State &s,bool &singular) {
  singular=false;
  if(!twenty_common::finite(s.x) || !twenty_common::finite(s.y) ||
     !twenty_common::finite(s.z) || !twenty_common::finite(c) ||
     !std::isfinite(lambda) || !std::isfinite(s.theta)) return false;
  State t=s;
  switch(index) {
    case 0: // Two-step cubic Duffing-type recurrence.
      t.x=(2.-lambda)*s.x-s.x*s.x*s.x-s.y+c;t.y=s.x;break;
    case 1: // Three simultaneously updated quadratic nodes.
      t.x=s.x*s.x+c+lambda*(s.y-s.z);
      t.y=s.y*s.y+c+lambda*(s.z-s.x);
      t.z=s.z*s.z+c+lambda*(s.x-s.y);break;
    case 2: { // Rational coupling gives both nodes state-dependent poles.
      const C dx=1.+lambda*s.y*s.y,dy=1.+lambda*s.x*s.x;
      if(!twenty_common::finite(dx)||!twenty_common::finite(dy))return false;
      if(std::abs(dx)<1e-12 || std::abs(dy)<1e-12){singular=true;return false;}
      t.x=(s.x*s.x+c)/dx;t.y=(s.y*s.y+c)/dy;break;
    }
    case 3: // The angle is a real carried state, reduced modulo 2pi.
      t.x=std::polar(1.,s.theta)*(s.x*s.x+c);
      t.theta=std::remainder(s.theta+lambda*s.x.real(),2.*pi);break;
    case 4: // Deterministic periodic alternation of two transcendental maps.
      if((n&1)==0) {
        const C e=lambda*s.x;
        if(e.real()>600.)return false;
        t.x=std::exp(e)+c;
      } else {
        if(std::abs(s.x.imag())>600.)return false;
        t.x=std::sin(s.x)+c;
      }
      break;
    default:return false;
  }
  if(!twenty_common::finite(t.x)||!twenty_common::finite(t.y)||
     !twenty_common::finite(t.z)||!std::isfinite(t.theta))return false;
  s=t;return true;
}
inline Result evaluate(int index,C pixel,C c,double lambda,int iterations,double bailout) {
  Result out;
  if(index<0 || index>=5){out.pole=true;out.final_z=pixel;return out;}
  State s;s.x=pixel;if(index==1)s.z=C(0.,.2);
  const int lim=twenty_common::limit(iterations);
  const double cap=twenty_common::cutoff(bailout);
  for(int n=0;n<lim;++n) {
    const double size=std::max({std::abs(s.x),std::abs(s.y),std::abs(s.z)});
    if(!std::isfinite(size) || size>cap) {out.escaped=true;out.iterations=n;break;}
    out.trap=std::min(out.trap,std::abs(s.x));
    bool singular=false;
    if(!advance(index,n,c,lambda,s,singular)) {
      out.pole=singular;out.escaped=!singular;out.iterations=n;break;
    }
    out.iterations=n+1;
  }
  out.final_z=s.x;return out;
}
} // namespace forty_b
