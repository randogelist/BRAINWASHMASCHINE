#pragma once
// Five explicit finite-map descendants of the A_DAGGER cusp proposal.
// These numerical portraits do not certify an Evans zero, NSE theorem,
// bifurcation, or mathematical fractality. CPU double; no branch choices.
#include "a48_spec.hpp"
#include "twenty_common.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace a_dagger_five {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline constexpr int count=5;
inline constexpr double beta=.35,kappa=.35;
inline constexpr a48_common::Spec specs[count]={
 {"A_DAGGER Cusp Halley", "z-2 P P'/(2 P'^2-P P''); P=z^3+(lambda-lambda*)z+gamma",0.,0.,3.6,.35,144,true,true,true,true,false,"Critical lambda*",0.,.5,.15,.12,.04,1},
 {"A_DAGGER Cusp Chebyshev", "z-P/P'-P'' P^2/(2 P'^3); P=z^3+(lambda-lambda*)z+gamma",0.,0.,3.6,.35,144,true,true,true,true,false,"Critical lambda*",0.,.5,.15,.12,.04,1},
 {"A_DAGGER Discriminant Lift", "z-F/F'; F=-4(delta+z^2)^3-27 gamma^2; delta=lambda-lambda*",0.,0.,3.6,.35,160,true,true,true,true,false,"Critical lambda*",0.,.5,.15,.10,.03,1},
 {"A_DAGGER Reciprocal Cusp", "z-P(J)/[(3 J^2+delta)(1-.35/z^2)]; J=z+.35/z; z!=0",0.,0.,3.6,.35,160,true,true,true,true,false,"Critical lambda*",0.,.5,.15,.12,.04,1},
 {"A_DAGGER Inertial Cusp", "z'=z-P/P'+.35(z-w); w'=z; w0=0; P=z^3+delta z+gamma",0.,0.,3.6,.35,192,true,true,true,true,false,"Critical lambda*",0.,.5,.15,.12,.04,1}
};

struct Prepared {
 int mode=-1;
 C selected_gamma=0.,selected_discriminant_term=0.;
 double delta=0.;
 bool julia=true,valid=false;
};
inline bool finite(C z){return twenty_common::finite(z);}
inline Prepared prepare(int mode,C selected_gamma,bool julia,double lambda,double lambda_star){
 Prepared p;p.mode=mode;p.selected_gamma=selected_gamma;p.julia=julia;
 if(mode<0||mode>=count||!finite(selected_gamma)||!std::isfinite(lambda)||
    !std::isfinite(lambda_star)||lambda<0.||lambda>.5||lambda_star<0.||lambda_star>.5)return p;
 p.delta=lambda-lambda_star;
 if(mode==2&&julia){
  p.selected_discriminant_term=27.*selected_gamma*selected_gamma;
  if(!finite(p.selected_discriminant_term))return p;
 }
 p.valid=true;return p;
}
inline int phaseBin(C z){
 constexpr double pi=3.141592653589793238462643383279502884;
 return std::clamp(int(std::floor(16.*(std::arg(z)+pi)/(2.*pi))),0,15);
}

inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations,double bailout){
 Result out;
 C z=p.julia?pixel:C(.37,.19),w=0.;
 const C gamma=p.julia?p.selected_gamma:pixel;
 out.final_z=z;
 if(!p.valid||!finite(pixel)||!finite(gamma)||!std::isfinite(bailout)){out.cutoff=true;return out;}
 const int budget=twenty_common::limit(iterations);
 const double cap=twenty_common::cutoff(bailout);
 const C discriminant_term=p.mode==2?(p.julia?p.selected_discriminant_term:27.*gamma*gamma):C(0.,0.);
 const double residual_scale=1.+std::abs(p.mode==2?discriminant_term:gamma);
 if(!finite(discriminant_term)||!std::isfinite(residual_scale)){out.cutoff=true;return out;}
 constexpr double denominator_epsilon=1e-12;
 for(int n=0;n<budget;++n){
  out.iterations=n;
  if(!finite(z)||!finite(w)){out.cutoff=true;break;}
  if(std::abs(z)>cap){out.escaped=true;break;}
  out.trap=std::min(out.trap,std::abs(z));
  C f,df,d2=0.;
  if(p.mode==2){
   const C u=p.delta+z*z,u2=u*u;
   f=-4.*u2*u-discriminant_term;df=-24.*z*u2;
  }else if(p.mode==3){
   // The original rational composition is retained. Its puncture at zero
   // is never replaced by Newton iteration of a denominator-cleared polynomial.
   if(std::abs(z)<denominator_epsilon){out.pole=true;break;}
   const C j=z+beta/z,j2=j*j;
   f=j2*j+p.delta*j+gamma;
   df=(3.*j2+p.delta)*(1.-beta/(z*z));
  }else{
   const C z2=z*z;f=z2*z+p.delta*z+gamma;df=3.*z2+p.delta;d2=6.*z;
  }
  if(!finite(f)||!finite(df)||!finite(d2)){out.cutoff=true;break;}
  const bool exact_root=f==C(0.,0.);
  C correction=0.;
  // Exact roots precede division, including multiple roots. For the inertial
  // map the zero Newton correction still permits a nonzero momentum update.
  if(!exact_root){
   if(p.mode==0){
    const C denominator=2.*df*df-f*d2,numerator=2.*f*df;
    if(!finite(denominator)||!finite(numerator)){out.cutoff=true;break;}
    if(std::abs(denominator)<denominator_epsilon){out.pole=true;break;}
    correction=numerator/denominator;
   }else{
    if(std::abs(df)<denominator_epsilon){out.pole=true;break;}
    correction=f/df;
    if(p.mode==1)correction+=(.5*d2/df)*correction*correction;
   }
   if(!finite(correction)){out.cutoff=true;break;}
  }
  const double step_tolerance=1e-9*(1.+std::abs(z));
  // Residual plus a genuine root correction; a stationary Halley critical
  // point cannot pass merely because its Halley numerator vanishes.
  const bool residual_small=std::abs(f)<=1e-10*residual_scale;
  const bool root_correction_small=exact_root||
      (residual_small&&std::abs(df)>=denominator_epsilon&&std::abs(f/df)<=step_tolerance);
  const bool memory_return=p.mode!=4||std::abs(z-w)<=step_tolerance;
  if(residual_small&&root_correction_small&&std::abs(correction)<=step_tolerance&&memory_return){
   out.converged=true;out.basin=phaseBin(z);break;
  }
  const C next=z-correction+(p.mode==4?kappa*(z-w):C(0.,0.));
  if(!finite(next)){out.cutoff=true;out.iterations=n+1;break;}
  w=z;z=next;out.iterations=n+1;
  // The accepted endpoint is tested even at the final budgeted iteration.
  if(std::abs(z)>cap){out.escaped=true;break;}
 }
 out.final_z=z;return out;
}
inline Result evaluate(int mode,C pixel,C selected_gamma,bool julia,double lambda,
                       double lambda_star,int iterations,double bailout){
 return evaluatePrepared(pixel,prepare(mode,selected_gamma,julia,lambda,lambda_star),iterations,bailout);
}
} // namespace a_dagger_five
