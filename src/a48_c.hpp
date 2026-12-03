#pragma once
// Fefferman-A 19-inventory: 16 synthetic maps, not NSE time.
// All bounded-domain and quadrature failures are numerical cutoffs.
#include "twenty_common.hpp"
#include "a48_spec.hpp"
#include "a48_special.hpp"
#include "a_fourier_stream.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <vector>

namespace a48_c {
using C=twenty_common::C;
using Result=twenty_common::Result;
constexpr double pi=3.1415926535897932384626433832795;
inline bool finite(C z){return twenty_common::finite(z);}
inline bool tiny(C z){return std::abs(z)<1e-13;}
inline void uncertain_denominator(Result& out,C z){if(z==C(0.))out.pole=true;else out.cutoff=true;}
inline int phase(C z){return a_fourier_stream::phase_bin(z);}
inline int basin(C z){return phase(z)+24*int(std::min(100.,std::floor(4.*std::log1p(std::abs(z)))));}
// Name, formula, center, span, lambda, iterations, dual/c/lambda/aux/integer,
// aux label/range/default, initial c, plane.
inline constexpr a48_common::Spec specs[16]={
 {"A Jacobian Cubic","Newton of (u+1)(u^2-u-2+2m)",0,0,4,1,100,true,false,true,false,false,"",0,1,0,0,0,1},
 {"A Vorticity Sextic","Newton of vorticity-strength sextic",0,0,5,0,120,false,false,false,false,false,"",0,1,0,0,0,1},
 {"A Stretch Quartic","Newton of 2s^4+11s^3+25s^2+23s-5",-.8,0,5,0,120,false,false,false,false,false,"",0,1,0,0,0,1},
 {"A Laplacian Cubic","Newton of 2s^3+5s^2+s-6",-.7,0,5,0,120,false,false,false,false,false,"",0,1,0,0,0,1},
 {"A Axial-Angle Newton","Newton of axial-velocity zero pencil",0,0,4,0,100,true,false,false,true,false,"angle chi",0,1,.3,0,0,1},
 {"A Energy Angle","c+lambda[1+A^2/(B(B-2A))]",0,0,4,.3,100,true,true,true,false,false,"",0,1,0,-.25,.2,0},
 {"A Erfc Reciprocal","c+lambda exp(-2z) erfc(1-z/2)/erfc(1+z/2)",0,0,4,.3,70,true,true,true,false,false,"",0,1,0,-.2,.25,0},
 {"A Fourier Riccati","Euler(R,H), s0 fixed; pixel R, c=H0",0,0,4,.12,100,false,true,true,true,false,"Fourier s0",.1,4,1,1,0,1},
 {"A Triad Direction","c-lambda*((1+2h)z^2+B)/((h+1)z(z^2+h^2+2))",0,0,4,.3,100,true,true,true,true,false,"triad h",-2,2,.6,-.2,.2,0},
 {"A Jet-Index Newton","Newton of e Gamma(z+1,1)/Gamma(z+1)",-1.5,0,7,0,60,false,false,false,false,false,"",0,1,0,0,0,1},
 {"A Full Resolvent","c+lambda int rho(x)/(1-zx) dx",-1,0,4,.5,60,true,true,true,false,false,"",0,1,0,-.4,.5,1},
 {"A Heat Schwarzian","c+lambda (25/6636) S(A)(z/25)",2,0,4,.5,60,true,true,true,false,false,"",0,1,0,.5,.2,1},
 {"A Jet Mirror","c+lambda (cosh z-1)/(z+sinh z)",0,0,9,1,100,true,true,true,false,false,"",0,1,0,.5,.4,0},
 {"A Stokes Log Jump","c+20 lambda (3z-1)/((1-6z)(1+4z))",0,0,2,.1,100,true,true,true,false,false,"",0,1,0,-.2,.2,1},
 {"A Borel Sheet Newton","Newton of (1-8z+z^2)(1-z)^5/(1+z)^7",0,0,5,0,120,false,false,false,false,false,"",0,1,0,0,0,1},
 {"A Factorial Section","Newton of 48+60z+64z^2+65z^3",-.4,0,4,0,120,false,false,false,false,false,"",0,1,0,0,0,1}
};

inline bool poly(const C* co,int degree,C z,C& v,C& d){
 v=co[degree];d=0.;for(int j=degree-1;j>=0;--j){d=d*z+v;v=v*z+co[j];}
 return finite(v)&&finite(d);
}
inline bool newton_poly(const C* co,int degree,C z,C& next,bool& done){
 C v,d;if(!poly(co,degree,z,v,d))return false;done=false;
 if(tiny(d))return false;const C step=v/d;
 if(!finite(step))return false;
 if(std::abs(step)<1e-8*(1.+std::abs(z))){done=true;next=z;return true;}
 next=z-step;return finite(next);
}
inline C angular(C z){
 const C p=z*z+4.*z+5.;const C q=z*z*z+6.*z*z+15.*z+16.;
 return z*q/((1.+z)*p);
}
// A(t) and first three derivatives: independent 80/160 Gauss-Laguerre
// approximations on Re(t)>0. Agreement is diagnostic, not interval proof.
template<size_t N> inline bool heat_sum(C t,const a_fourier_stream::Node (&table)[N],std::array<C,4>& v){
 v={};for(const auto& e:table){const double u=1./(4.*e.alpha);
  const double weight=.5*e.weight*std::pow(4.*pi*u,1.5)*u;
  const C d=1.+4.*u*t;if(tiny(d))return false;
  C term=weight*std::pow(d,-2.5);v[0]+=term;
  for(int k=1;k<=3;++k){term*=(-4.*u)*(1.5+k)/d;v[k]+=term;}
 }
 for(C x:v)if(!finite(x))return false;return true;
}
inline bool heat(C t,std::array<C,4>& v){
 if(!finite(t)||t.real()<=0.||std::abs(t)>40.)return false;
 std::array<C,4> a,b;if(!heat_sum(t,a_fourier_stream::nodes,a)||!heat_sum(t,a_fourier_stream::nodesHigh,b))return false;
 for(int k=0;k<4;++k)if(std::abs(a[k]-b[k])>1e-5*(1.+std::abs(b[k])))return false;
 v=b;return true;
}
// Full spectral density rho(x)=pi*x^(3/2)*g(x)/6.  Composite Simpson on
// x=t^2 with independent spacing .25/.125; both use positive real 160-node
// Gaussian g. Tail x>3136 is exponentially damped; agreement is diagnostic.
struct DensityPoint{double x,weight;};
template<int N> inline const std::array<DensityPoint,N+1>& density_table(){
 static const auto data=[](){std::array<DensityPoint,N+1> a{};const double h=56./N;
  for(int j=0;j<=N;++j){const double t=h*j,x=t*t;double g=0.;
   for(const auto& node:a_fourier_stream::nodesHigh)g+=node.weight*std::exp(-node.alpha*x);
   const double mult=(j==0||j==N)?1.:((j&1)?4.:2.);
   a[j]={x,(h/3.)*mult*(pi/3.)*t*t*t*t*g};
  }return a;}();return data;
}
template<int N> inline bool resolve_sum(C z,C& v){v=0.;for(const auto& e:density_table<N>()){
 const C d=1.-z*e.x;if(tiny(d))return false;v+=e.weight/d;}return finite(v);}
template<int N> inline bool resolve_derivative(C z,C& v){v=0.;for(const auto& e:density_table<N>()){
 const C d=1.-z*e.x;if(tiny(d))return false;v+=e.weight*e.x/(d*d);}return finite(v);}
inline bool spectral_resolvent(C z,C& out){
 if(!finite(z)||std::abs(z)>1000.)return false;
 // [0,infinity) is the spectral cut; its narrow neighborhood is numerically
 // indeterminate because finite quadratures cannot resolve the jump reliably.
 if(z.real()>=0. && std::abs(z.imag())<.015*(1.+std::abs(z.real())))return false;
 C low,high;if(!resolve_sum<224>(z,low)||!resolve_sum<448>(z,high))return false;
 if(std::abs(low-high)>2e-5*(1.+std::abs(high)))return false;out=high;return true;
}
inline Result evaluate(int i,C pixel,C c,double lambda,double aux,int iterations,double bailout,bool julia){
 Result out;C z=pixel,w=c;const int limit=twenty_common::limit(iterations);
 if(i<0||i>=16||!finite(pixel)||!finite(c)||!std::isfinite(lambda)||!std::isfinite(aux)){out.cutoff=true;return out;}
 C m=lambda,chi=aux;
 if(i==0 && !julia){m=pixel;z=0.;}
 if(i==4 && !julia){chi=pixel;z=.5213797068045676;}
 if(!julia && (i==5||i==6||i==8||i==10||i==11||i==12||i==13)){c=pixel;
  if(i==5)z=.25;else if(i==6)z=.3;else if(i==8)z=.7;
  else if(i==10)z=-1.;else if(i==11)z=1.;else if(i==12)z=C(0.,pi);else z=.1;
 }
 const double cap=std::max(8.,twenty_common::cutoff(bailout));
 for(int n=0;n<limit;++n){out.iterations=n;if(!finite(z)||!finite(w)){out.cutoff=true;break;}
  if(std::abs(z)>cap || (i==7 && std::abs(w)>cap)){out.cutoff=true;break;}
  out.trap=std::min(out.trap,std::abs(z));C next=z,multiplier=0.;bool has_multiplier=false;
  if(i==0){
   const C roots[]={C(-1.),(1.+std::sqrt(9.-8.*m))/2.,(1.-std::sqrt(9.-8.*m))/2.};
   int hit=-1;for(int j=0;j<3;++j)if(std::abs(z-roots[j])<1e-8){hit=j;break;}
   if(hit>=0){out.converged=true;out.basin=hit;break;}
   const C den=3.*z*z+2.*m-3.;if(tiny(den)){uncertain_denominator(out,den);break;}
   next=z-(z*z*z+(2.*m-3.)*z+2.*m-2.)/den;
  }else if(i==1||i==2||i==3||i==4||i==15){
   const C v1[]={25.,-186.,-166.,-50.,13.,16.,4.};
   const C v2[]={-5.,23.,25.,11.,2.};
   const C v3[]={-6.,1.,5.,2.};
   const C v4[]={-2.,2.-5.*chi,3.-4.*chi,1.-chi};
   const C v15[]={48.,60.,64.,65.};
   const C *co=i==1?v1:i==2?v2:i==3?v3:i==4?v4:v15;
   const int deg=i==1?6:i==2?4:3;
   C f,df;if(!poly(co,deg,z,f,df)){out.cutoff=true;break;}
   if(tiny(df)){if(std::abs(f)<1e-12){out.converged=true;out.basin=basin(z);}else uncertain_denominator(out,df);break;}
   C step=f/df;if(!finite(step)){out.cutoff=true;break;}
   if(std::abs(step)<1e-8*(1.+std::abs(z))){out.converged=true;out.basin=basin(z);break;}next=z-step;
  }else if(i==5){
   C a=(z+1.)*(z+2.),b=z*(z*z+4.*z+5.),den=b*(b-2.*a);
   if(tiny(den)){uncertain_denominator(out,den);break;}next=c+lambda*(1.+a*a/den);
   const C da=2.*z+3.,db=3.*z*z+8.*z+5.;
   const C dd=db*(b-2.*a)+b*(db-2.*da);
   multiplier=lambda*(2.*a*da*den-a*a*dd)/(den*den);has_multiplier=true;
  }else if(i==6){
   C f,g;if(!a48_special::erfc(1.-z/2.,f)||!a48_special::erfc(1.+z/2.,g)||tiny(g)||z.real()<-40.){out.cutoff=true;break;}
   const C expz=std::exp(-2.*z);
   next=c+lambda*expz*f/g;
   const C fp=std::exp(-(1.-z/2.)*(1.-z/2.))/std::sqrt(pi);
   const C gp=-std::exp(-(1.+z/2.)*(1.+z/2.))/std::sqrt(pi);
   multiplier=lambda*expz*((fp-2.*f)*g-f*gp)/(g*g);has_multiplier=true;
  }else if(i==7){
   if(std::abs(aux)<1e-12){out.pole=true;break;}
   const C hnew=w+lambda*(z-1.)*w/4.;
   next=z+lambda*(z*z/4.-(1.5*z+1.-w)/aux);w=hnew;
  }else if(i==8){
   const double B=aux*aux+2.*aux+2.;const C den=(aux+1.)*z*(z*z+aux*aux+2.);
   if(tiny(den)){uncertain_denominator(out,den);break;}const C num=(1.+2.*aux)*z*z+B;
   next=c-lambda*num/den;
   const C dp=(aux+1.)*(3.*z*z+aux*aux+2.);
   multiplier=-lambda*(2.*(1.+2.*aux)*z*den-num*dp)/(den*den);has_multiplier=true;
  }else if(i==9){
   C f,d;if(!a48_special::E_with_derivative(z,f,d)){out.cutoff=true;break;}
   if(tiny(d)){uncertain_denominator(out,d);break;}C step=f/d;
   if(!finite(step)){out.cutoff=true;break;}
   if(std::abs(step)<1e-8*(1.+std::abs(z))){out.converged=true;out.basin=basin(z);break;}next=z-step;
  }else if(i==10){
   C g;if(!spectral_resolvent(z,g)){out.cutoff=true;break;}next=c+lambda*g;
   if(std::abs(next-z)<1e-9*(1.+std::abs(z))){C dl,dh;
    if(resolve_derivative<224>(z,dl)&&resolve_derivative<448>(z,dh)&&
       std::abs(dl-dh)<2e-5*(1.+std::abs(dh))){multiplier=lambda*dh;has_multiplier=true;}}
  }else if(i==11){
   std::array<C,4> v;if(!heat(z/25.,v)||tiny(v[1])){out.cutoff=true;break;}
   const C s=v[3]/v[1]-1.5*(v[2]/v[1])*(v[2]/v[1]);next=c+lambda*(25./6636.)*s;
   if(std::abs(next-z)<1e-9*(1.+std::abs(z))){
    const double dz=1e-5*std::max(1.,std::abs(z));std::array<C,4> a,b;
    if(heat((z+dz)/25.,a)&&heat((z-dz)/25.,b)&&!tiny(a[1])&&!tiny(b[1])){
     const C sa=a[3]/a[1]-1.5*(a[2]/a[1])*(a[2]/a[1]);
     const C sb=b[3]/b[1]-1.5*(b[2]/b[1])*(b[2]/b[1]);
     multiplier=lambda*(25./6636.)*(sa-sb)/(2.*dz);has_multiplier=true;}}
  }else if(i==12){
   if(std::abs(z.real())>40.){out.cutoff=true;break;}
   if(std::abs(z)<1e-4){next=c+lambda*z/4.;multiplier=lambda/4.;}
   else{C den=z+std::sinh(z);if(tiny(den)){uncertain_denominator(out,den);break;}next=c+lambda*(std::cosh(z)-1.)/den;
    multiplier=lambda*z*std::sinh(z)/(den*den);}
   has_multiplier=true;
  }else if(i==13){
   C den=(1.-6.*z)*(1.+4.*z);if(tiny(den)){uncertain_denominator(out,den);break;}next=c+20.*lambda*(3.*z-1.)/den;
   multiplier=20.*lambda*(72.*z*z-48.*z+1.)/(den*den);has_multiplier=true;
  }else if(i==14){
   const C den=20.*(z*z-5.*z+1.);if(tiny(den)){uncertain_denominator(out,den);break;}
   if(std::abs(z-(4.-std::sqrt(15.)))<1e-8 || std::abs(z-(4.+std::sqrt(15.)))<1e-8 || std::abs(z-1.)<1e-8){out.converged=true;out.basin=basin(z);break;}
   next=z+(z*z-8.*z+1.)*(1.-z*z)/den;
  }else if(i==15){out.cutoff=true;break;}
  if(!finite(next)){out.cutoff=true;break;}
  if(i==5||i==6||i==8||i==10||i==11||i==12||i==13){
   if(has_multiplier && finite(multiplier) && std::abs(multiplier)<1. &&
      std::abs(next-z)<1e-9*(1.+std::abs(z))){z=next;out.converged=true;out.basin=basin(z);out.iterations=n+1;break;}
  }
  z=next;out.iterations=n+1;
 }
 out.final_z=z;
 if(!out.cutoff&&!out.pole&&!out.converged&&!out.escaped){out.field=true;out.value=.5+std::arg(z)/(2.*pi);}
 return out;
}
} // namespace a48_c
