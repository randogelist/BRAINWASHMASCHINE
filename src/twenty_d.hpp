#pragma once
// Five finite symbolic dynamics; all classifications use floating point.
#include "twenty_common.hpp"
#include <cstdint>

namespace twenty_d {
using twenty_common::C;
using twenty_common::Result;
constexpr double root3half=0.86602540378443864676372317075293618;
inline bool uses_c(int i) { return i==2 || i==3; }
inline bool uses_lambda(int i) { return i==2; }
inline bool sturmian_bit(int k) {
  constexpr double a=0.61803398874989484820458683436563812;
  return std::floor((k+1)*a)>std::floor(k*a);
}
inline Result evaluate(int index,C pixel,C c,double lambda,int iterations,double bailout) {
  Result o; C z=pixel;
  const int limit=twenty_common::limit(iterations);
  const double bail=twenty_common::cutoff(bailout);
  if(index==0) {
    // Exact Sierpinski inverse on the equilateral triangle: barycentric
    // coordinate >= 1/2 selects its corresponding corner; central gap exits.
    for(int k=0;k<limit;++k) {
      if(!twenty_common::finite(z)) {o.escaped=true;o.iterations=k;break;}
      const double g=z.imag()/root3half,b=z.real()-g/2.,a=1.-b-g;
      constexpr double eps=1e-13;
      if(a < -eps || b < -eps || g < -eps) {o.escaped=true;o.iterations=k;break;}
      const double mx=std::max({a,b,g});
      if(mx < .5-eps) {o.escaped=true;o.iterations=k;break;}
      const C vertex=mx==a?C(0.,0.):mx==b?C(1.,0.):C(.5,root3half);
      o.trap=std::min(o.trap,std::abs(z-vertex));
      z=2.*z-vertex;o.iterations=k+1;
    }
  } else if(index==1) {
    // Four inverse branches of the Cartesian product of middle-thirds Cantor
    // sets. The bounded square is invariant under each forward contraction.
    for(int k=0;k<limit;++k) {
      if(!twenty_common::finite(z) || std::max(std::abs(z.real()),std::abs(z.imag()))>1.) {
        o.escaped=true;o.iterations=k;break;
      }
      const C digit(z.real()>=0.?1.:-1.,z.imag()>=0.?1.:-1.);
      o.trap=std::min(o.trap,std::abs(z));
      z=3.*z-2.*digit;o.iterations=k+1;
    }
  } else if(index==2 || index==3) {
    for(int k=0;k<limit;++k) {
      if(!twenty_common::finite(z) || std::abs(z)>bail) {o.escaped=true;o.iterations=k;break;}
      o.trap=std::min(o.trap,std::abs(z));
      if(index==2) z=z*z*z+c+lambda*(sturmian_bit(k)?1.:-1.);
      else {const C t=z.real()>=0.?z:std::conj(z);z=t*t*t+c;}
      o.iterations=k+1;
    }
  } else if(index==4) {
    // Gaussian nearest-integer continued-fraction itinerary. This is a finite
    // symbolic display, not convergence to a root or a certified digit result.
    // Record the first 24 rounded complex quotients in a bounded rolling hash;
    // an approximately zero remainder receives a distinct zero field value.
    o.field=true;std::uint64_t h=1469598103934665603ull;bool terminated=false;
    for(int k=0;k<limit;++k) {
      if(!twenty_common::finite(z) || std::abs(z)<1e-12) {terminated=true;o.iterations=k;break;}
      const C u=1./z;
      if(!twenty_common::finite(u) || std::abs(u.real())>1e14 || std::abs(u.imag())>1e14) {
        terminated=true;o.iterations=k;break;
      }
      const double ar=std::round(u.real()),ai=std::round(u.imag());
      if(k<24) {
        const auto a=static_cast<std::int64_t>(ar), b=static_cast<std::int64_t>(ai);
        h=(h^static_cast<std::uint64_t>(a))*1099511628211ull;
        h=(h^static_cast<std::uint64_t>(b))*1099511628211ull;
      }
      z=u-C(ar,ai);o.iterations=k+1;
    }
    o.value=terminated ? 0. : .08+.84*double(h & 0xffffffu)/16777215.;
  } else { o.pole=true; }
  o.final_z=z;return o;
}
}
