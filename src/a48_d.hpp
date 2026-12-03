#pragma once
// Twelve synthetic complex portraits derived from A datum/jet identities.
// Discrete iteration is not Navier-Stokes time. Numerical guards are cutoffs.
#include "a48_spec.hpp"
#include "twenty_common.hpp"
#include "a_fourier_stream.hpp"
#include "feff_a_extra_maps.hpp"
#include "a48_special.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
namespace a48_d {
using C=twenty_common::C;using Result=twenty_common::Result;
constexpr double pi=3.1415926535897932384626433832795;
inline bool finite(C z){return twenty_common::finite(z);}
inline bool tiny(C z){return std::abs(z)<1e-13;}
inline int phase(C z){return a_fourier_stream::phase_bin(z);}
inline constexpr a48_common::Spec specs[12]={
 {"A Radial Maximum Newton","N[P], P=(z^2+2z-1)(z^2+3z+5)",-.5,0.,6.,0.,100,false,false,false,false,false,"",0.,0.,0.,0.,0.,1},
 {"A Axial Velocity Newton","N[x] of -4 exp(-x^2)(x^2+2)/(x^2+1)^2",0.,0.,5.,0.,100,false,false,false,false,false,"",0.,0.,0.,0.,0.,1},
 {"A Strain Vorticity Ratio","z_next=c+lambda*(-(5-2T)/(3-2T(1-2chi)))",0.,0.,5.,.7,100,true,true,true,true,false,"chi",0.,1.,.5,.1,.2,0},
 {"A Coplanar Triad Five","z_next=c+lambda*z*(z^2-1)^2/(z^2+2z+5)",0.,0.,1.5,.7,100,true,true,true,false,false,"",0.,0.,0.,0.,0.,0},
 {"A Jet Logarithmic","z_next=c+lambda*(z/(1-exp(-z))-1)",0.,0.,9.,.7,80,true,true,true,false,false,"",0.,0.,0.,.1,.2,0},
 {"A Jet Coth Lattice","z_next=c+lambda*(z/2*coth(z/2)-1)",0.,0.,8.,.8,100,true,true,true,false,false,"",0.,0.,0.,0.,0.,0},
 {"A Gamma Jet Cross Ratio","z_next=c+lambda*E(z-1)E(z+1)/E(z)^2",0.,0.,5.,.7,45,true,true,true,false,false,"",0.,0.,0.,0.,0.,0},
 {"A Second Borel Entire","z_next=c+lambda*z*C(z), C=sum (-1)^n m_n z^n/(n!)^3",.2,0.,.2,.7,50,true,true,true,false,false,"",0.,0.,0.,0.,0.,0},
 {"A Spectral Echo","z_next=c+lambda*(125/99)*(A3(2z/25)-A3(z/25)^2)",0.,0.,3.5,1.,100,true,true,true,false,false,"",0.,0.,0.,0.,0.,0},
 {"A Christoffel Jet Newton","N[K4], three positive Christoffel-weighted roots",140.,0.,400.,0.,100,false,false,false,false,false,"",0.,0.,0.,0.,0.,1},
 {"A Three Node Memory","dimensionless Euler R''=(3R-s1)R'-R^3+s1R^2-s2R+s3",1.,0.,5.,.03,120,false,true,true,false,false,"",0.,0.,0.,-.792,0.,1},
 {"A Moment Gamma Index","z_next=c+lambda*(2e/(3sqrt(pi)))*4^z*Gamma(z+5/2)*Gamma(z+2,1)",-1.,0.,6.,.03,50,true,true,true,false,false,"",0.,0.,0.,-.3,.1,1}
};
// Entire E-series divided by factorials; compensated long-double arithmetic;
// error test catches cancellation and an explicit bound prevents overflow.
inline bool second_borel(C z,C& out,C* deriv=nullptr){
 if(!finite(z)||std::abs(z)>6.)return false;
 using LC=std::complex<long double>;LC zz(z.real(),z.imag()),term=1.,dt=0.,sum=1.,dsum=0.;
 long double E=2.L,invfac=1.L,mass=1.L,dmass=0.;bool done=false;
 for(int n=0;n<220;++n){
  invfac/=static_cast<long double>(n+2);long double En=E+invfac;
  long double ratio=static_cast<long double>((2*n+5)*(2*n+4))/static_cast<long double>((n+1)*(n+1)*(n+1))*(En/E);
  LC old=term;dt=dt*(-zz*ratio)-old*ratio;term=old*(-zz*ratio);sum+=term;dsum+=dt;
  mass+=std::abs(term);dmass+=std::abs(dt);E=En;
  if(n>40 && std::abs(term)<1e-19L*(1.L+std::abs(sum)) && std::abs(dt)<1e-19L*(1.L+std::abs(dsum))){done=true;break;}
 }
 if(!done || !std::isfinite(mass)||!std::isfinite(dmass))return false;
 long double risk=1600.L*std::numeric_limits<long double>::epsilon();
 if(risk*mass>1e-8L*(1.L+std::abs(sum)) || (deriv&&risk*dmass>1e-8L*(1.L+std::abs(dsum))))return false;
 out=C(double(sum.real()),double(sum.imag()));if(deriv)*deriv=C(double(dsum.real()),double(dsum.imag()));
 return finite(out)&&(!deriv||finite(*deriv));
}
inline bool jet_log(C z,C& out){
 if(!finite(z)||std::abs(z)>50.||z.real() < -80.)return false;
 if(std::abs(z)<.02){const C z2=z*z;out=z/2.+z2/12.-z2*z2/720.+z2*z2*z2/30240.;return finite(out);}
 C d=1.-std::exp(-z);if(tiny(d))return false;out=z/d-1.;return finite(out);
}
inline bool gamma_cross(C z,C& out){
 C a,b,d;if(!a48_special::E(z-1.,a)||!a48_special::E(z+1.,b)||!a48_special::E(z,d)||tiny(d))return false;
 out=a*b/(d*d);return finite(out);
}
inline C christoffel(C z){return ((13148857.*z-5421462684.)*z+500494897188.)*z-9414361202400.;}
inline C christoffel_derivative(C z){return (3.*13148857.*z-2.*5421462684.)*z+500494897188.;}
struct Jacobi3 { std::array<double,3> roots{},weight{};
 static long double p(long double x){return ((84557.L*x-24647139.L)*x+1489885488.L)*x-16567559820.L;}
 Jacobi3(){
  const long double left[]={14.L,63.L,213.L},right[]={15.L,65.L,214.L};
  for(int j=0;j<3;++j){long double lo=left[j],hi=right[j],f=p(lo);for(int k=0;k<100;++k){long double mid=(lo+hi)/2.;if((p(mid)>0)==(f>0))lo=mid;else hi=mid;}long double x=(lo+hi)/2.;
   const long double a1=755.L/9.L,a2=12632581.L/69183.L,b2=3443776.L/891.L;
   const long double dp=(3.L*84557.L*x-2.L*24647139.L)*x+1489885488.L;
   roots[j]=double(x);weight[j]=double(84557.L*((x-a1)*(x-a2)-b2)/dp);
  }
 }
};
inline const Jacobi3& J3(){static const Jacobi3 j;return j;}
inline bool echo(C z,C& out){
 if(!finite(z)||std::abs(z)>20.)return false;const auto& j=J3();C e[3];
 for(int k=0;k<3;++k){e[k]=-j.roots[k]*z/25.;if(e[k].real()>80.)return false;}
 // Exact variance identity avoids catastrophic cancellation at z≈0.
 // Stable expm1 also resolves small spectral gaps accurately.
 C sum=0.;for(int i=0;i<3;++i)for(int k=i+1;k<3;++k){
  C delta=std::exp(e[i])*feff_a_extra_maps::expm1_complex(e[k]-e[i]);
  sum+=j.weight[i]*j.weight[k]*delta*delta;
 }
 out=(125./99.)*sum;return finite(out);
}
// Status: 0=finite value, 1=explicit divisor singularity, 2=numerical cutoff.
inline int scalar_step(int i,C z,C c,double lambda,double aux,C& next){
 if(i==2){
  const C z2=z*z,D=(z+1.)*(z2+4.*z+5.),N=z*(z2*z+6.*z2+15.*z+16.);
  const C divisor=3.*D-2.*N*(1.-2.*aux);if(tiny(divisor))return 1;
  next=c-lambda*(5.*D-2.*N)/divisor;
 }else if(i==3){const C z2=z*z,den=z2+2.*z+5.;if(tiny(den))return 1;next=c+lambda*z*(z2-1.)*(z2-1.)/den;
 }else if(i==4||i==5){C L;if(!jet_log(z,L))return 2;next=c+lambda*(i==4?L:L-z/2.);
 }else if(i==6){C F;if(!gamma_cross(z,F))return 2;next=c+lambda*F;
 }else if(i==7){C F;if(!second_borel(z,F))return 2;next=c+lambda*z*F;
 }else if(i==8){C F;if(!echo(z,F))return 2;next=c+lambda*F;
 }else if(i==11){C F;if(!a48_special::moment(z,F))return 2;next=c+lambda*F;
 }else return 2;
 return finite(next)?0:2;
}
inline Result evaluate(int i,C pixel,C c,double lambda,double aux,int iterations,double bailout,bool julia){
 Result out;C z=pixel,y=c;const int lim=twenty_common::limit(iterations);out.final_z=z;
 if(i<0||i>=12||!finite(z)||!finite(c)||!std::isfinite(lambda)||!std::isfinite(aux)){out.cutoff=true;return out;}
 if(!julia && specs[i].dual){c=pixel;
  if(i==4)z=C(2.088843015613044,7.461489285654254);
  else if(i==6)z=C(.066190339819862609,2.4979004180211195);
  else if(i==7)z=.02468604406226714;
  else if(i==11)z=-1.9729124546317816;
  else z=0.;
 }
 double cap=std::max(12.,twenty_common::cutoff(bailout));
 if(i==4||i==5)cap=std::max(cap,30.);
 if(i==9)cap=std::max(cap,600.);
 double field=0.;int count=0;
 for(int n=0;n<lim;++n){out.iterations=n;if(!finite(z)||!finite(y)){out.cutoff=true;break;}
  if(std::abs(z)>cap||(i==10&&std::abs(y)>cap)){out.cutoff=true;break;}
  out.trap=std::min(out.trap,std::abs(z)); field+=1./(1.+std::abs(z));++count;C next=z;
  if(i==0){
   const C roots[]={C(std::sqrt(2.)-1.,0),C(-1.-std::sqrt(2.),0),C(-1.5,std::sqrt(11.)/2.),C(-1.5,-std::sqrt(11.)/2.)};
   bool done=false;for(int j=0;j<4;++j)if(std::abs(z-roots[j])<1e-8){out.converged=true;out.basin=j;done=true;break;}if(done)break;
   C z2=z*z,den=4.*z2*z+15.*z2+20.*z+7.;if(tiny(den)){out.pole=true;break;}next=(3.*z2*z2+10.*z2*z+10.*z2+5.)/den;
  }else if(i==1){
   const C roots[]={C(0.,std::sqrt(2.)),C(0.,-std::sqrt(2.))};bool done=false;for(int j=0;j<2;++j)if(std::abs(z-roots[j])<1e-8){out.converged=true;out.basin=j;done=true;break;}if(done)break;
   C z2=z*z,den=2.*z*(z2*z2+4.*z2+5.);if(tiny(den)){out.pole=true;break;}next=z+(z2+1.)*(z2+2.)/den;
  }else if((i>=2 && i<=8)||i==11){
   const int status=scalar_step(i,z,c,lambda,aux,next);
   if(status){if(status==1)out.pole=true;else out.cutoff=true;break;}
  }else if(i==9){
   constexpr double roots[]={25.33632974,97.68272013,289.29531966}; // final classification is residual-based
   C p=christoffel(z),d=christoffel_derivative(z);if(tiny(d)){out.pole=true;break;}C step=p/d;
   if(std::abs(step)<1e-8 && std::abs(p)<1e-7*(1.+std::abs(d))){int best=0;for(int k=1;k<3;++k)if(std::abs(z-roots[k])<std::abs(z-roots[best]))best=k;out.converged=true;out.basin=best;break;}next=z-step;
  }else if(i==10){
   const double s1=24647139./84557./25.,s2=1489885488./84557./625.,s3=16567559820./84557./15625.;
   C ny=y+lambda*((3.*z-s1)*y-z*z*z+s1*z*z-s2*z+s3);next=z+lambda*y;y=ny;
  }
  if(!finite(next)){out.cutoff=true;break;}
  if(i>=2 && i!=9 && i!=10 && std::abs(next-z)<1e-9){
   // A small residual alone can occur at a repelling fixed point. Confirm a
   // locally attracting multiplier numerically before assigning a basin.
   const double h=1e-5*(1.+std::abs(z));C fp,fm;
   if(scalar_step(i,z+h,c,lambda,aux,fp)==0 && scalar_step(i,z-h,c,lambda,aux,fm)==0 && std::abs((fp-fm)/(2.*h))<.98){
    z=next;out.converged=true;out.basin=phase(z);out.iterations=n+1;break;
   }
  }
  z=next;out.iterations=n+1;
 }
 out.final_z=z;
 if(!out.cutoff&&!out.pole&&!out.escaped&&!out.converged&&count>0){out.field=true;out.value=std::clamp(.35*field/count+.65*(.5+std::arg(z)/(2.*pi)),0.,1.);}
 return out;
}
}
