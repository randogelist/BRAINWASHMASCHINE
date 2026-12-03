#pragma once
// Exploratory complex maps derived from the NSE-B Fourier-shear generator.
// The heat modes use a finite sum with a per-orbit-point tail test; numerical
// cutoffs do not prove a pole or any statement about Navier--Stokes.
#include "twenty_common.hpp"
#include "a48_spec.hpp"
#include "nse_b_cross_transport.hpp"
#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>

namespace nse_b_next {
using C=twenty_common::C;
using Result=twenty_common::Result;
constexpr double pi=3.141592653589793238462643383279502884;
inline constexpr a48_common::Spec specs[10]={
 {"B Heat-Jet Pole", "z^2+c+s H_a(z)", 0.,0.,4.,.22,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,-.16,.19,1},
 {"B Logarithmic Jet", "z^2+c+s (L^2 R_a)/(L R_a)", 0.,0.,4.,.12,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,-.16,.19,1},
 {"B Schwarzian Gate", "z^2+c-6(s+i t)/(z^2-1)^2", 0.,0.,4.,.1,100,true,true,true,true,false,"Imaginary coupling",-2.,2.,0.,-.2,.6,1},
 {"B Reciprocal Cayley", "z (1+s L R_a)/(1-s L R_a)", 0.,0.,4.,.6,100,false,false,true,true,false,"Fourier decay t",.25,2.5,1.,0.,0.,1},
 {"B Moving Reciprocal Poles", "z+s/(R_a(z)-R_a(c))", 0.,0.,5.,.08,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,-.22,.34,1},
 {"B Quotient Jet", "z^2+c+s (L R_a)^2 in z+1/z", 0.,0.,5.,.4,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,-.16,.19,1},
 {"B Heat Variance", "z^2+c+s (U L^4 U-(L^2 U)^2)/U^2", 0.,0.,4.,.25,80,true,true,true,true,false,"Heat time kappa",.10,2.5,.5,-.16,.19,1},
 {"B Two-Time Gram", "z^2+c+s (U_1 U_3-U_2^2)/(U_1 U_3+U_2^2)", 0.,0.,4.,.6,80,true,true,true,true,false,"Heat time kappa",.10,2.5,.5,-.16,.19,1},
 {"B Tricorn Shear", "conj(z)^2+c+s conj(R_a(z))", 0.,0.,4.,-.4,100,true,true,true,true,false,"Fourier decay t",.25,2.5,1.,.2,.3,1},
 {"B Crossed Shear", "x'=x+s D(y); y'=y+s D(x') mod 1", .5,.5,1.2,1.5,100,false,false,true,true,false,"Heat time kappa",.0,2.5,.5,0.,0.,1}
};
inline bool finite(C z) { return twenty_common::finite(z); }
inline bool closeDen(C z) { return std::abs(z)<1e-12; }
inline bool rational(C z,double a,C& out) {
  const C d1=1.-a*z,d2=z-a;
  if(closeDen(d1)||closeDen(d2))return false;
  out=.5*(a*z/d1+a/d2);return finite(out);
}
inline bool heatJet(C z,double a,C& out) {
  const C d1=1.-a*z,d2=z-a;
  if(closeDen(d1)||closeDen(d2))return false;
  out=-.5*(a*z*(1.+a*z)/(d1*d1*d1)+a*z*(z+a)/(d2*d2*d2));
  return finite(out);
}
inline bool logJet(C z,double a,C& out) {
  const C d1=1.-a*z,d2=z-a,q=z*z-1.;
  if(closeDen(d1)||closeDen(d2)||closeDen(q))return false;
  out=(z*z+1.)/q+2.*a*q/(d1*d2);return finite(out);
}
// Fixed 128-mode maximum plus an exact-series absolute tail bound for U,
// L^2 U and L^4 U (the latter dominates for k>=1). The bound does not
// certify floating-point rounding or cancellation. The numerical test
// avoids unstable direct powers z^k or z^-k. No universal relative-error
// claim is made when cancellation occurs; such denominators are rejected.
struct Heat {
  C u=0., l2=0., l4=0.;
  double abs_u=0., abs_l4=0., tail=std::numeric_limits<double>::infinity();
  int terms=0;
};
inline bool heat(C z,double kappa,Heat& h) {
  h=Heat{};
  const double rad=std::abs(z);
  if(!finite(z)||!std::isfinite(kappa)||kappa<.1||!(rad>0.)||!std::isfinite(rad))return false;
  const double lr=std::log(rad);
  if(std::abs(lr)-1.-kappa>680.)return false;
  const C rotation=z/rad;
  C unit=rotation;
  double ep=-1.-kappa+lr,en=-1.-kappa-lr;
  const double first=std::exp(-1.-kappa),firstRatio=std::exp(-1.-3.*kappa);
  double ap=first*rad,an=first/rad;
  double rp=firstRatio*rad,rn=firstRatio/rad;
  const double ratioStep=std::exp(-2.*kappa);
  for(int k=1;k<=128;++k) {
    const double kd=double(k);
    if(std::max(ep,en)>680.)return false;
    const C term=.5*(ap*unit+an*std::conj(unit));
    const double k2=kd*kd,k4=k2*k2;
    h.u+=term;h.l2+=k2*term;h.l4+=k4*term;
    h.abs_u+=.5*(ap+an);h.abs_l4+=.5*(ap+an)*k4;h.terms=k;
    if(!finite(h.u)||!finite(h.l2)||!finite(h.l4)||!std::isfinite(h.abs_l4))return false;
    if(k>=12 && (k%4)==0) {
      const double n=kd+1.;
      const double next=-n-kappa*n*n+n*std::abs(lr)+4.*std::log(n);
      const double logRatio=-1.-kappa*(2.*n+1.)+std::abs(lr)+4.*std::log((n+1.)/n);
      if(logRatio<0.) {
        const double ratio=std::exp(logRatio);
        const double logTail=next-std::log1p(-ratio);
        if(logTail<std::log(1e-13*std::max(1.,h.abs_u))) {
          h.tail=std::exp(logTail);return true;
        }
      }
    }
    // The Gaussian-mode ratio itself changes geometrically by exp(-2kappa).
    // Log guards detect growing modes before a floating-point multiply overflows.
    ep+=-1.-kappa*(2.*kd+1.)+lr;
    en+=-1.-kappa*(2.*kd+1.)-lr;
    if(std::max(ep,en)>680.)return false;
    ap*=rp;an*=rn;rp*=ratioStep;rn*=ratioStep;unit*=rotation;
  }
  return false; // tail not resolved to tolerance within 128 terms
}
inline Result evaluate(int i,C pixel,C selected_c,bool julia,double strength,double shape,int iterations,double bailout,double prepared_a=-1.) {
  if(i==9)return nse_b_cross_transport::evaluate(pixel,strength,shape,iterations,bailout);
  Result out;
  const C c=julia?selected_c:pixel;
  C z=(julia||i==3)?pixel:(i==4?C(.13,.31):(i==6||i==7)?C(1.,0.):C(0.,0.));
  out.final_z=z;
  if(i<0||i>=9||!finite(z)||!finite(c)||!std::isfinite(strength)||!std::isfinite(shape)) {out.cutoff=true;return out;}
  const double a=(std::isfinite(prepared_a)&&prepared_a>0.&&prepared_a<1.)?prepared_a:std::exp(-std::clamp(shape,.25,2.5));
  const double kappa=std::clamp(shape,.1,2.5);
  const int count=twenty_common::limit(iterations);
  const double cap=twenty_common::cutoff(bailout);
  if(i==4 && strength!=0. && (closeDen(1.-a*c)||closeDen(c-a))) {out.cutoff=true;return out;}
  double logGrowth=0.;int growthCount=0;bool growthValid=true;
  for(int n=0;n<count;++n) {
    out.iterations=n;
    if(!finite(z)) {out.cutoff=true;break;}
    if(std::abs(z)>cap) {out.escaped=true;break;}
    out.trap=std::min(out.trap,std::abs(z));
    C next=0.,v=0.;
    if(strength==0. && (i!=2 || shape==0.)) {
      if(i==3||i==4)next=z;
      else if(i==8)next=std::conj(z)*std::conj(z)+c;
      else next=z*z+c;
    } else if(i==0) {
      if(!heatJet(z,a,v)) {out.pole=true;break;}
      next=z*z+c+strength*v;
    } else if(i==1) {
      if(!logJet(z,a,v)) {out.pole=true;break;}
      next=z*z+c+strength*v;
    } else if(i==2) {
      const C d=z*z-1.;if(closeDen(d)){out.pole=true;break;}
      next=z*z+c-6.*C(strength,shape)/(d*d);
    } else if(i==3) {
      // Polynomial continuation removes both original poles of R.
      const C d1=1.-a*z,d2=z-a,A=d1*d1*d2*d2;
      const C B=.5*a*z*(d2*d2-d1*d1), den=A-strength*B;
      if(std::abs(den)<1e-14*(1.+std::abs(A)+std::abs(strength*B))) {out.cutoff=true;break;}
      next=z*(A+strength*B)/den;
      const C D=d1*d2,Dp=1.+a*a-2.*a*z,Ap=2.*D*Dp;
      const C Bp=.5*a*(1.-a*a)*(3.*z*z-1.);
      const C deriv=(A+strength*B)/den+2.*strength*z*(Bp*A-B*Ap)/(den*den);
      const double mag=std::abs(deriv);
      if(std::isfinite(mag)) {logGrowth+=std::log(std::max(mag,1e-300));++growthCount;}
      else growthValid=false;
    } else if(i==4) {
      // R(z)-R(c) = a(1-a^2)(z-c)(zc-1)/(2D(z)D(c));
      // the original R(z) poles are removable for admissible c.
      const C den=(z-c)*(z*c-1.);
      if(closeDen(den)){out.pole=true;break;}
      const C dz=(1.-a*z)*(z-a),dc=(1.-a*c)*(c-a);
      next=z+2.*strength*dz*dc/(a*(1.-a*a)*den);
      const C dzp=1.+a*a-2.*a*z,denp=2.*z*c-1.-c*c;
      const C deriv=1.+2.*strength*dc*(dzp*den-dz*denp)/(a*(1.-a*a)*den*den);
      const double mag=std::abs(deriv);
      if(std::isfinite(mag)) {logGrowth+=std::log(std::max(mag,1e-300));++growthCount;}
      else growthValid=false;
    } else if(i==5) {
      const C d=1.+a*a-a*z;
      if(closeDen(d)){out.pole=true;break;}
      const C factor=a*(1.-a*a)/(2.*d*d);
      next=z*z+c+strength*(z*z-4.)*factor*factor;
    } else if(i==6||i==7) {
      Heat h1,h2,h3;
      if(!heat(z,kappa,h1)) {out.cutoff=true;break;}
      if(i==6) {
        if(std::abs(h1.u)<=1e-12*std::max(1.,h1.abs_u)+10.*h1.tail) {out.cutoff=true;break;}
        const C x=h1.l2/h1.u;
        v=h1.l4/h1.u-x*x;
      } else {
        if(!heat(z,2.*kappa,h2)||!heat(z,3.*kappa,h3)) {out.cutoff=true;break;}
        // Scale before products, so large individually finite values cannot overflow.
        const double scale=std::max({std::abs(h1.u),std::abs(h2.u),std::abs(h3.u)});
        if(!(scale>0.)||!std::isfinite(scale)) {out.cutoff=true;break;}
        const C aa=(h1.u/scale)*(h3.u/scale), bb=(h2.u/scale)*(h2.u/scale), den=aa+bb;
        const double e1=h1.tail/scale,e2=h2.tail/scale,e3=h3.tail/scale;
        const double uncertainty=e1*(std::abs(h3.u)/scale)+e3*(std::abs(h1.u)/scale)+e1*e3+
            2.*e2*(std::abs(h2.u)/scale)+e2*e2;
        if(!std::isfinite(uncertainty)||std::abs(den)<=1e-12*(std::abs(aa)+std::abs(bb)+1e-30)+10.*uncertainty) {out.cutoff=true;break;}
        v=(aa-bb)/den;
      }
      if(!finite(v)) {out.cutoff=true;break;}
      next=z*z+c+strength*v;
    } else {
      if(!rational(z,a,v)) {out.pole=true;break;}
      const C zz=std::conj(z);next=zz*zz+c+strength*std::conj(v);
    }
    if(!finite(next)) {out.cutoff=true;out.iterations=n+1;break;}
    z=next;out.iterations=n+1;
  }
  out.final_z=z;
  // Escape and pole colors retain their classification. For bounded Cayley
  // and moving-pole orbits, use finite-time tangent growth rather than a
  // uniform nonescaping color; it is not an asymptotic chaos certificate.
  if((i==3||i==4)&&!out.escaped&&!out.pole&&!out.cutoff&&growthValid) {
    out.field=true;
    out.value=.5+.5*std::tanh(3.*logGrowth/double(std::max(1,growthCount)));
  }
  return out;
}
} // namespace nse_b_next
