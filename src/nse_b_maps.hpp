#pragma once
// B-shear inspired finite numerical portraits. Classifications are finite.
#include "twenty_common.hpp"
#include <array>
#include <complex>
#include <cmath>
#include <algorithm>

namespace nse_b_maps {
using C=twenty_common::C;
using Result=twenty_common::Result;
constexpr double rho=0.367879441171442321595523770161460867;
constexpr double pi=3.141592653589793238462643383279502884;
inline bool finite(C z) {return twenty_common::finite(z);}
inline bool uses_c(int i) {return i>=4 && i<=6;}
inline bool uses_lambda(int i) {return i==0 || i==1 || i==5;}
inline int basin(C z) {return std::clamp(int(std::floor(12.*(std::arg(z)+pi)/(2.*pi))),0,11);}
inline bool inverse_digit(double v,double r,double& out) {
  if(!(v>=0. && v<=1.)||!(r>0. && r<.5)) return false;
  if(v<=r) {out=v/r; return true;}
  if(v>=1.-r) {out=(v-(1.-r))/r; return true;}
  return false;
}
inline Result spectral(C pixel,double kappa,int iterations,bool transported) {
  Result out; C z=pixel;
  kappa=std::clamp(kappa,0.,2.);
  if(transported) {
    // beta=1, t=kappa. Exact flow is an absolutely convergent Fourier series;
    // 64 terms bound the omitted displacement by sum_{k>64}e^-k/k^2.
    double shift=0.;
    for(int k=1;k<=64;++k) {
      double k2=double(k)*k;
      shift+=std::exp(-double(k))*(-std::expm1(-kappa*k2))/k2 *std::cos(2.*pi*k*pixel.imag());
    }
    z=C(pixel.real()-shift,pixel.imag());
  }
  for(int n=0;n<twenty_common::limit(iterations);++n) {
    // Transported mode starts from the t=0 Cantor set.
    const double r=std::exp(-1.-(transported?0.:kappa*(2.*n+1.)));
    if(r<1e-14) break; // unresolved at representable scale
    double x,y;
    if(!inverse_digit(z.real(),r,x)||!inverse_digit(z.imag(),r,y)) {out.escaped=true;out.iterations=n;break;}
    z=C(x,y);out.iterations=n+1;out.trap=std::min(out.trap,std::abs(z-C(.5,.5)));
  }
  out.final_z=z;return out;
}
inline bool rational(C z,C& r) {
  if(std::abs(z-rho)<1e-12 || std::abs(1.-rho*z)<1e-12) return false;
  r=.5*(rho*z/(1.-rho*z)+rho/(z-rho));return finite(r);
}
inline C shear_newton(C z) {
  const C num=(z*z-2.*rho*z+1.)*(1.-rho*z)*(z-rho);
  return z-num/((1.-rho*rho)*(z*z-1.));
}
inline const std::array<double,25>& borel_coefficients() {
  // x=4 beta xi; B_N(x)=sum_{m<=24} (-x)^m J_m/(4^m (m!)^2).
  // J_m is approximated by the explicit k=1..256 finite moment sum.
  static const std::array<double,25> coeff=[] {
    std::array<double,25> a{};
    for(int k=1;k<=256;++k) {
      double term=std::exp(-double(k));
      for(int m=0;m<=24;++m) {
        a[m]+=(m&1)?-term:term;
        if(m<24) {const double p=double(m+1);term*=double(k)*k/(4.*p*p);}
      }
    }
    return a;
  }();
  return coeff;
}
inline void borel_polynomial(C z,C& f,C& df) {
  const auto& a=borel_coefficients(); f=a[24];df=0.;
  for(int m=23;m>=0;--m) {df=df*z+f;f=f*z+a[m];}
}
inline bool rt24(C z,double kappa,C& r) {
  if(!finite(z)||std::abs(z)<1e-12)return false;
  C zp=1.,zn=1., inv=1./z;r=0.;
  for(int k=1;k<=24;++k) {
    zp*=z;zn*=inv;
    if(!finite(zp)||!finite(zn))return false;
    const double coeff=std::exp(-double(k)-kappa*double(k)*k);
    r+=.5*coeff*(zp+zn);
    if(!finite(r))return false;
  }
  return true;
}
inline Result evaluate(int i,C pixel,C c,double lambda,int iterations,double bailout) {
  Result out;
  if(i<0||i>=8){out.pole=true;out.final_z=pixel;return out;}
  if(i==0||i==1)return spectral(pixel,lambda,iterations,i==1);
  C z=pixel;
  const int limit=twenty_common::limit(iterations);
  const double cap=(i==4||i==5)?4.:((i==6)?8.:twenty_common::cutoff(bailout));
  const C rootp(rho,std::sqrt(1.-rho*rho)),rootm=std::conj(rootp);
  for(int n=0;n<limit;++n) {
    if(!finite(z)||std::abs(z)>cap){out.escaped=true;out.iterations=n;break;}
    out.trap=std::min(out.trap,std::abs(z));
    C next=0.;
    if(i==2) {
      if(std::abs(z-rootp)<1e-7||std::abs(z-rootm)<1e-7) {
        out.converged=true;out.basin=std::abs(z-rootp)<std::abs(z-rootm)?0:1;out.iterations=n;break;
      }
      if(std::abs(z*z-1.)<1e-12){out.pole=true;out.iterations=n;break;}
      next=shear_newton(z);
    } else if(i==3) {
      // H(w)=R(exp w); H/H' rational in exp w, with removable H poles.
      if(std::abs(z.real())>300.){out.escaped=true;out.iterations=n;break;}
      const C e=std::exp(z);
      if(std::abs(e-rootp)<1e-7||std::abs(e-rootm)<1e-7) {
        out.converged=true;out.basin=std::abs(e-rootp)<std::abs(e-rootm)?0:1;out.iterations=n;break;
      }
      if(std::abs(e)<1e-12 || std::abs(e*e-1.)<1e-12){out.pole=true;out.iterations=n;break;}
      const C diff=(e*e-2.*rho*e+1.)*(1.-rho*e)*(e-rho)/((1.-rho*rho)*(e*e-1.)*e);
      next=z-diff;
    } else if(i==4||i==5) {
      C r;const double kappa=std::clamp(lambda,0.,2.);
      const bool ok=(i==4||kappa==0.)?rational(z,r):rt24(z,kappa,r);
      if(!ok){out.pole=true;out.iterations=n;break;}
      next=25.+c+r;
    } else if(i==6) {
      const C den=1.+rho*rho-rho*z;
      if(std::abs(den)<1e-12){out.pole=true;out.iterations=n;break;}
      const C m=25.+c+.5*rho*(z-2.*rho)/den;
      if(std::abs(m)<1e-12){out.pole=true;out.iterations=n;break;}
      next=m+1./m;
    } else {
      C f,df;borel_polynomial(z,f,df);
      if(!finite(f)||!finite(df)){out.escaped=true;out.iterations=n;break;}
      if(std::abs(f)<1e-8 && std::abs(df)>1e-12 && std::abs(f/df)<1e-6) {
        out.converged=true;out.basin=basin(z);out.iterations=n;break;
      }
      if(std::abs(df)<1e-12){out.pole=true;out.iterations=n;break;}
      next=z-f/df;
    }
    if(!finite(next)){out.escaped=true;out.iterations=n+1;break;}
    z=next;out.iterations=n+1;
  }
  out.final_z=z;return out;
}
} // namespace nse_b_maps
