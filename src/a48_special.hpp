#pragma once
// Guarded complex special-function kernels for A-jet portraits.
// All failure returns mean numerical indeterminacy, not mathematical poles.
#include "a_fourier_stream.hpp"
#include "lfunction_math.hpp"
#include <array>
#include <cmath>
#include <complex>
#include <limits>
namespace a48_special {
using C=std::complex<double>; using LC=std::complex<long double>;
constexpr double pi=3.141592653589793238462643383279502884;
inline bool finite(C z){return std::isfinite(z.real())&&std::isfinite(z.imag());}
// Entire reciprocal Gamma and its derivative, including nonpositive integers.
inline bool reciprocal_gamma(C z,C& value,C* derivative=nullptr){
 if(!finite(z)||z.real() < -35. || z.real()>35. || std::abs(z.imag())>20.)return false;
 C w=z,p=1.,dp=0.;int steps=0;
 while(w.real()<12.){dp=dp*w+p;p*=w;w+=1.;if(++steps>50||!finite(p)||!finite(dp))return false;}
 const auto j=lfunction::detail::logGammaJet(w);
 if(!finite(j.logGamma)||!finite(j.psi)||std::abs(j.logGamma.real())>600.)return false;
 const C base=std::exp(-j.logGamma);value=p*base;
 if(derivative)*derivative=(dp-p*j.psi)*base;
 return finite(value)&&(!derivative||finite(*derivative));
}
inline bool gamma(C z,C& value){C r;if(!reciprocal_gamma(z,r)||std::abs(r)<1e-290)return false;value=1./r;return finite(value);}
// Γ(a,1)=e^-1 ∫_0∞ e^-t(1+t)^(a-1)dt.
// Independent 80/160 Laguerre rules are compared; agreement is diagnostic,
// not a formal interval error bound. Tail exposure and cancellation rejected.
template<std::size_t N>
inline bool upper_sum(C a,const a_fourier_stream::Node (&nodes)[N],C& v,C& dv,double& mass){
 struct Item{double log_u,weight;};
 static const std::array<Item,N> table=[&](){std::array<Item,N> items{};for(std::size_t i=0;i<N;++i){const double u=1./(4.*nodes[i].alpha);items[i]={std::log(u),nodes[i].weight*std::pow(4.*pi*u,1.5)/std::exp(1.)};}return items;}();
 v=0.;dv=0.;mass=0.;
 for(const auto& item:table){C x=item.weight*std::exp((a-1.)*item.log_u);v+=x;dv+=x*item.log_u;mass+=std::abs(x);}
 return finite(v)&&finite(dv)&&std::isfinite(mass);
}
inline bool upper_gamma_jet(C a,C& v,C& dv){
 if(!finite(a)||a.real() < -12.||a.real()>6.||std::abs(a.imag())>12.)return false;
 C lo,dl,hi,dh;double ml,mh;
 if(!upper_sum(a,a_fourier_stream::nodes,lo,dl,ml)||!upper_sum(a,a_fourier_stream::nodesHigh,hi,dh,mh))return false;
 if(std::abs(lo-hi)>3e-8*std::max(1e-5,std::abs(hi))||std::abs(dl-dh)>3e-8*std::max(1e-5,std::abs(dh)))return false;
 if(100.*std::numeric_limits<double>::epsilon()*mh>1e-8*(1.+std::abs(hi)))return false;
 v=hi;dv=dh;return true;
}
inline bool upper_gamma(C a,C& v){C d;return upper_gamma_jet(a,v,d);}
inline bool E_with_derivative(C z,C& v,C& d){
 C up,dup,r,dr;if(!upper_gamma_jet(z+1.,up,dup)||!reciprocal_gamma(z+1.,r,&dr))return false;
 v=std::exp(1.)*up*r;d=std::exp(1.)*(dup*r+up*dr);return finite(v)&&finite(d);
}
inline bool E(C z,C& v){C d;return E_with_derivative(z,v,d);}
inline bool moment(C z,C& v){
 C gg,up;if(!gamma(z+2.5,gg)||!upper_gamma(z+2.,up))return false;
 v=(2.*std::exp(1.)/(3.*std::sqrt(pi)))*std::exp(z*std::log(4.))*gg*up;return finite(v);
}
// Complex erfc: entire Taylor series in long double; severe cancellation is
// rejected. Positive-real large arguments use a guarded asymptotic expansion.
inline bool erfc(C in,C& value){
 if(!finite(in)||std::abs(in)>8.)return false;
 if(in.real() < 0.){C p;if(!erfc(-in,p))return false;value=2.-p;return finite(value);}
 LC z(in.real(),in.imag()),z2=z*z;
 if(in.real()>4. && std::abs(in.imag())<in.real()/2.){
  LC t=1.,sum=1.;long double last=1.;bool ok=false;
  for(int n=1;n<=80;++n){t*=-(2.L*n-1.L)/(2.L*z2);long double a=std::abs(t);if(a>last)break;sum+=t;last=a;if(a<1e-16L*std::abs(sum)){ok=true;break;}}
  if(!ok)return false;
  LC v=std::exp(-z2)*sum/(std::sqrt((long double)pi)*z);
  value=C(double(v.real()),double(v.imag()));return finite(value);
 }
 LC term=z,sum=z;long double mass=std::abs(term);bool ok=false;
 for(int n=1;n<300;++n){term*=(-z2)/(long double)n*(long double)(2*n-1)/(long double)(2*n+1);sum+=term;mass+=std::abs(term);if(std::abs(term)<1e-19L*(1.+std::abs(sum))){ok=true;break;}}
 if(!ok||!std::isfinite(mass))return false;
 LC result=1.L-(2.L/std::sqrt((long double)pi))*sum;
 const long double risk=300.L*std::numeric_limits<long double>::epsilon()*mass;
 if(risk>1e-13L+1e-9L*std::abs(result))return false;
 value=C(double(result.real()),double(result.imag()));return finite(value);
}
}
