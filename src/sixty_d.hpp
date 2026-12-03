#pragma once
// Five finite symbolic/arithmetic systems; colors are numerical observations.
#include "twenty_common.hpp"
#include <array>

namespace sixty_d {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline bool uses_c(int i) {return i>=1 && i<=3;}
inline bool uses_lambda(int i) {return uses_c(i);}
inline int paper_sign(unsigned n) {
  // n>=1: sign + for odd part ==1 mod 4, otherwise -.
  while(n && !(n&1u))n>>=1;
  return (n&3u)==1u?1:-1;
}
inline const std::array<unsigned,4098>& stern_table() {
  static const std::array<unsigned,4098> v=[] {
    std::array<unsigned,4098> a{};a[1]=1;
    for(unsigned n=2;n<a.size();++n)
      a[n]=(n&1u)?a[n/2]+a[n/2+1]:a[n/2];
    return a;
  }();
  return v;
}
inline const std::array<bool,4097>& primes() {
  static const std::array<bool,4097> v=[] {
    std::array<bool,4097> a{};a.fill(true);a[0]=false;a[1]=false;
    for(unsigned p=2;p<=4096/p;++p)if(a[p])
      for(unsigned n=p*p;n<=4096;n+=p)a[n]=false;
    return a;
  }();
  return v;
}
inline Result evaluate(int index,C pixel,C c,double lambda,int iterations,double bailout) {
  Result o;C z=pixel;
  const int limit=twenty_common::limit(iterations);
  const double bail=twenty_common::cutoff(bailout);
  if(index==0) {
    // Graph-directed inverse Cantor dust: no two successive right ternary
    // branches in either coordinate. On boundaries both outer digits are
    // accepted with a deterministic tie rule; roundoff remains numerical.
    bool oldx=false,oldy=false;
    for(int n=0;n<limit;++n) {
      if(!twenty_common::finite(z) || z.real()<0. || z.real()>1. || z.imag()<0. || z.imag()>1.) {
        o.escaped=true;o.iterations=n;break;
      }
      const double x=z.real(),y=z.imag();
      if((x>1./3. && x<2./3.) || (y>1./3. && y<2./3.)) {
        o.escaped=true;o.iterations=n;break;
      }
      const bool bx=x>=2./3.,by=y>=2./3.;
      if((bx && oldx)||(by && oldy)){o.escaped=true;o.iterations=n;break;}
      oldx=bx;oldy=by;
      o.trap=std::min(o.trap,std::abs(z));
      z=C(3.*x-(bx?2.:0.),3.*y-(by?2.:0.));o.iterations=n+1;
    }
  } else if(index>=1 && index<=3) {
    for(int n=0;n<limit;++n) {
      if(!twenty_common::finite(z)||std::abs(z)>bail){o.escaped=true;o.iterations=n;break;}
      o.trap=std::min(o.trap,std::abs(z));
      if(index==1) z=z*z+c+lambda*double(paper_sign(unsigned(n+1)))*z;
      else if(index==2) {
        const auto &a=stern_table();
        const double r=double(a[n])/double(a[n]+a[n+1]);
        z=z*z+c+lambda*r*std::conj(z);
      } else {
        if(primes()[n+1]) z=z*z+c;
        else {const C w=std::conj(z);z=w*w+c+lambda;}
      }
      o.iterations=n+1;
    }
  } else if(index==4) {
    // Complexified two-branch Farey map. Bounded finite itineraries are
    // represented as a field, not declared convergent; denominator and
    // magnitude thresholds remain numerical termination classifications.
    double code=0.,bit_weight=.5;bool stopped=false;
    for(int n=0;n<limit;++n) {
      if(!twenty_common::finite(z)||std::abs(z)>bail) {
        o.escaped=true;o.iterations=n;stopped=true;break;
      }
      const bool right=z.real()>.5;
      if(n<24){if(right)code+=bit_weight;bit_weight*=.5;}
      const C den=right?z:C(1.,0.)-z;
      if(!twenty_common::finite(den)||std::abs(den)<1e-12){o.pole=true;o.iterations=n;stopped=true;break;}
      o.trap=std::min(o.trap,std::abs(den));
      const C next=right?(C(1.,0.)-z)/den:z/den;
      if(!twenty_common::finite(next)){o.pole=true;o.iterations=n;stopped=true;break;}
      z=next;o.iterations=n+1;
    }
    if(!stopped){o.field=true;o.value=.08+.84*code;}
  } else o.pole=true;
  o.final_z=z;return o;
}
}
