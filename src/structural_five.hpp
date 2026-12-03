#pragma once
// Six finite dynamical visualizations: no theorem or original infinite-model
// identification is implied. All arithmetic here is floating point.
#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>

namespace structural_five {
using C = std::complex<double>;
constexpr int count=6;
constexpr double pi=3.141592653589793238462643383279502884;
struct Result {
  int iterations=0, basin=-1;
  bool escaped=false, converged=false, pole=false;
  C final_z=0.;
  double trap=1e12;
};
inline bool is_newton(int) { return false; }
inline bool finite(C z) { return std::isfinite(z.real()) && std::isfinite(z.imag()); }

// Rational transfer polynomial: numerator and denominator share a common
// scale after independent accumulation, avoiding catastrophic overflow for
// input outside the normal rendered window. Return false at a numerical pole.
inline bool ktheta_transfer(C z,C &r) {
  C n=1.,d=1.;
  for(int j=9;j<=40;++j) n*=1.+z/double(j*j);
  const C a=1.+z/4.,b=1.+z/9.;
  const C a2=a*a,a3=a2*a,b2=b*b,b3=b2*b;
  d=(1.+z)*(a3*a3)*(b3*b3);
  if(!finite(n) || !finite(d)) return false;
  const double scale=std::max(std::abs(n),std::abs(d));
  if(!(scale>0.) || !std::isfinite(scale)) return false;
  n/=scale;d/=scale;
  const C den=n+d;
  if(!finite(den) || std::abs(den)<1e-12) return false;
  r=(n-d)/den;
  return finite(r);
}

// Stateless steps only: the trace map, projective map, reciprocal memory and
// substitution dynamics require additional state. Do not use step() to draw
// orbit traces for them.
inline bool step(int index,C z,C c,double lambda,C &next) {
  if(index==4) {
    C r;if(!ktheta_transfer(z,r)) return false;
    next=z*z+c+lambda*z*r;
  } else if(index==5) {
    const C a0(1./6.,1./6.),a1(1./6.,-1./6.),t=1.-a1;
    next=std::abs(z)<=std::abs(z-t) ? z/a0 : (z-t)/a1;
  } else return false;
  return finite(next);
}

// Projective point (p:q), normalized by its largest coordinate. The chordal
// distance remains meaningful at q=0; infinity is not a pole in CP1.
inline bool normalize(C &p,C &q) {
  const double s=std::max(std::abs(p),std::abs(q));
  if(!(s>1e-14) || !std::isfinite(s)) return false;
  p/=s;q/=s;return finite(p) && finite(q);
}
inline double chordal(C p,C q,C r,C s) {
  const double den=std::hypot(std::abs(p),std::abs(q))*std::hypot(std::abs(r),std::abs(s));
  return den>0. ? std::abs(p*s-q*r)/den : std::numeric_limits<double>::infinity();
}
inline C coordinate(C p,C q) {
  return std::abs(q)>1e-12 ? p/q : C(1e12,0.);
}
inline int projective_colour(C p,C q,bool period_two) {
  // Phase bins are visual labels, not certified distinct attracting cycles.
  if(std::abs(q)<1e-10) return period_two ? 12 : 0;
  const double phase=std::arg(p/q);
  int bin=int(std::floor(12.*(phase+pi)/(2.*pi)));
  bin=std::max(0,std::min(11,bin));
  return bin+(period_two ? 12 : 0);
}

inline Result evaluate(int index,C pixel,C c,double lambda,int iterations,double bailout) {
  Result out;
  const int limit=std::max(1,std::min(4096,iterations));
  const double bail=std::max(2.,std::min(1000.,bailout));
  if(index==0) {
    // Fibonacci spectral slice: the trace-map invariant
    // x*x+y*y+z*z-2*x*y*z-1 equals c*c/4 initially and is preserved.
    // The max norm is only a finite threshold visualization.
    C x=pixel,y=pixel-c/2.,z=2.*x*y-1.;
    for(int k=0;k<limit;++k) {
      const double size=std::max({std::abs(x),std::abs(y),std::abs(z)});
      if(!finite(x)||!finite(y)||!finite(z)||!std::isfinite(size)||size>bail) {
        out.escaped=true;out.iterations=k;break;
      }
      out.trap=std::min(out.trap,std::abs(x));
      const C nx=2.*x*y-z; z=y;y=x;x=nx;out.iterations=k+1;
    }
    out.final_z=x;return out;
  }
  if(index==1) {
    C p=pixel,q=1.,previous_p=0.,previous_q=0.;
    bool have_previous=false;
    if(!normalize(p,q)) {out.pole=true;out.final_z=pixel;return out;}
    for(int k=0;k<limit;++k) {
      const C p2=p*p,q2=q*q;
      C np=p2+c*q2,nq=p2+(1.+lambda)*q2;
      if(!normalize(np,nq)) {out.pole=true;out.iterations=k;break;}
      const double d1=chordal(np,nq,p,q);
      const double d2=have_previous ? chordal(np,nq,previous_p,previous_q) : 1.;
      out.trap=std::min(out.trap,std::min(d1,d2));
      const bool fixed=d1<1e-8, two=!fixed && have_previous && d2<1e-8;
      if(fixed || two) {
        p=np;q=nq;out.converged=true;out.basin=projective_colour(p,q,two);
        out.iterations=k+1;break;
      }
      previous_p=p;previous_q=q;have_previous=true;p=np;q=nq;out.iterations=k+1;
    }
    out.final_z=coordinate(p,q);return out;
  }
  if(index==2) {
    // A genuinely carried second state; both updates read the old pair.
    C z=pixel,h=0.;
    for(int k=0;k<limit;++k) {
      if(!finite(z)||!finite(h)||std::max(std::abs(z),std::abs(h))>bail) {
        out.escaped=true;out.iterations=k;break;
      }
      out.trap=std::min(out.trap,std::abs(z));
      const C den=1.+h;
      if(std::abs(den)<1e-12) {out.pole=true;out.iterations=k;break;}
      const C nz=z*z+c+lambda*h,nh=z/den;
      if(!finite(nz)||!finite(nh)) {out.pole=true;out.iterations=k;break;}
      z=nz;h=nh;out.iterations=k+1;
    }
    out.final_z=z;return out;
  }
  if(index==3) {
    // Thue-Morse parity, computed in portable integer code.
    C z=pixel;
    for(int k=0;k<limit;++k) {
      if(!finite(z)||std::abs(z)>bail) {out.escaped=true;out.iterations=k;break;}
      out.trap=std::min(out.trap,std::abs(z));
      unsigned n=static_cast<unsigned>(k),bit=0;
      while(n){bit^=(n&1u);n>>=1u;}
      const C t=bit?std::conj(z):z;
      z=t*t+c;out.iterations=k+1;
    }
    out.final_z=z;return out;
  }
  if(index==4 || index==5) {
    C z=pixel;
    // The inverse IFS has a mathematically sufficient 6/5 threshold; for
    // the rational transfer the regular image cutoff is merely a heuristic.
    const double threshold=index==5 ? 1.2 : bail;
    for(int k=0;k<limit;++k) {
      if(!finite(z)||std::abs(z)>threshold) {out.escaped=true;out.iterations=k;break;}
      out.trap=std::min(out.trap,std::abs(z));
      C next;
      if(!step(index,z,c,lambda,next)) {out.pole=true;out.iterations=k;break;}
      z=next;out.iterations=k+1;
    }
    out.final_z=z;return out;
  }
  out.pole=true;out.final_z=pixel;return out;
}
} // namespace structural_five
