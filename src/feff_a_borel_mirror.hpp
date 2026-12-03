#pragma once
// Fefferman-A linear-jet Borel continuation: finite numerical evaluation.
// Both recurrences below are designed dynamics, NOT NSE physical time.
#include "twenty_common.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <limits>

namespace feff_a_borel_mirror {
using C=twenty_common::C;
using Result=twenty_common::Result;
using LC=std::complex<long double>;
constexpr int max_terms=96;
inline bool finite(C z){return twenty_common::finite(z);}
inline bool finite_long(LC z){return std::isfinite(z.real())&&std::isfinite(z.imag());}
inline bool uses_c(int i){return i==0||i==1;}
inline bool uses_lambda(int i){return i==0||i==1;}

// h(s)=sum_{n>=0} a_n (1-s)^n,
// a_n=(2/3)*(5/2)_n/(n!)^2 * integral_0^1 u^(n+1)e^(-u)du.
// Coefficients use a convergent alternating series in long double, rather
// than subtracting nearly equal truncated values of e. All n are bounded.
struct Coefficients {
  std::array<long double,max_terms+2> value{},majorant{};
  std::array<int,257> order{};
  std::array<double,257> tail_bound{};
  Coefficients(){
    long double p=2.L/3.L;
    for(int n=0;n<max_terms+2;++n){
      long double integral=0.L, inv_factorial=1.L;
      for(int k=0;k<48;++k){
        integral+=inv_factorial/static_cast<long double>(n+2+k);
        inv_factorial/=-static_cast<long double>(k+1);
      }
      value[n]=p*integral;
      // Integral <= 1/(n+2), so this bounds the exact a_n analytically.
      majorant[n]=p/static_cast<long double>(n+2);
      const long double t=static_cast<long double>(n+1);
      p*=static_cast<long double>(n+2.5L)/(t*t);
    }
    // Radius bins round UP to the nearest 1/8. The selected order is based
    // solely on the analytic coefficient majorant, hence can be reused by
    // every pixel and orbit sharing the same radius bin.
    for(int bin=0;bin<=256;++bin){
      const long double radius=static_cast<long double>(bin)/8.L;
      long double power=1.L;order[bin]=-1;tail_bound[bin]=0.;
      for(int n=0;n<=max_terms;++n){
        const long double next_power=power*radius, nn=static_cast<long double>(n);
        const long double q=radius*(nn+3.5L)/((nn+2.L)*(nn+2.L));
        if(q<1.L){
          const long double tail=majorant[n+1]*next_power/(1.L-q);
          if(tail<=1e-13L){order[bin]=n;tail_bound[bin]=static_cast<double>(tail);break;}
        }
        power=next_power;
      }
    }
  }
};
inline const Coefficients& coefficients(){static const Coefficients table;return table;}

// Numerically evaluate h with an adaptive analytic tail bound. When N terms
// n=0..N are retained and R=|1-s|, q=R*(N+7/2)/(N+2)^2<1 gives tail
// <= majorant[N+1]*R^(N+1)/(1-q). The floating evaluation also uses long
// double Horner sums; the tail bound alone is not an interval proof. Reject
// excessive cancellation or failure to meet the finite accuracy budget.
inline bool approx_h(C s,C& value,double* analytic_tail=nullptr){
  if(!finite(s))return false;
  const C x=1.-s;
  const double radius=std::abs(x);
  if(!std::isfinite(radius)||radius>32.)return false;
  const auto& tab=coefficients();
  const int bin=std::min(256,static_cast<int>(std::ceil(radius*8.)));
  const int order=tab.order[bin];
  if(order<0)return false;
  C sum=static_cast<double>(tab.value[order]);
  double magnitude_bound=std::abs(sum);
  for(int n=order-1;n>=0;--n){
    sum=sum*x+static_cast<double>(tab.value[n]);
    magnitude_bound=magnitude_bound*radius+std::abs(static_cast<double>(tab.value[n]));
  }
  const double risk=(8.*order+16.)*std::numeric_limits<double>::epsilon()*magnitude_bound;
  if(!finite(sum)||!std::isfinite(risk))return false;
  if(risk>1e-10*(1.+std::abs(sum))){
    // Near severe cancellation, retry only these exceptional samples in
    // long-double arithmetic. A failed retry is numerically indeterminate.
    const LC lx(static_cast<long double>(x.real()),static_cast<long double>(x.imag()));
    LC refined=tab.value[order];
    for(int n=order-1;n>=0;--n)refined=refined*lx+tab.value[n];
    const long double refined_risk=(8.L*order+16.L)*std::numeric_limits<long double>::epsilon()*
                                    static_cast<long double>(magnitude_bound);
    if(!finite_long(refined)||!std::isfinite(refined_risk)||
       refined_risk>1e-10L*(1.L+std::abs(refined)))return false;
    sum=C(static_cast<double>(refined.real()),static_cast<double>(refined.imag()));
    if(!finite(sum))return false;
  }
  value=sum;if(analytic_tail)*analytic_tail=tab.tail_bound[bin];return true;
}
inline bool step(int mode,C z,C c,double lambda,C& next){
  if(mode<0||mode>1||!finite(z)||!finite(c)||!std::isfinite(lambda))return false;
  const C z2=z*z;
  if(!finite(z2))return false;
  if(lambda==0.) {next=z2+c;return finite(next);}
  C h;
  if(!approx_h(mode==0?z2:z,h))return false;
  const C z4=z2*z2,z7=z4*z2*z;
  if(mode==0)next=z2+lambda*z7*h+c;
  else if(mode==1)next=z2-(lambda*lambda)*z7*h*h+c;
  else return false;
  return finite(next);
}
inline Result evaluate(int i,C pixel,C c,double lambda,int iterations,double bailout){
  Result out;out.final_z=pixel;
  if(i<0||i>=2||!finite(pixel)||!finite(c)||!std::isfinite(lambda)){
    out.pole=true;return out;
  }
  // A bounded coordinate region protects finite floating-point evaluation;
  // the cap is numerical, not a proven escape radius for this entire map.
  const double cap=std::min(4.,twenty_common::cutoff(bailout));
  C z=pixel;
  for(int n=0;n<twenty_common::limit(iterations);++n){
    if(!finite(z)||std::abs(z)>cap){out.escaped=true;out.iterations=n;break;}
    out.trap=std::min(out.trap,std::abs(z));
    C next;
    if(!step(i,z,c,lambda,next)){out.pole=true;out.iterations=n;break;}
    z=next;out.iterations=n+1;
    if(std::abs(z)>cap){out.escaped=true;break;}
  }
  out.final_z=z;return out;
}
} // namespace feff_a_borel_mirror
