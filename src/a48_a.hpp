#pragma once
// Exact A-datum identities; all discrete maps are designed visualizations.
#include "twenty_common.hpp"
#include "a48_spec.hpp"
#include "borel_ten.hpp"
#include <array>
#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>

namespace a48_a {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline constexpr a48_common::Spec specs[10]={
 {"A Vorticity Shell Newton","Newton: -2z^4-7z^3-5z^2+13z+25",0.,0.,5.,0.,120,false,false,false,false,false,"",0.,1.,0.,0.,0.,1},
 {"A Pressure Pencil Newton","Newton: L_chi; parameter plane pixel=complex chi",0.,0.,4.,.5,120,true,false,true,false,false,"",0.,1.,0.,0.,0.,1},
 {"A Pressure Strain Angles","c+lambda*chi_Q(T(z)) or chi_D(T(z))",0.,0.,4.,.7,120,true,true,true,true,true,"Angle: 0=pressure, 1=collision",0.,1.,0.,-.35,.2,0},
 {"A Strain Collision Newton","Newton: G_chi; parameter plane pixel=complex chi",0.,0.,4.,.5,120,true,false,true,false,false,"",0.,1.,0.,0.,0.,1},
 {"A Projected Triad","c+lambda*z^2*(z^2+3)/(z^2+5)",0.,0.,3.,.4,120,true,true,true,false,false,"",0.,1.,0.,-.35,.2,0},
 {"A Triad Direction","c-lambda*(3z^2+5)/(2z(z^2+3))",0.,0.,4.,.7,120,true,true,true,false,false,"",0.,1.,0.,-.35,.2,0},
 {"A Pressure Ratio","c+2lambda/(z^2+3)",0.,0.,4.,.7,120,true,true,true,false,false,"",0.,1.,0.,-.35,.2,0},
 {"A Transverse Coherence","c+lambda*z^2/((z^2+w^2)(1+w^2))",0.,0.,4.,1.,120,true,true,true,true,false,"Gram w",.1,2.,1.,-.35,.2,0},
 {"A Heat Time Jet Newton","Newton: exact finite linear heat jet P_N",.04,0.,.3,0.,120,false,false,false,true,true,"Jet order N",2.,8.,4.,0.,0.,1},
 {"A Jet Root-Unity Filter","c+lambda*z^2*D_d(z); roots of unity filter",0.,0.,3.,.7,120,true,true,true,true,true,"Symmetry d",2.,8.,3.,-.35,.2,0}
};
constexpr double pi=3.141592653589793238462643383279502884;
inline bool isfinite_c(C z){return twenty_common::finite(z);}
inline bool tiny_den(C z){return std::abs(z)<1e-14;}
inline bool dual(int i){return i==1||i==2||i==3||i==4||i==5||i==6||i==7||i==9;}
inline bool uses_c(int i){return i==2||i==4||i==5||i==6||i==7||i==9;}
inline bool uses_lambda(int i){return i==1||i==2||i==3||i==4||i==5||i==6||i==7||i==9;}
inline bool uses_aux(int i){return i==2||i==7||i==8||i==9;}
inline int degree(double x){return int(std::lround(std::clamp(x,2.,8.)));}
inline int phase(C z){return a_fourier_stream::phase_bin(z);}
// Ascending-order coefficient polynomial with derivative and coefficient scale.
inline void polynomial(const std::array<C,9>& a,int d,C z,C& p,C& dp,double& scale){
 p=a[d];dp=0.;scale=std::abs(a[d]);const double az=std::abs(z);
 for(int k=d-1;k>=0;--k){dp=dp*z+p;p=p*z+a[k];scale=scale*az+std::abs(a[k]);}
}
inline std::array<C,9> vorticity(){std::array<C,9>a{};a[0]=25.;a[1]=13.;a[2]=-5.;a[3]=-7.;a[4]=-2.;return a;}
inline std::array<C,9> pressure(C chi){std::array<C,9>a{};a[0]=35.*chi-20.;a[1]=31.*chi-4.;a[2]=5.*chi+10.;a[3]=8.-5.*chi;a[4]=2.-2.*chi;return a;}
inline std::array<C,9> collision(C chi){std::array<C,9>a{};a[0]=125.*chi-80.;a[1]=97.*chi-16.;a[2]=5.*chi+40.;a[3]=32.-23.*chi;a[4]=8.-8.*chi;return a;}
inline std::array<C,9> heat_jet(int n){
 std::array<C,9>a{};double E=2.,invfactorial=1.,coeff=1.;a[0]=1.;
 for(int k=1;k<=n;++k){invfactorial/=double(k+1);const double Enew=E+invfactorial;
   coeff*=-double((2*k+3)*(2*k+2))/double(k)*Enew/E;E=Enew;a[k]=coeff;}
 return a;
}
// H_d filter: exact geometric/Taylor sum for |z|<0.85; root-of-unity formula
// otherwise. Failure is numerical indeterminacy, not evidence of singularity.
inline bool jet_filter(C z,int d,C& out){
 if(!isfinite_c(z))return false;
 if(std::abs(z)<.85){
  const C t=std::pow(z,d); C power=1.,sum=0.;double E=1.,invfac=1.;int last=0;
  for(int k=0;k<240;++k){
   const int target=2+k*d;
   while(last<target){++last;invfac/=double(last);E+=invfac;}
   const C term=(2./3.)*E*power;sum+=term;
   if(k>0 && std::abs(term)<1e-15*(1.+std::abs(sum))){out=sum;return isfinite_c(out);}
   power*=t;
  }
  return false;
 }
 C sum=0.; double magnitude=0.;
 for(int j=0;j<d;++j){const C omega=std::polar(1.,2.*pi*j/d);C h,dh;
  if(!borel_ten::jet_generator(z*omega,h,dh))return false;
  const C term=std::conj(omega)*h;sum+=term;magnitude+=std::abs(term);
 }
 const C den=double(d)*z;if(tiny_den(den))return false;
 if(std::numeric_limits<double>::epsilon()*64.*magnitude>1e-10*(1.+std::abs(sum)))return false;
 out=sum/den;return isfinite_c(out);
}
inline bool rational(C num,C den,C dnum,C dden,C& f,C& df){
 if(!isfinite_c(num)||!isfinite_c(den)||tiny_den(den))return false;
 f=num/den;df=(dnum-f*dden)/den;return isfinite_c(f)&&isfinite_c(df);
}
inline Result evaluate(int i,C pixel,C c,double lambda,double aux,int iterations,double bailout,bool julia){
 Result o;C z=pixel;const int limit=twenty_common::limit(iterations);
 if(i<0||i>9||!isfinite_c(pixel)||!isfinite_c(c)||!std::isfinite(lambda)||!std::isfinite(aux)){o.cutoff=true;return o;}
 C chi(lambda,0.);
 if(!julia && dual(i)){
   if(i==1||i==3){chi=pixel;z=.5;}
   else{c=pixel;z=0.;if(i==5)z=std::sqrt(C(-1.,2.));}
 }
 const double cap=std::max(16.,twenty_common::cutoff(bailout));
 double avg=0.;int samples=0;
 for(int n=0;n<limit;++n){
  o.iterations=n;if(!isfinite_c(z)||std::abs(z)>cap){o.cutoff=true;break;}
  o.trap=std::min(o.trap,std::abs(z));avg+=1./(1.+std::abs(z));++samples;
  C next=z,df=0.;bool derivative=false;
  if(i==0||i==1||i==3||i==8){
   auto coeff=i==0?vorticity():i==1?pressure(chi):i==3?collision(chi):heat_jet(degree(aux));
   int d=i==8?degree(aux):4;while(d>0&&std::abs(coeff[d])<1e-15)--d;
   C f,dfp;double scale;polynomial(coeff,d,z,f,dfp,scale);
   if(!isfinite_c(f)||!isfinite_c(dfp)||!std::isfinite(scale)){o.cutoff=true;break;}
   if(tiny_den(dfp)){o.pole=true;break;}
   const C step=f/dfp;
   if(std::abs(f)<=1e-10*std::max(1.,scale)&&std::abs(step)<1e-8*(1.+std::abs(z))){o.converged=true;o.basin=phase(z);break;}
   next=z-step;
  }else if(i==2){
   // Pressure-source and meridional collision angles, as rational functions.
   const C p=z*z+4.*z+5.,dp=2.*z+4.;
   const C q=z*z*z+6.*z*z+15.*z+16.,dq=3.*z*z+12.*z+15.;
   const C den=(1.+z)*p,dden=p+(1.+z)*dp,num=z*q,dnum=q+z*dq;
   const bool coll=aux>=.5;const double a=coll?16.:4.,b=coll?8.:2.,v=coll?25.:7.;
   C f;if(!rational(a*den-b*num,v*den-b*num,a*dden-b*dnum,v*dden-b*dnum,f,df)){o.pole=true;break;}
   next=c+lambda*f;df*=lambda;derivative=true;
  }else if(i==4){
   const C z2=z*z,den=z2+5.;C f;
   if(!rational(z2*(z2+3.),den,4.*z*z2+6.*z,2.*z,f,df)){o.pole=true;break;}
   next=c+lambda*f;df*=lambda;derivative=true;
  }else if(i==5){
   const C z2=z*z,den=2.*z*(z2+3.);C f;
   if(!rational(-(3.*z2+5.),den,-6.*z,6.*z2+6.,f,df)){o.pole=true;break;}
   next=c+lambda*f;df*=lambda;derivative=true;
  }else if(i==6){
   const C den=z*z+3.;C f;if(!rational(2.,den,0.,2.*z,f,df)){o.pole=true;break;}
   next=c+lambda*f;df*=lambda;derivative=true;
  }else if(i==7){
   const double w=aux;if(std::abs(w)<1e-14){o.cutoff=true;break;}
   const C den=(z*z+w*w)*(1.+w*w),dden=2.*z*(1.+w*w);C f;
   if(!rational(z*z,den,2.*z,dden,f,df)){o.pole=true;break;}
   next=c+lambda*f;df*=lambda;derivative=true;
  }else if(i==9){
   C D;if(!jet_filter(z,degree(aux),D)){o.cutoff=true;break;}
   next=c+lambda*z*z*D;
  }
  if(!isfinite_c(next)){o.cutoff=true;break;}
  if(derivative && std::abs(next-z)<1e-9 && std::abs(df)<1.){
   z=next;o.converged=true;o.basin=phase(z);o.iterations=n+1;break;
  }
  z=next;o.iterations=n+1;
 }
 o.final_z=z;
 // Finite survivor observable; this is not an infinite-time classification.
 if(!o.cutoff&&!o.pole&&!o.escaped&&!o.converged&&samples){o.field=true;o.value=avg/samples;}
 return o;
}
} // namespace a48_a
