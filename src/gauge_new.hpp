#pragma once
// Scalar gauge-action optical model and its explicitly chosen geometries.
// Finite raster/cell pictures are not an identification with physical NSE.
#include "twenty_common.hpp"
#include "a48_spec.hpp"
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>

namespace gauge_new {
using C=twenty_common::C;
using Result=twenty_common::Result;
constexpr double pi=3.141592653589793238462643383279502884;
constexpr double sqrt3=1.732050807568877293527446341505872367;
inline constexpr a48_common::Spec specs[8]={
 {"Gauge Normalized Intensity","I_N=product |1+a exp(i(2^k x+phaseA))+b exp(i(2^k y+phaseB))|^2/(1+a^2+b^2)^N",0.,0.,6.283185307179586,0.,80,false,false,false,true,true,"Depth N",0.,20.,7.,0.,0.,1},
 {"Gauge Raw Intensity","I_raw=10^(log10 B)*4^(-N)*I_N; branch amplitudes a,b are adjustable",0.,0.,6.283185307179586,0.,80,false,false,true,true,true,"Depth N",0.,20.,4.,0.,0.,1},
 {"Gauge Coherent Phase","phase of normalized product (1+a exp(i(2^k x+phaseA))+b exp(i(2^k y+phaseB)))",0.,0.,6.283185307179586,0.,80,false,false,false,true,true,"Depth N",0.,20.,7.,0.,0.,1},
 {"Gauge Frequency Support","equilateral raster of 2^(-N) D_N; a & b = 0",.75,.36,1.05,0.,80,false,false,false,true,true,"Depth N",0.,20.,8.,0.,0.,1},
 {"Gauge Intensity Support","nearest-bin raster of 2^(-N)(D_N-D_N), an integer hexagon",0.,0.,2.2,0.,80,false,false,false,true,true,"Depth N",0.,20.,6.,0.,0.,1},
 {"Gauge Weighted Spectrum","equilateral raster of 2^(-N) D_N, q_sigma from weights (1,a^2,b^2)",.75,.36,1.05,0.,80,false,false,false,true,true,"Depth N",0.,20.,8.,0.,0.,1},
 {"Gauge Interval Product","finite inverse-address depth of F x F",.5,.5,1.15,0.,80,false,false,false,true,true,"Depth N",0.,12.,5.,0.,0.,1},
 {"Gauge Polar Product","polar map of finite interval-product address cells",0.,0.,2.15,0.,80,false,false,false,true,true,"Depth N",0.,12.,5.,0.,0.,1}
};
inline bool finite(C z){return twenty_common::finite(z);}
inline int depth(double aux,int maximum=20){return int(std::lround(std::clamp(aux,0.,double(maximum))));}
inline int bit_count(uint32_t x){int n=0;while(x){x&=x-1;++n;}return n;}
// Log encoding keeps legacy saved views (c=0) exactly at a=2,b=3.
inline bool branch_amplitudes(C encoded,double& a,double& b){
 if(!finite(encoded)||std::abs(encoded.real())>50.||std::abs(encoded.imag())>50.)return false;
 a=2.*std::exp(encoded.real());b=3.*std::exp(encoded.imag());
 return std::isfinite(a)&&std::isfinite(b)&&a>0.&&b>0.;
}
struct PreparedBranches {
 double a=2.,b=3.;
 bool valid=false;
};
inline PreparedBranches prepare_branches(C encoded){
 PreparedBranches p;
 p.valid=branch_amplitudes(encoded,p.a,p.b);
 return p;
}

// Exact finite product, evaluated in the log domain. Each angle is reduced
// before doubling to avoid the growth of the dyadic multiplier. A near-zero
// factor returns false: roundoff does not establish an exact zero.
inline bool optical(C xy,int n,double& log_i,double& phase,double a=2.,double b=3.,C offsets=C(0.,0.)){
 log_i=0.;phase=0.;
 if(!finite(xy)||!finite(offsets)||n<0||n>20||!std::isfinite(a)||!std::isfinite(b)||a<=0.||b<=0.)return false;
 const double normalization=1.+a*a+b*b;
 if(!std::isfinite(normalization)||normalization<=0.)return false;
 double x=std::remainder(xy.real(),2.*pi),y=std::remainder(xy.imag(),2.*pi);
 for(int k=0;k<n;++k){
  const double xa=offsets.real()==0. ? x : x+offsets.real();
  const double yb=offsets.imag()==0. ? y : y+offsets.imag();
  const C term=C(1.,0.)+a*std::polar(1.,xa)+b*std::polar(1.,yb);
  const double norm=std::norm(term);
  if(!std::isfinite(norm)||norm<1e-28)return false;
  log_i+=std::log(norm/normalization);phase=std::remainder(phase+std::arg(term),2.*pi);
  x=std::remainder(2.*x,2.*pi);y=std::remainder(2.*y,2.*pi);
 }
 return std::isfinite(log_i)&&std::isfinite(phase);
}

// Exact membership in the finite amplitude support. Rasterization below
// paints the half-open dyadic cell belonging to each finite frequency.
inline bool amplitude_bin(uint32_t a,uint32_t b,int n){
 if(n<0||n>20)return false;
 const uint32_t side=uint32_t(1u)<<n;
 return a<side&&b<side&&(a&b)==0;
}
// D_N-D_N is precisely the integer hexagon. Integer tests avoid any false
// inference that the intensity frequencies are the amplitude gasket.
inline bool difference_bin(int64_t x,int64_t y,int n){
 if(n<0||n>20)return false;
 const int64_t r=(int64_t(1)<<n)-1;
 return std::abs(x)<=r&&std::abs(y)<=r&&std::abs(x+y)<=r;
}
inline double address_weight(uint32_t a,uint32_t b,int n,double amp_a=2.,double amp_b=3.){
 if(!amplitude_bin(a,b,n))return 0.;
 const double norm=1.+amp_a*amp_a+amp_b*amp_b;
 if(!std::isfinite(norm)||!std::isfinite(amp_a)||!std::isfinite(amp_b)||amp_a<=0.||amp_b<=0.)return 0.;
 return std::exp(bit_count(a)*std::log((amp_a*amp_a)/norm)+bit_count(b)*std::log((amp_b*amp_b)/norm)+
       (n-bit_count(a)-bit_count(b))*std::log(1./norm));
}
// Number of retained inverse interval symbols; gap failures are distinct
// from a proof about any physical spatial set.
inline int interval_depth(double x,int n){
 if(!std::isfinite(x)||x<0.||x>1.)return -1;
 for(int k=0;k<n;++k){
  if(x<=1./196.)x*=196.;
  else if(x>=50./196.&&x<=66./196.)x=(196.*x-50.)/16.;
  else if(x>=115./196.&&x<=1.)x=(196.*x-115.)/81.;
  else return k;
  x=std::clamp(x,0.,1.);
 }
 return n;
}
inline bool equilateral_to_address(C z,double& x,double& y){
 if(!finite(z))return false;
 y=2.*z.imag()/sqrt3;x=z.real()-.5*y;
 return std::isfinite(x)&&std::isfinite(y);
}
inline Result evaluate(int i,C pixel,C encoded,double lambda,double aux,int /*iterations*/,double /*bailout*/,bool /*julia*/,C offsets=C(0.,0.),const PreparedBranches* prepared=nullptr){
 Result out;out.final_z=pixel;
 if(i<0||i>=8||!finite(pixel)||!std::isfinite(lambda)||!std::isfinite(aux)){out.cutoff=true;return out;}
 const int n=depth(aux,i>=6?12:20);out.field=true;out.value=0.;out.trap=0.;
 double amp_a=2.,amp_b=3.;
 if(i<=2||i==5){
  if(prepared){
   if(!prepared->valid){out.field=false;out.cutoff=true;return out;}
   amp_a=prepared->a;amp_b=prepared->b;
  }else if(!branch_amplitudes(encoded,amp_a,amp_b)){out.field=false;out.cutoff=true;return out;}
 }
 if(i<=2){
  double log_i,phase;
  if(!optical(pixel,n,log_i,phase,amp_a,amp_b,offsets)){
   out.field=false;out.cutoff=true;return out;
  }
  if(i==0){
   const double intensity=std::exp(log_i);
   // A fixed monotone arctangent of the actual log-intensity retains weak
   // structure at high N without changing or normalizing away its magnitude.
   out.value=.5+std::atan(log_i/6.)/pi;
   out.trap=intensity;
  }else if(i==1){
   if(std::abs(lambda)>100.){out.field=false;out.cutoff=true;return out;}
   const double log_raw=log_i+lambda*std::log(10.)-n*std::log(4.);
   const double intensity=std::exp(log_raw);
   if(!std::isfinite(intensity)){out.field=false;out.cutoff=true;return out;}
   out.value=.5+std::atan(log_raw/6.)/pi;out.trap=intensity;
  }else{out.value=.5+phase/(2.*pi);out.trap=phase;}
  out.value=std::clamp(out.value,0.,1.);return out;
 }
 if(i>=3&&i<=5){
  double x,y;if(!equilateral_to_address(pixel,x,y)){out.field=false;out.cutoff=true;return out;}
  const int64_t side=int64_t(1)<<n;
  if(i==4){
   if(std::abs(x)>1.1||std::abs(y)>1.1)return out;
   const int64_t a=std::llround(x*side),b=std::llround(y*side);
   if(difference_bin(a,b,n)){out.value=1.;out.trap=1.;}return out;
  }
  if(x<0.||x>=1.||y<0.||y>=1.)return out;
  const auto a=uint32_t(std::floor(x*side)),b=uint32_t(std::floor(y*side));
  if(!amplitude_bin(a,b,n))return out;
  out.trap=address_weight(a,b,n,amp_a,amp_b);
  if(i==3||n==0)out.value=1.;
  else if(amp_a==2. && amp_b==3.){
   // Preserve the original arithmetic for old views and default renders.
   out.value=.1+.9*(bit_count(a)*std::log(4.)+bit_count(b)*std::log(9.))/(n*std::log(9.));
  }else {
   const double la=std::log(amp_a*amp_a),lb=std::log(amp_b*amp_b);
   const double lo=std::min({0.,la,lb}),hi=std::max({0.,la,lb});
   const double range=hi-lo;
   const double score=range<1e-14 ? .5 :
      (bit_count(a)*la+bit_count(b)*lb-n*lo)/(n*range);
   out.value=.1+.9*std::clamp(score,0.,1.);
  }
  return out;
 }
 double x=pixel.real(),y=pixel.imag();
 if(i==7){
  const double radius=std::abs(pixel);x=(4.*radius-1.)/3.;
  y=std::atan2(pixel.imag(),pixel.real())/(2.*pi);if(y<0.)y+=1.;
 }
 const int dx=interval_depth(x,n),dy=interval_depth(y,n);
 if(dx<0||dy<0)return out;
 const int kept=std::min(dx,dy);out.iterations=kept;out.trap=double(kept);
 out.value=(double(kept)+1.)/(double(n)+1.);
 return out;
}
} // namespace gauge_new
