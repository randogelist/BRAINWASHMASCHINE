#pragma once
// Numerical analytic continuations for the A heat-linear jet.
// Neither discrete iterations nor numerical evaluation are NSE time evolution.
// Failure is numerical/domain indeterminacy, never proof of a singularity.
#include "feff_a_borel_mirror.hpp"
#include "a_fourier_stream.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>

namespace borel_kernels {
using C=std::complex<double>;
constexpr double e=2.718281828459045235360287471352662498;
inline bool finite(C z){return std::isfinite(z.real())&&std::isfinite(z.imag());}

// Principal sheet of B(z)=e/2[(1-6z)/(1+4z)^(7/2)-3h(1+4z)/2].
// h is entire and implemented by the pre-existing Taylor evaluator with an
// analytic tail estimate and a conservative floating-point cancellation guard.
// Principal branch is cut along (-infinity,-1/4]. Extremely close to the cut
// numerical values are explicitly indeterminate; no continuation across it is
// silently inferred. The h evaluator's tail estimate is not a proof of total
// floating-point error. Domain cap comes from that evaluator (|4z|<=32).
inline bool borel(C z,C& result){
  if(!finite(z)||std::abs(z)>8.)return false;
  if(z.real()<=-.25 && std::abs(z.imag())<=1e-12*(1.+std::abs(z.real())))return false;
  const C s=1.+4.*z;
  if(std::abs(s)<1e-12)return false;
  C h; double tail=0.;
  if(!feff_a_borel_mirror::approx_h(s,h,&tail))return false;
  const C denom=std::pow(s,3.5);
  if(!finite(denom)||std::abs(denom)<1e-250)return false;
  const C singular=(1.-6.*z)/denom;
  const C corrected=singular-1.5*h;
  const double risk=e/2.*((1.5*tail)+32.*std::numeric_limits<double>::epsilon()*(std::abs(singular)+1.5*std::abs(h)));
  if(!finite(corrected)||!std::isfinite(risk)||risk>2e-9*(1.+std::abs(corrected)))return false;
  result=(e/2.)*corrected;
  return finite(result);
}

// S(z)=1/2 integral_0^infty e^-t(1+t)/(1-z(1+t)) dt.
// This is holomorphic on C\[0,1]. The cut and a narrow uncertainty strip
// immediately adjacent to it are rejected. 80/160-node Gauss-Laguerre rules
// reuse the vetted tables from the A Fourier renderer. When rules disagree,
// adaptive Simpson refinement is used. Agreement and adaptive error estimates
// are diagnostics, not formal interval certificates.
template<std::size_t N>
inline bool stieltjes_sum(C z,const a_fourier_stream::Node (&table)[N],C& out){
  struct WeightedNode { double u,weight; };
  // Nodes and converted weights are invariant across every pixel and orbit.
  static const std::array<WeightedNode,N> nodes=[&](){
    std::array<WeightedNode,N> a{};
    for(std::size_t i=0;i<N;++i){
      const double u=1./(4.*table[i].alpha);
      a[i]={u,.5*table[i].weight*std::pow(4.*a_fourier_stream::pi*u,1.5)*u};
    }
    return a;
  }();
  out=0.;
  for(const auto& p:nodes){
    const C d=1.-z*p.u;
    if(std::abs(d)<1e-15||!finite(d))return false;
    out+=p.weight/d;
  }
  return finite(out);
}
struct Adaptive {
  C z;
  int budget=16000;
  bool ok=true;
  C f(double t){
    if(--budget<0){ok=false;return {};}
    const double u=1.+t;
    const C d=1.-z*u;
    if(std::abs(d)<1e-15||!finite(d)){ok=false;return {};}
    C v=.5*std::exp(-t)*u/d;
    if(!finite(v))ok=false;
    return v;
  }
  C part(double a,double b,C fa,C fm,C fb,C whole,double tol,int depth){
    if(!ok)return {};
    const double m=(a+b)*.5,l=(a+m)*.5,r=(m+b)*.5;
    C fl=f(l),fr=f(r);
    if(!ok)return {};
    const C left=(m-a)*(fa+4.*fl+fm)/6.;
    const C right=(b-m)*(fm+4.*fr+fb)/6.;
    const C difference=left+right-whole;
    if(std::abs(difference)<=15.*tol)return left+right+difference/15.;
    if(depth<=0){ok=false;return {};}
    const C x=part(a,m,fa,fl,fm,left,tol*.5,depth-1);
    const C y=part(m,b,fm,fr,fb,right,tol*.5,depth-1);
    return x+y;
  }
  C interval(double a,double b,double tol){
    if(b<=a)return {};
    const double m=(a+b)*.5;
    const C fa=f(a),fm=f(m),fb=f(b);
    if(!ok)return {};
    return part(a,b,fa,fm,fb,(b-a)*(fa+4.*fm+fb)/6.,tol,25);
  }
};
inline bool stieltjes_adaptive(C z,C& out){
  Adaptive a{z}; out=0.;
  static constexpr double boundaries[]={0.,1.,2.,4.,8.,16.,32.,48.,64.,80.};
  const C q=1./z-1.;
  for(int k=0;k<9&&a.ok;++k){
    const double lo=boundaries[k],hi=boundaries[k+1];
    // Splitting at the projection of the pole prevents a narrow peak from
    // falling between all sampled points of the initial quadrature rule.
    if(q.real()>lo&&q.real()<hi){
      out+=a.interval(lo,q.real(),5e-11);
      out+=a.interval(q.real(),hi,5e-11);
    }else out+=a.interval(lo,hi,1e-10);
  }
  return a.ok&&finite(out);
}
inline bool stieltjes(C z,C& result){
  if(!finite(z)||std::abs(z)<1e-14||std::abs(z)>1e4)return false;
  // Positive real interval is the actual branch cut; the small strip catches
  // evaluation where a real-axis convention would be numerically ambiguous.
  if(z.real()>=0.&&z.real()<=1.&&std::abs(z.imag())<=1e-13*(1.+std::abs(z.real())))return false;
  const C q=1./z-1.;
  // Near a pole on the real integration path, guard against an unresolved
  // peak. Values are indeterminate here, not automatically poles of S.
  if(q.real()>=0.&&q.real()<=80.&&std::abs(q.imag())<.005)return false;
  C lo,hi;
  if(!stieltjes_sum(z,a_fourier_stream::nodes,lo)||
     !stieltjes_sum(z,a_fourier_stream::nodesHigh,hi))return false;
  // A pole within a unit distance of the integration path can be missed by
  // both fixed rules; use adaptive quadrature even if their sums agree.
  const bool near_path=q.real()>=0.&&q.real()<=40.&&std::abs(q.imag())<1.;
  if(near_path||std::abs(lo-hi)>2e-8*(1.+std::abs(hi))){
    C refined;
    if(!stieltjes_adaptive(z,refined))return false;
    result=refined;
  }else result=hi;
  return finite(result);
}
}
