#pragma once
// Five finite symbolic and arithmetic dynamics; numerical observations only.
#include "twenty_common.hpp"
#include <array>

namespace forty_d {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline bool uses_c(int i) { return i>=2 && i<5; }
inline bool uses_lambda(int i) { return uses_c(i); }

// Rudin-Shapiro parity counts overlapping pairs of adjacent 1 bits.
inline int rudin_sign(unsigned n) {
  unsigned pairs=n&(n>>1),parity=0;
  while(pairs){parity^=pairs&1u;pairs>>=1;}
  return parity?-1:1;
}
// Shared immutable table, initialized once in a thread-safe C++11 static.
inline const std::array<int,4097>& mobius_table() {
  static const std::array<int,4097> mu=[] {
    std::array<int,4097> a{};a.fill(1);a[0]=0;
    for(int p=2;p<=4096;++p) {
      bool prime=true;
      for(int d=2;d<=p/d;++d)if(p%d==0){prime=false;break;}
      if(!prime)continue;
      for(int n=p;n<=4096;n+=p)a[n]=-a[n];
      if(p<=4096/p)for(int n=p*p;n<=4096;n+=p*p)a[n]=0;
    }
    return a;
  }();
  return mu;
}
inline int valuation_two(unsigned n) {
  int k=0;while(n && !(n&1u)){++k;n>>=1;}return k;
}
inline Result evaluate(int index,C pixel,C c,double lambda,int iterations,double bailout) {
  Result o;C z=pixel;
  const int limit=twenty_common::limit(iterations);
  const double bail=twenty_common::cutoff(bailout);
  if(index==0) {
    // Inverse map of ternary carpet: delete the central one of nine squares.
    // On shared boundaries choose the square with the larger coordinate;
    // all decisions are finite floating-point observations.
    for(int n=0;n<limit;++n) {
      if(!twenty_common::finite(z) || z.real()<0. || z.real()>1. || z.imag()<0. || z.imag()>1.) {
        o.escaped=true;o.iterations=n;break;
      }
      const int x=std::min(2,int(std::floor(3.*z.real())));
      const int y=std::min(2,int(std::floor(3.*z.imag())));
      if(x==1 && y==1){o.escaped=true;o.iterations=n;break;}
      o.trap=std::min(o.trap,std::abs(z-C(.5,.5)));
      z=C(3.*z.real()-x,3.*z.imag()-y);o.iterations=n+1;
    }
  } else if(index==1) {
    // Inverse branches of f0(z)=i*z/4, f1(z)=1-z/4,
    // f2(z)=i-i*z/4.  Each maps |z|<=3/2 strictly into the
    // same disk. Images of this disk are disjoint, so nearest translation
    // recovers the unique branch on any surviving exact orbit.
    const C centers[3]={C(0.,0.),C(1.,0.),C(0.,1.)};
    const C multipliers[3]={C(0.,.25),C(-.25,0.),C(0.,-.25)};
    for(int n=0;n<limit;++n) {
      if(!twenty_common::finite(z) || std::abs(z)>1.5){o.escaped=true;o.iterations=n;break;}
      int nearest=0;double best=std::abs(z-centers[0]);
      for(int k=1;k<3;++k) {const double d=std::abs(z-centers[k]);if(d<best){nearest=k;best=d;}}
      o.trap=std::min(o.trap,best);
      z=(z-centers[nearest])/multipliers[nearest];o.iterations=n+1;
    }
  } else if(index>=2 && index<=4) {
    // n starts at zero, and the Mobius and valuation drivers use n+1.
    for(int n=0;n<limit;++n) {
      if(!twenty_common::finite(z) || std::abs(z)>bail){o.escaped=true;o.iterations=n;break;}
      o.trap=std::min(o.trap,std::abs(z));
      if(index==2) z=z*z*z+c+lambda*double(rudin_sign(unsigned(n)));
      else if(index==3) z=z*z+c+lambda*double(mobius_table()[n+1])*std::conj(z);
      else z=z*z+c+lambda*std::ldexp(1.,-valuation_two(unsigned(n+1)))*std::conj(z);
      o.iterations=n+1;
    }
  } else o.pole=true;
  o.final_z=z;return o;
}
}
