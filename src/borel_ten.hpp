#pragma once
// Synthetic iterations of A-profile jet identities. Iteration is not NSE time.
#include "twenty_common.hpp"
#include "a_fourier_stream.hpp"
#include "borel_kernels.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace borel_ten {
using C=twenty_common::C;
using Result=twenty_common::Result;
constexpr double pi=3.1415926535897932384626433832795;
inline bool finite(C z){return twenty_common::finite(z);}
inline bool tiny(C z){return std::abs(z)<1e-13;}
inline bool dual(int i){return i!=0 && i!=6;}
inline bool uses_c(int i){return dual(i);}
inline bool uses_lambda(int i){return i==1 || i==2 || i==3 || i==5 || i==8 || i==9;}
inline int degree(double a){return int(std::lround(std::clamp(a,2.,8.)));}
inline int phase(C z){return a_fourier_stream::phase_bin(z);}

// H and derivative: near 0 use its convergent Taylor expansion to avoid
// subtracting two nearly equal exponentials; continuation is meromorphic.
inline bool jet_generator(C z,C& h,C& dh){
 if(!finite(z) || std::abs(z-C(1.))<1e-13 || z.real()>80.)return false;
 if(std::abs(z)<.1){
   C power=1.,previous_power=1.;h=0.;dh=0.;double E=2.,invfac=1.;
   for(int n=0;n<28;++n){
     const double a=(2./3.)*E;h+=a*power;
     if(n)dh+=double(n)*a*previous_power;
     previous_power=power;power*=z; invfac/=double(n+2); E+=invfac;
   }
 }else{
   const C ez=std::exp(z),den=z*(1.-z);
   h=(2./3.)*(z+ez-1.)/den;
   dh=(2./3.)*((1.-z)*(1.-z)-ez*(z*z-3.*z+1.))/(den*den);
 }
 return finite(h)&&finite(dh);
}
inline C interp(C z,int d){
 double harmonic=0.,bin=1.;C result=0.,power=1.;
 for(int k=1;k<=d;++k){bin*=double(d-k+1)/k;power*=z;
   result+=(k%2?1.:-1.)*(bin/k)*power;harmonic+=1./k;}
 return result/harmonic;
}
inline C interp_derivative(C z,int d){
 double harmonic=0.,bin=1.;C result=0.,power=1.;
 for(int k=1;k<=d;++k){bin*=double(d-k+1)/k;
   result+=(k%2?1.:-1.)*bin*power;harmonic+=1./k;power*=z;}
 return result/harmonic;
}
inline C majorant(C z){return z*(z+4.)*(z+4.)*(11.*z*z+124.*z+360.)/5760.;}
inline C dmajorant(C z){return 1.+z*(76./45.+z*(191./240.+z*(53./360.+z*55./5760.)));}
inline Result evaluate(int i,C pixel,C c,double lambda,double auxiliary,int iterations,double bailout,bool julia){
 Result out; C z=pixel,w=.2;double field_sum=0.;int field_count=0;const int limit=twenty_common::limit(iterations);
 if(!finite(z)||!finite(c)||!std::isfinite(lambda)||!std::isfinite(auxiliary)){out.pole=true;return out;}
 if(!julia && dual(i)){
  c=pixel;
  if(i==1 || i==9 || i==8)z=0.;
  if(i==2)z=7./3.;
  if(i==3)z=C(0.,1.);
  if(i==4)z=125./99.;
  if(i==5)z=1.-std::polar(1.,2.*pi/degree(auxiliary));
  if(i==7)z=.5;
 }
 const double cap=std::max(8.,twenty_common::cutoff(bailout));
 for(int n=0;n<limit;++n){
  out.iterations=n;
  if(!finite(z)||!finite(w)){out.cutoff=true;break;}
  // For rational/essential maps large coordinates may return; distinguish
  // only a finite numerical cutoff, never a mathematical divergence proof.
  if((i!=2 && i!=7 && std::abs(z)>cap) || (i==8 && std::abs(w)>cap)){out.cutoff=true;break;}
  if(std::abs(z)>1e80){out.cutoff=true;break;}
  out.trap=std::min(out.trap,std::abs(z));
  if(i==2 || i==3 || i==8){field_sum+=1./(1.+std::abs(z));++field_count;}
  C next=z, derivative=0.; bool have_derivative=false;
  if(i==0){
   C h,dh;if(!jet_generator(z,h,dh)){out.cutoff=true;break;}
   if(tiny(dh)){out.pole=true;break;}
   C step=h/dh;
   if(std::abs(h)<1e-9 && std::abs(step)<1e-7){out.converged=true;out.basin=phase(z);break;}
   next=z-step;
  } else if(i==1){
   C b;if(!borel_kernels::borel(z,b)){out.cutoff=true;break;}
   next=c+lambda*z*z*b;
  } else if(i==2){
   if(tiny(z)){out.pole=true;break;}
   const C u=1./z;
   next=c+lambda*(5.*u-3.)*(5.*u-3.)*u*u*u*u*u;
  } else if(i==3){
   C s;if(!borel_kernels::stieltjes(z,s)){out.cutoff=true;break;}
   next=c+lambda*s;
  } else if(i==4){
   const C ex=-z+(99./250.)*z*z;
   if(ex.real()>80.){out.cutoff=true;break;}
   const C q=std::exp(ex);next=c+q;derivative=q*(-1.+(99./125.)*z);have_derivative=true;
  } else if(i==5){
   const int d=degree(auxiliary);next=c+lambda*interp(z,d);derivative=lambda*interp_derivative(z,d);have_derivative=true;
  } else if(i==6){
   static const C roots[]={C(0.,0.),C(-4.,0.),C(-62./11.,2.*std::sqrt(29.)/11.),C(-62./11.,-2.*std::sqrt(29.)/11.)};
   bool found=false;for(int j=0;j<4;++j)if(std::abs(z-roots[j])<1e-7){out.converged=true;out.basin=j;found=true;break;}
   if(found)break;
   C d=dmajorant(z);if(tiny(d)){out.pole=true;break;}next=z-majorant(z)/d;
  } else if(i==7){
   if(tiny(z)){out.pole=true;break;}const C e=-1./z;
   if(e.real()>80.){out.cutoff=true;break;}
   const C q=std::exp(e);next=c+q;derivative=q/(z*z);have_derivative=true;
  } else if(i==8){
   C den=(1.-z)*(1.-w);if(tiny(den)){out.pole=true;break;}
   const C nextw=c-lambda*z+w*w/den;next=w;w=nextw;
  } else if(i==9){
   C g,dg;double mass;const double t=std::max(0.,auxiliary);
   if(!a_fourier_stream::theta(z,g,dg,mass) || -t*z.real()>80.){out.cutoff=true;break;}
   static const C g0=[](){C g,dg;double mass;return a_fourier_stream::theta(C(0.),g,dg,mass)?g:C(0.); }();
   if(tiny(g0)){out.cutoff=true;break;}
   const C e=std::exp(-t*z);
   next=c+lambda*z*e*g/g0;derivative=lambda*e*((1.-t*z)*g+z*dg)/g0;have_derivative=true;
  } else{out.pole=true;break;}
  if(!finite(next)){out.cutoff=true;break;}
  if(have_derivative && std::abs(next-z)<1e-9 && std::abs(derivative)<1.){
    z=next;out.converged=true;out.basin=phase(z);out.iterations=n+1;break;
  }
  z=next;out.iterations=n+1;
 }
 out.final_z=z;
 // Survivors are colored by a finite orbit average, not infinite-time boundedness.
 if((i==2 || i==3 || i==8) && !out.cutoff && !out.pole && !out.escaped && !out.converged && field_count>0){
   out.field=true;out.value=field_sum/field_count;
 }
 return out;
}
} // namespace borel_ten
