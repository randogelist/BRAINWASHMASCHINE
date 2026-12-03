#pragma once
// Ten exploratory dynamical systems. The xi jet uses floating coefficients,
// and every rendering is a finite numerical experiment, not a proof.
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <limits>

namespace new_ten {
using C = std::complex<double>;
constexpr int count = 10;
constexpr double pi = 3.141592653589793238462643383279502884;
struct Result {
  int iterations=0, basin=-1;
  bool escaped=false, converged=false, pole=false;
  C final_z=0.;
  double trap=1e12;
};
inline bool is_newton(int index) { return index==2 || index==5; }
inline bool finite(C z) { return std::isfinite(z.real()) && std::isfinite(z.imag()); }
// Refuse near-zero divisors explicitly: these pixels are marked as singular.
inline bool quotient(C a,C b,C &out) {
  if(!finite(a) || !finite(b) || std::abs(b)<1e-12) return false;
  out=a/b;
  return finite(out);
}
inline bool moment_resolvent(C z,C &out) {
  out=0.;
  for(int j=1;j<=3;++j) {
    const double x=double(j);
    const double weight=1./(x*x*x*x*x);
    C q;
    if(!quotient(C(weight,0.),1.-z/x,q)) return false;
    out+=q;
  }
  return finite(out);
}
// Stable Cauchy-Binet expansion of S0*S2-S1*S1 and derivative.
inline bool hankel(C z,C &f,C &df) {
  f=0.;df=0.;
  for(int i=1;i<=4;++i) for(int j=i+1;j<=4;++j) {
    const double x=1./double(i), y=1./double(j);
    const double wi=x*x*x*x*x, wj=y*y*y*y*y;
    const C a=1.-x*z, b=1.-y*z;
    C value, ia, ib;
    if(!quotient(C(wi*wj*(x-y)*(x-y),0.),a*b,value) ||
       !quotient(C(x,0.),a,ia) || !quotient(C(y,0.),b,ib)) return false;
    f+=value; df+=value*(ia+ib);
  }
  return finite(f) && finite(df);
}
// Q(w)=Theta(200w)/Theta(0), truncated to N=6. Coefficients are numerical
// approximations of actual xi derivatives, not certified intervals.
inline void xi_jet(C z,C &f,C &df) {
  constexpr double a[7]={1.0,4.6209986230837963,9.9333621515657704,
    13.394821023879601,12.849115873669939,9.4084344256955763,5.5031005525728993};
  f=a[6];df=0.;
  for(int k=5;k>=0;--k) {df=df*z+f;f=f*z+a[k];}
}
inline int nearest_hankel_root(C z) {
  constexpr double r[2]={2.72174641985,3.85114096881};
  return std::abs(z-C(r[0],0.)) < std::abs(z-C(r[1],0.)) ? 0 : 1;
}
inline int nearest_xi_root(C z) {
  static const C roots[6]={{.12274877,1.00785647},{.12274877,-1.00785647},
    {-.41089619,.57570982},{-.41089619,-.57570982},
    {-.56668291,.17672821},{-.56668291,-.17672821}};
  int best=0;double dist=std::abs(z-roots[0]);
  for(int k=1;k<6;++k) {const double d=std::abs(z-roots[k]);
    if(d<dist){best=k;dist=d;}}
  return best;
}
// Returns false at a pole or undefined numerical operation. Lambda is the
// user-controlled perturbation amplitude, and c is fixed for Julia views.
inline bool step(int index,C z,C c,double lambda,C &next) {
  C q;
  switch(index) {
    case 0:
    case 1: {
      const C t=index==1 ? std::conj(z):z;
      if(!moment_resolvent(t,q)) return false;
      constexpr double r0=1.+1./32.+1./243.;
      next=t*t+c+lambda*(q-r0);break;
    }
    case 2: {
      C f,df,delta;
      if(!hankel(z,f,df) || !quotient(f,df,delta)) return false;
      next=z-delta;break;
    }
    case 3: {
      constexpr double a=781./248832., b=5971./24992.;
      const C numerator=1.-b*z;
      const C denominator=(1.-z/32.)*numerator-a*z*z;
      if(!quotient(numerator-denominator,denominator,q)) return false;
      next=z*z+c+lambda*q;break;
    }
    case 4: {
      constexpr double a=32./243., b=32./3125.;
      const C denominator=(1.-z)*(1.-a*z)*(1.-b*z);
      if(!quotient(1.-denominator,denominator,q)) return false;
      next=z*z+c+lambda*z*q;break;
    }
    case 5: {
      C f,df,delta;xi_jet(z,f,df);
      if(!quotient(f,df,delta)) return false;
      next=z-delta;break;
    }
    case 6: {
      const double x=z.real(),y=z.imag();
      const double g=std::max(0.,(4.*x*x-y*y)/(1.+x*x+y*y));
      next=z*z+c+lambda*g;break;
    }
    case 7: {
      C a,b;
      if(!quotient(1.,z-std::log(2.),a) || !quotient(1.,z-std::log(3.),b)) return false;
      next=z*z+c+lambda*.5*(a+b);break;
    }
    case 8: {
      const C z2=z*z,z3=z2*z,z5=z3*z2,z6=z3*z3;
      const C m=z-z2-z3-z5+z6;
      next=z2+c+lambda*z*m;break;
    }
    case 9: {
      // Explicit example bits b0..b5 = 110100; B(z)=1+z+z^3.
      const C z2=z*z,z3=z2*z,z6=z3*z3;
      if(!quotient(z*(1.+z+z3),1.+z6,q)) return false;
      next=z2+c+lambda*q;break;
    }
    default:return false;
  }
  return finite(next);
}
inline Result evaluate(int index,C pixel,C c,double lambda,int iterations,double bailout) {
  Result out;C z=pixel;
  const int limit=std::max(1,std::min(iterations,4096));
  // Newton iterations need a larger cutoff than escape-time experiments.
  const double bail=is_newton(index)?2e4:std::max(2.,bailout);
  for(int n=0;n<limit;++n) {
    // Crossing the threshold is a finite-time display classification for the
    // escape-time modes. In Newton modes large values may return to a root,
    // so leave those pixels unresolved when the numerical cutoff is reached.
    if(!finite(z) || std::abs(z)>bail) {
      out.iterations=n;out.escaped=!is_newton(index);break;
    }
    out.trap=std::min(out.trap,std::abs(z));
    if(is_newton(index)) {
      C f,df;
      if(index==2) {
        if(!hankel(z,f,df)) {out.pole=true;out.iterations=n;break;}
      } else xi_jet(z,f,df);
      const double d=std::abs(df);
      if(finite(f) && finite(df) && d>1e-12 && std::abs(f)<1e-8 &&
         std::abs(f/df)<1e-8*(1.+std::abs(z))) {
        const int basin=index==2?nearest_hankel_root(z):nearest_xi_root(z);
        // A small Newton step alone is not a root certificate. Require the
        // numerically converged point to lie near the relevant finite root.
        static const C hankel_roots[2]={{2.72174641985,0.},{3.85114096881,0.}};
        static const C xi_roots[6]={{.12274877,1.00785647},{.12274877,-1.00785647},
          {-.41089619,.57570982},{-.41089619,-.57570982},
          {-.56668291,.17672821},{-.56668291,-.17672821}};
        const C target=index==2?hankel_roots[basin]:xi_roots[basin];
        if(std::abs(z-target)<1e-5) {
          out.iterations=n;out.converged=true;out.basin=basin;break;
        }
      }
    }
    C next;
    if(!step(index,z,c,lambda,next)) {out.iterations=n;out.pole=true;break;}
    z=next;out.iterations=n+1;
  }
  out.final_z=z;
  return out;
}
} // namespace new_ten
