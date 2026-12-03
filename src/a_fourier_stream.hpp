#pragma once
// Fefferman-A Fourier and stream-level numerical portraits. All Newton
// iterations are added numerical dynamics, not physical NSE time.
#include "twenty_common.hpp"
#include <algorithm>
#include <cstddef>
#include <cmath>
#include <complex>

namespace a_fourier_stream {
using C=twenty_common::C;
using Result=twenty_common::Result;
constexpr double pi=3.141592653589793238462643383279502884;
constexpr double collision_s=0.5213797068045676;
constexpr double collision_sigma=-0.6743957186772592;
inline bool finite(C z){return twenty_common::finite(z);}
inline bool uses_c(int i){return i==3;}
inline bool uses_lambda(int i){return i==2;}
inline int phase_bin(C z){
  if(!finite(z))return 0;
  const int v=int(std::floor(24.*(std::arg(z)+pi)/(2.*pi)+.5));
  return (v%24+24)%24;
}
// Gauss-Laguerre 80/160-node finite approximations of
// g(s)=int_1^infinity exp(1-u)(4pi u)^(-3/2)exp(-s/(4u))du.
// Stored tables retain 32 and 48 dominant nodes; discarded table tails are
// <8e-19 and <3e-20, respectively, for Re(s)>=-80 (double coefficients).
// These tail figures are not bounds on the quadrature error. The derivative is
// differentiated in the same finite sum, ensuring an exact numerical pair.
// No global quadrature error bound is asserted; complex roots are approximate.
struct Node{double alpha,weight;};
static constexpr Node nodes[] = {
  {0.24558911552708934, 0.00098952027669598668},
  {0.22838560610870898, 0.0019135026161966901},
  {0.20281953747954609, 0.0021924845756945421},
  {0.17458191411936003, 0.0019568440911196566},
  {0.14768179212181615, 0.0014864945796188103},
  {0.12405516139175309, 0.0010042483825061475},
  {0.10419585505836583, 0.00061853785879006007},
  {0.087865361187600202, 0.00035241204407335215},
  {0.074555451083493277, 0.0001873313657528276},
  {0.063720816180228984, 9.3370720194012929e-05},
  {0.054873269684856597, 4.3760096660967114e-05},
  {0.047607983684056783, 1.9313763788003347e-05},
  {0.041601195858225012, 8.0329812630395076e-06},
  {0.036598283055512666, 3.1491070401409846e-06},
  {0.032400266241750984, 1.1634277618955065e-06},
  {0.028851723910396598, 4.0493393158297813e-07},
  {0.025830900443069755, 1.3271344948300505e-07},
  {0.023241944878001831, 4.09341711158768e-08},
  {0.02100894470131574, 1.1874748742993336e-08},
  {0.019071381418736818, 3.2377047195777591e-09},
  {0.017380678722449923, 8.2911655962226581e-10},
  {0.015897577940296878, 1.9926778342613119e-10},
  {0.014590135911052116, 4.4912462111703571e-11},
  {0.013432190498822563, 9.4854471529752375e-12},
  {0.012402178016698106, 1.8756435865735112e-12},
  {0.011482216390899962, 3.4695378180194748e-13},
  {0.010657389926751441, 5.9983930401843978e-14},
  {0.0099151878355502668, 9.6836309980484738e-15},
  {0.0092450607086625829, 1.4583548628129636e-15},
  {0.008638068005782415, 2.0467922818423919e-16},
  {0.0080865961978193474, 2.674327499962061e-17},
  {0.007584132088813476, 3.2494477990508003e-18}
};
static constexpr Node nodesHigh[] = {
  {0.24776807903296144, 0.00050743199235138707},
  {0.23867166007089571, 0.0010746688697453499},
  {0.22388327596645174, 0.0014316458732625812},
  {0.20549110699323692, 0.0015535444682272682},
  {0.18555510674825698, 0.0014818213775256031},
  {0.16569467366538165, 0.0012881346997652213},
  {0.14696501425047234, 0.0010423969843686533},
  {0.12992515060768572, 0.00079608531701211619},
  {0.11477789486018779, 0.00057908933749319363},
  {0.10150575903240526, 0.0004037705484421763},
  {0.089973486772215797, 0.00027103042272672435},
  {0.079994985745900846, 0.00017567105121266076},
  {0.071372562111913479, 0.00011017368974670791},
  {0.063917611534835106, 6.6951944455221485e-05},
  {0.057460024554637168, 3.9461035433187858e-05},
  {0.051851225237331655, 2.2571765376986528e-05},
  {0.046963890527463317, 1.2535071209268196e-05},
  {0.042690123158290211, 6.7601194116237399e-06},
  {0.038939054678805311, 3.5407904909350952e-06},
  {0.035634384608784035, 1.8012780918274049e-06},
  {0.032712095358038616, 8.8999368265010256e-07},
  {0.030118437797314102, 4.270625594958077e-07},
  {0.027808207501354709, 1.9900057725760371e-07},
  {0.025743295757789979, 9.0038043505762604e-08},
  {0.023891484522672889, 3.9550381758420356e-08},
  {0.022225450471564299, 1.6864272157568168e-08},
  {0.020721944545849982, 6.9793162918796365e-09},
  {0.019361116914683684, 2.8029814716139885e-09},
  {0.018125961499009764, 1.0922490530755974e-09},
  {0.017001858367780221, 4.1290301027257076e-10},
  {0.015976196078766415, 1.514011789972837e-10},
  {0.015038059281851097, 5.3838692813839436e-11},
  {0.014177969626740299, 1.8564036474516926e-11},
  {0.013387670265047358, 6.2057040000582738e-12},
  {0.012659946072258824, 2.0108422355545573e-12},
  {0.011988473204053125, 6.3148096079380983e-13},
  {0.011367692804614162, 1.9216057462052245e-13},
  {0.010792704654915395, 5.6652084102138372e-14},
  {0.010259177331020979, 1.6178571612901131e-14},
  {0.0097632720730069424, 4.4746747248349669e-15},
  {0.0093015780740384919, 1.1984039903984994e-15},
  {0.0088710573105563947, 3.1073346501915008e-16},
  {0.0084689973677619188, 7.7989710803491306e-17},
  {0.0080929709851066903, 1.8943990532127001e-17},
  {0.0077408012666309745, 4.4525588640894323e-18},
  {0.0074105316805965441, 1.0124411424716583e-18},
  {0.0071004001197846013, 2.2267337841987556e-19},
  {0.0068088164143506949, 4.7360929443281548e-20}
};
template<std::size_t N>
inline bool theta_sum(C s,const Node (&table)[N],C& g,C& dg,double& mass,double& derivative_mass){
  g=0.;dg=0.;mass=0.;derivative_mass=0.;
  for(const auto& q:table){
    const C term=q.weight*std::exp(-q.alpha*s);
    if(!finite(term))return false;
    g+=term;dg-=q.alpha*term;mass+=std::abs(term);
    derivative_mass+=q.alpha*std::abs(term);
  }
  return finite(g)&&finite(dg)&&std::isfinite(mass)&&std::isfinite(derivative_mass);
}
inline bool theta(C s,C& g,C& dg,double& mass){
  if(!finite(s)||std::abs(s)>80.)return false;
  double dm;
  if(!theta_sum(s,nodes,g,dg,mass,dm))return false;
  // Escalate complex high-frequency points and candidate zeros to the
  // 160-node rule. Agreement is an empirical error indicator, not a proof
  // of an integral error bound; disagreement is numerical indeterminacy.
  if(std::abs(s)>32. || std::abs(g)<1e-7*mass ||
     std::abs(2.*g+2.*s*dg)<1e-6*(2.*mass+2.*std::abs(s)*dm) ||
     std::abs(3.*g+2.*s*dg)<1e-6*(3.*mass+2.*std::abs(s)*dm)){
    C hi,hid;double hm,hdm;
    if(!theta_sum(s,nodesHigh,hi,hid,hm,hdm))return false;
    constexpr double agreement=1e-5;
    if(std::abs(hi-g)>agreement*std::max(1e-300,hm) ||
       std::abs(hid-dg)>agreement*std::max(1e-300,hdm))return false;
    g=hi;dg=hid;mass=hm;
  }
  return true;
}
// Maps of -z²g(z²) (multiplicity 2) and z³g(z²) (multiplicity 3).
// The squared coordinate mode is computed without selecting a square root.
inline Result fourier_newton(C z,int multiplicity,bool square_chart,int iterations){
  Result out;const int limit=twenty_common::limit(iterations);
  for(int n=0;n<limit;++n){
    if(!finite(z)){out.escaped=true;out.iterations=n;break;}
    const C s=square_chart?z:z*z;
    if(!finite(s)||std::abs(s)>80.){out.escaped=true;out.iterations=n;break;}
    if(std::abs(z)<(square_chart?1e-14:1e-7)){
      out.converged=true;out.basin=0;out.iterations=n;break;
    }
    C g,dg;double mass;
    if(!theta(s,g,dg,mass)){out.pole=true;out.iterations=n;break;}
    out.trap=std::min(out.trap,std::abs(g));
    const C den=double(multiplicity)*g+2.*s*dg;
    const double dscale=double(multiplicity)*mass+2.*std::abs(s)*std::abs(dg);
    if(std::abs(den)<1e-13*std::max(1e-300,dscale)){
      out.pole=true;out.iterations=n;break;
    }
    const C ratio=(double(multiplicity-1)*g+2.*s*dg)/den;
    const C step=(square_chart?C(1.):z)*g/den;
    if(std::abs(g)<1e-10*std::max(1e-300,mass) && std::abs(step)<1e-6){
      out.converged=true;out.basin=1+phase_bin(z);out.iterations=n;break;
    }
    const C next=square_chart?z*ratio*ratio:z*ratio;
    if(!finite(next)){out.escaped=true;out.iterations=n+1;break;}
    z=next;out.iterations=n+1;
  }
  out.final_z=z;return out;
}
// D_sigma(s)=s+(sigma/2)*exp(s)*(s+1)^2/(s+2).  For Re(s)>0
// numerator and derivative are both multiplied by exp(-s), preventing
// unnecessary overflow. Original pole s=-2 is a removable Newton fixed point
// for sigma!=0. At sigma=0 the entire function is D(s)=s.
inline Result stream_newton(C z,C sigma,int iterations,double bailout){
  Result out;const int limit=twenty_common::limit(iterations);
  const double cap=std::min(1000.,std::max(64.,twenty_common::cutoff(bailout)));
  if(!finite(z)||!finite(sigma)){out.pole=true;out.final_z=z;return out;}
  for(int n=0;n<limit;++n){
    if(!finite(z)||std::abs(z)>cap){out.escaped=true;out.iterations=n;break;}
    out.trap=std::min(out.trap,std::abs(z));
    // At the real branch collision the Newton quotient has a removable 0/0
    // (double zero, multiplier 1/2). This is a finite tolerance test.
    if(std::abs(sigma-C(collision_sigma,0.))<1e-13 &&
       std::abs(z-C(collision_s,0.))<1e-7){
      out.converged=true;out.basin=0;out.iterations=n;break;
    }
    if(std::abs(sigma)==0.){
      z=0.;out.converged=true;out.basin=0;out.iterations=n+1;break;
    }
    const C a=z+1.,b=z+2.,p=z*z+4.*z+5.;
    const C d=sigma*.5;
    C numer,den;double numscale,denscale;
    if(z.real()>0.){
      const C q=std::exp(-z);
      numer=z*b*q+d*a*a;
      den=b*b*q+d*a*p;
      numscale=std::abs(z*b*q)+std::abs(d*a*a);
      denscale=std::abs(b*b*q)+std::abs(d*a*p);
    }else{
      const C q=std::exp(z);
      numer=z*b+d*q*a*a;
      den=b*b+d*q*a*p;
      numscale=std::abs(z*b)+std::abs(d*q*a*a);
      denscale=std::abs(b*b)+std::abs(d*q*a*p);
    }
    if(!finite(numer)||!finite(den)||!std::isfinite(numscale)||!std::isfinite(denscale)){
      out.escaped=true;out.iterations=n;break;
    }
    if(std::abs(den)<1e-14*std::max(1e-300,denscale)){out.pole=true;out.iterations=n;break;}
    const C delta=numer*b/den;
    if(!finite(delta)){out.pole=true;out.iterations=n;break;}
    // Original function is undefined at -2; its Newton continuation is a
    // repelling fixed point, not a zero of the original function.
    if(std::abs(b)>1e-8 && std::abs(numer)<1e-10*std::max(1e-300,numscale) &&
       std::abs(delta)<1e-7){
      out.converged=true;
      if(std::abs(sigma.imag())<1e-10 && sigma.real()<0. && std::abs(z.imag())<1e-5 && z.real()>0.)
        out.basin=(z.real()<collision_s)?0:1;
      else out.basin=2+phase_bin(z);
      out.iterations=n;break;
    }
    z-=delta;out.iterations=n+1;
  }
  out.final_z=z;return out;
}
inline Result evaluate(int i,C pixel,C c,double lambda,int iterations,double bailout){
  if(i==0)return fourier_newton(pixel,2,false,iterations);
  if(i==1)return fourier_newton(pixel,2,true,iterations);
  if(i==2)return stream_newton(pixel,C(lambda,0.),iterations,bailout);
  if(i==3)return stream_newton(c,pixel,iterations,bailout);
  if(i==4)return fourier_newton(pixel,3,false,iterations);
  if(i==5)return fourier_newton(pixel,3,true,iterations);
  Result out;out.pole=true;out.final_z=pixel;return out;
}
} // namespace a_fourier_stream
