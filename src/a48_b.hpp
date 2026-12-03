#pragma once
// Ten synthetic systems from A-data identities, not NSE time evolution.
// Failed evaluations and finite chart limits are numerical cutoffs, not
// mathematical divergence or proofs of singularity.
#include "twenty_common.hpp"
#include "a48_spec.hpp"
#include "a_fourier_stream.hpp"
#include "feff_a_borel_mirror.hpp"
#include <array>
#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>

namespace a48_b {
using C=twenty_common::C; using Result=twenty_common::Result;
constexpr double pi=3.1415926535897932384626433832795;
constexpr double ee=2.7182818284590452353602874713526625;
inline bool finite(C z){return twenty_common::finite(z);}
inline bool tiny(C z){return std::abs(z)<1e-13;}
inline int phase(C z){return a_fourier_stream::phase_bin(z);}
inline bool dual(int i){return i>=0&&i<10&&i!=2;}
inline bool uses_c(int i){return dual(i);}
inline bool uses_lambda(int i){return dual(i);}
inline bool uses_aux(int i){return i==0||i==9;}
inline constexpr a48_common::Spec specs[10]={
 {"A Jet Switch", "c+lambda*z^2*P_N(z/65568); N=clip(floor(Re(1/z)))",0.,0.,2.,.4,80,true,true,true,true,true,"Truncation max M",2.,40.,16.,-.15,.65,1},
 {"A Full Borel Product", "c+lambda*(e^2/4)*(K(z)^2-(1-6z)^2/(1+4z)^7)",-.1,0.,2.4,.15,48,true,true,true,false,false,"",0.,0.,0.,.2,.2,1},
 {"A Stokes Newton", "N(z)=(84z^2-18z-1)/(20(3z-1))",.16666666666666666,0.,.15,0.,80,false,false,false,false,false,"",0.,0.,0.,0.,0.,1},
 {"A Defect Cut", "c+lambda*int_0^1 t*exp(1-t)/(1-z*t) dt",-.3,0.,3.,.5,45,true,true,true,false,false,"",0.,0.,0.,-.5,.3,1},
 {"A Heat Gradient", "c+lambda*(4+5z)/((1+z)^(5/2)*V(z))",.4,0.,3.,.01,40,true,true,true,false,false,"",0.,0.,0.,1.,.3,0},
 {"A Heat Pade", "c+lambda*z^2*(49375+77000z-12037z^2)/(49375+126375z+70098z^2)",0.,0.,3.,.3,70,true,true,true,false,false,"",0.,0.,0.,0.,0.,0},
 {"A Mellin Ratio", "c+lambda*z*Gamma(1-z,1)/(4*(3/2-z)*Gamma(2-z,1))",.3,.4,2.5,.4,40,true,true,true,false,false,"",0.,0.,0.,.1,.2,1},
 {"A Toda Beta2", "c+lambda*(D3(z)*A(z)/D2(z)^2)/beta2(0)",.06,.08,.4,.3,36,true,true,true,false,false,"",0.,0.,0.,.03,.04,1},
 {"A Toda Cosh", "c+lambda/(cosh(z)+a*sinh(z))^2",0.,0.,3.,.5,60,true,true,true,false,false,"",0.,0.,0.,.2,.4,0},
 {"A Conic Memory", "(X,Y)->(Y,c+lambda*(1-Y)/((1-Y)^2-X))",0.,0.,4.,.5,80,true,true,true,true,false,"Initial Y",-2.,2.,.2,-.25,.7,1}
};

// One-sided linear heat Taylor polynomial, exact terms evaluated directly.
// |t| is small in the switched portrait; M protects factorial overflow.
inline bool heat_trunc(C t,int n,C& out){
 if(!finite(t)||n<0||n>40)return false;
 C term=1.;out=term;double epartial=2.,invfact=1.;
 for(int j=0;j<n;++j){
  invfact/=double(j+2);const double next=epartial+invfact;
  term*=(-t)*(double(2*j+5)*double(2*j+4)/double(j+1))*(next/epartial);
  out+=term;epartial=next;if(!finite(out)||!finite(term))return false;
 }
 return true;
}
// Complexified branch choice for the optimal truncation count. Clipping and
// Re(1/z) are explicit synthetic additions; z=0 is outside its domain.
inline bool switched_count(C z,double auxiliary,int& count){
 if(!finite(z)||tiny(z))return false;
 const int maxcount=int(std::lround(std::clamp(auxiliary,2.,40.)));
 const double x=(1./z).real(); if(!std::isfinite(x))return false;
 count=x<=0.?0:(x>=maxcount?maxcount:int(std::floor(x)));
 return true;
}
// Full product of the two analytically continued Borel sheets; the correction
// h is entire, evaluated using the previous renderer's guarded finite series.
inline bool sheet_product(C z,C& out){
 if(!finite(z)||std::abs(z)>8.)return false;
 C k;if(!feff_a_borel_mirror::approx_h(1.+4.*z,k))return false;
 k*=1.5;const C den=1.+4.*z;
 if(tiny(den))return false;
 const C ss=(1.-6.*z)*(1.-6.*z)/std::pow(den,7);
 out=(ee*ee/4.)*(k*k-ss);
 return finite(out);
}
inline bool stokes_newton(C z,C& out){
 const C den=20.*(3.*z-1.);if(tiny(den))return false;
 out=(84.*z*z-18.*z-1.)/den;return finite(out);
}
// Gauss-Legendre on [0,1] with two independent orders, initialized once.
template<int N> struct Legendre {
 std::array<double,N> x{},weight{};
 Legendre(){
  for(int i=0;i<(N+1)/2;++i){
   double root=std::cos(pi*(i+.75)/(N+.5)),pp=0.;
   for(int n=0;n<30;++n){
    double p0=1.,p1=root;
    for(int k=2;k<=N;++k){double p=((2.*k-1.)*root*p1-(k-1.)*p0)/k;p0=p1;p1=p;}
    pp=N*(root*p1-p0)/(root*root-1.);const double next=root-p1/pp;
    if(std::abs(next-root)<2e-16){root=next;break;}root=next;
   }
   // Re-evaluate the derivative at the converged root.
   double p0=1.,p1=root;for(int k=2;k<=N;++k){double p=((2.*k-1.)*root*p1-(k-1.)*p0)/k;p0=p1;p1=p;}
   pp=N*(root*p1-p0)/(root*root-1.);
   const double ww=1./((1.-root*root)*pp*pp);
   x[i]=(1.-root)*.5;x[N-1-i]=(1.+root)*.5;weight[i]=weight[N-1-i]=ww;
  }
 }
};
template<int N> inline C defect_sum(C z){
 static const Legendre<N> tab; C sum=0.;
 for(int i=0;i<N;++i){double t=tab.x[i];sum+=tab.weight[i]*t*std::exp(1.-t)/(1.-z*t);}return sum;
}
// M(z) is holomorphic off [1,infinity), with quadrature agreement guard.
inline bool jet_defect(C z,C& out){
 if(!finite(z)||std::abs(z)>50.)return false;
 if(z.real()>=1. && std::abs(z.imag())<1e-4*(1.+std::abs(z.real())))return false;
 const C a=defect_sum<48>(z),b=defect_sum<96>(z);
 if(!finite(a)||!finite(b)||std::abs(a-b)>1e-8*(1.+std::abs(b)))return false;
 out=b;return true;
}
// The existing A-Fourier tables are Laguerre weights multiplied by
// (4*pi*u)^(-3/2); restore weights, cache once, and reuse per sample.
struct WNode { double u,weight,logu; };
template<std::size_t N> inline const std::array<WNode,N>& laguerre(const a_fourier_stream::Node (&nodes)[N]){
 static const auto table=[&](){std::array<WNode,N> r{};
  for(std::size_t j=0;j<N;++j){const double u=1./(4.*nodes[j].alpha);
   r[j]={u,nodes[j].weight*std::pow(4.*pi*u,1.5),std::log(u)};}
  return r;}();return table;
}
template<std::size_t N> inline bool heat_moments_sum(C b,const a_fourier_stream::Node (&nodes)[N], std::array<C,5>& out){
 out={};const auto& tab=laguerre(nodes);
 for(const auto& q:tab){
  const C den=1.+b*q.u;if(std::abs(den)<1e-13)return false;
  C value=.5*q.weight*q.u*std::pow(den,-2.5);
  for(int k=0;k<5;++k){out[k]+=value;value*=(-q.u)*(2.5+k)/den;}
 }
 for(const auto& v:out)if(!finite(v))return false;return true;
}
// v_k= d^k/db^k V(b), V(b)=A(b/4). Both rule agreement and
// cancellation guards are numerical diagnostics, not certified intervals.
inline bool heat_moments(C b,std::array<C,5>& out,int count=5){
 if(!finite(b)||std::abs(b)>30.)return false;
 if(b.real()<0.&&std::abs(b.imag())<.002*(1.+std::abs(b.real())))return false;
 std::array<C,5>a{},d{};
 if(!heat_moments_sum(b,a_fourier_stream::nodes,a)||!heat_moments_sum(b,a_fourier_stream::nodesHigh,d))return false;
 for(int k=0;k<count;++k)if(std::abs(a[k]-d[k])>4e-7*(1.+std::abs(d[k])))return false;
 out=d;return true;
}
inline bool heat_ratio(C b,C& out){
 std::array<C,5> a{};if(!heat_moments(b,a,1)||tiny(a[0])||tiny(1.+b))return false;
 out=(4.+5.*b)/(std::pow(1.+b,2.5)*a[0]);return finite(out);
}
// Ratio of Mellin moments; gamma integrals have the common e^-1 factor
// cancelled. u=1+Laguerre abscissa is positive, so u^complex uses real log.
template<std::size_t N> inline bool mellin_sum(C z,const a_fourier_stream::Node (&nodes)[N],C& a,C& b){
 a=0.;b=0.;for(const auto& q:laguerre(nodes)){
  C value=q.weight*std::exp(-z*q.logu);a+=value;b+=q.u*value;
 }
 return finite(a)&&finite(b);
}
inline bool mellin_ratio(C z,C& out){
 if(!finite(z)||std::abs(z.real())>16.||std::abs(z.imag())>12.||tiny(1.5-z))return false;
 C a,b,aa,bb;if(!mellin_sum(z,a_fourier_stream::nodes,a,b)||!mellin_sum(z,a_fourier_stream::nodesHigh,aa,bb))return false;
 if(std::abs(a-aa)>2e-8*(1.+std::abs(aa))||std::abs(b-bb)>2e-8*(1.+std::abs(bb))||tiny(bb))return false;
 out=z*aa/(4.*(1.5-z)*bb);return finite(out);
}
// beta2=D3*A/D2^2, derivatives of A(t)=V(4t); normalized by beta2(0).
inline bool toda_beta(C t,C& out){
 std::array<C,5> b{};if(!heat_moments(4.*t,b))return false;
 C a=b[0],ap=4.*b[1],app=16.*b[2],appp=64.*b[3],apppp=256.*b[4];
 C d2=a*app-ap*ap;
 const C terms[]={a*app*apppp,-a*appp*appp,-ap*ap*apppp,2.*ap*app*appp,-app*app*app};
 C d3=0.;double mags=0.;for(auto x:terms){d3+=x;mags+=std::abs(x);}
 if(tiny(d2)||!std::isfinite(mags)||std::numeric_limits<double>::epsilon()*mags>1e-8*(1.+std::abs(d3)))return false;
 out=(d3*a/(d2*d2))/(3443776./891.);return finite(out);
}
inline C pade_num(C z){return 49375.+z*(77000.-12037.*z);}
inline C pade_den(C z){return 49375.+z*(126375.+70098.*z);}
inline C pade_derivative(C z){C n=pade_num(z),d=pade_den(z);return 2.*z*n/d+z*z*((77000.-24074.*z)*d-n*(126375.+140196.*z))/(d*d);}
inline Result evaluate(int i,C pixel,C c,double lambda,double aux,int iterations,double bailout,bool julia){
 Result out;C z=pixel,w=aux;out.final_z=z;
 if(i<0||i>=10||!finite(z)||!finite(c)||!std::isfinite(lambda)||!std::isfinite(aux)){out.cutoff=true;return out;}
 if(!julia&&dual(i)){
  c=pixel;
  switch(i){case 0:z=.5;break;case 1:z=0.;break;case 3:z=0.;break;
   case 4:z=1.;break;case 5:z=0.;break;case 6:z=.5;break;
   case 7:z=C(.02,.02);break;case 8:z=-std::atanh(265./(4.*std::sqrt(6895.)));break;case 9:z=0.;break;}
 }
 const int lim=twenty_common::limit(iterations);const double cap=std::max(8.,twenty_common::cutoff(bailout));
 double sum=0.;int samples=0;
 for(int n=0;n<lim;++n){
  out.iterations=n;
  if(!finite(z)||!finite(w)||std::abs(z)>cap||(i==9&&std::abs(w)>cap)){out.cutoff=true;break;}
  out.trap=std::min(out.trap,std::abs(z));sum+=1./(1.+std::abs(z));++samples;
  C next,der;bool have_derivative=false;
  if(i==0){int order;C p;if(!switched_count(z,aux,order)||!heat_trunc(z/65568.,order,p)){out.cutoff=true;break;}next=c+lambda*z*z*p;}
  else if(i==1){C p;if(!sheet_product(z,p)){out.cutoff=true;break;}next=c+lambda*p;}
  else if(i==2){
   if(std::abs(z-C(1./6.))<1e-9){out.converged=true;out.basin=0;break;}
   if(!stokes_newton(z,next)){out.pole=true;break;}
  }
  else if(i==3){C p;if(!jet_defect(z,p)){out.cutoff=true;break;}next=c+lambda*p;}
  else if(i==4){C p;if(!heat_ratio(z,p)){out.cutoff=true;break;}next=c+lambda*p;}
  else if(i==5){const C den=pade_den(z);if(tiny(den)){out.pole=true;break;}next=c+lambda*z*z*pade_num(z)/den;der=lambda*pade_derivative(z);have_derivative=true;}
  else if(i==6){C p;if(!mellin_ratio(z,p)){out.cutoff=true;break;}next=c+lambda*p;}
  else if(i==7){C p;if(!toda_beta(z,p)){out.cutoff=true;break;}next=c+lambda*p;}
  else if(i==8){
   const double a=265./(4.*std::sqrt(6895.));
   if(std::abs(z.real())>80.){out.cutoff=true;break;}
   C d=std::cosh(z)+a*std::sinh(z);if(tiny(d)){out.pole=true;break;}
   next=c+lambda/(d*d);der=-2.*lambda*(std::sinh(z)+a*std::cosh(z))/(d*d*d);have_derivative=true;
  }
  else {C den=(1.-w)*(1.-w)-z;if(tiny(den)){out.pole=true;break;}C neww=c+lambda*(1.-w)/den;next=w;w=neww;}
  if(!finite(next)){out.cutoff=true;break;}
  if(have_derivative&&std::abs(next-z)<1e-9&&std::abs(der)<1.){z=next;out.converged=true;out.basin=phase(z);out.iterations=n+1;break;}
  z=next;out.iterations=n+1;
 }
 out.final_z=z;
 if(!out.cutoff&&!out.pole&&!out.converged&&!out.escaped&&samples){out.field=true;out.value=sum/samples;}
 return out;
}
}
