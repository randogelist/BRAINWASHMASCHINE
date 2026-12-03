#pragma once
// Ten exploratory normal-form descendants of the conditional A_DAGGER
// Evans / C2-pitchfork / cusp reduction. These are finite complex-dynamics
// renderers. They do not certify an Evans zero, an NSE kernel, or branching.
#include "twenty_common.hpp"
#include "a48_spec.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace a_dagger_evans_ten {
using C = twenty_common::C;
using Result = twenty_common::Result;
constexpr double pi = 3.141592653589793238462643383279502884;

// Renderer coordinates:
//   lambda      = scan coordinate in [0, 1/2]
//   lambda_star = candidate crossing coordinate in [0, 1/2]
//   gamma       = selected complex c (or the parameter-plane pixel)
//   delta       = lambda-lambda_star
inline constexpr a48_common::Spec specs[10] = {
 {"A_DAGGER Evans Cusp Newton",
  "N(z)=z-(z^3+(lambda-lambda*)z+gamma)/(3z^2+lambda-lambda*)",
  0.,0.,4.2,.25,144,true,true,true,true,false,"Critical lambda*",0.,.5,.25,.10,.02,1},
 {"A_DAGGER C2 Pitchfork",
  "(1-q)N(z)+q[-N(-z)], q=.55; E=lambda-lambda*",
  0.,0.,4.2,.25,144,true,true,true,true,false,"Critical lambda*",0.,.5,.25,.12,0.,1},
 {"A_DAGGER Schur Curvature",
  "Newton with E=delta+.72 delta^2/(1+delta^2)+.1584i delta(1-delta^2)/(1+delta^2)",
  0.,0.,4.2,.25,144,true,true,true,true,false,"Critical lambda*",0.,.5,.25,.09,.04,1},
 {"A_DAGGER Dyadic DSS Phase",
  "gamma_n=gamma exp(2pi i .42[log2|z|+n/4]); cubic Newton",
  0.,0.,4.2,.25,160,true,true,true,true,false,"Critical lambda*",0.,.5,.25,.14,.02,1},
 {"A_DAGGER Evans Memory",
  "m'=.90m+.10z^2; E=delta+.45m; cubic Newton",
  0.,0.,4.2,.25,176,true,true,true,true,false,"Critical lambda*",0.,.5,.25,.08,.03,1},
 {"A_DAGGER Spectral Excision Memory",
  "memory cubic Newton with regularized 3z^2+E and bounded projection subtraction",
  0.,0.,4.2,.25,176,true,true,true,true,false,"Critical lambda*",0.,.5,.25,.10,-.02,1},
 {"A_DAGGER C4 Mode Split",
  "z-(z^5+(lambda-lambda*)z+gamma)/(5z^4+lambda-lambda*)",
  0.,0.,4.2,.25,144,true,true,true,true,false,"Critical lambda*",0.,.5,.25,.07,.03,1},
 {"A_DAGGER Helical Cubic",
  "z-(z^3+.55i z^2+delta z+gamma)/(3z^2+1.10i z+delta)",
  0.,0.,4.2,.25,160,true,true,true,true,false,"Critical lambda*",0.,.5,.25,.08,.01,1},
 {"A_DAGGER Twin Cusp Product",
  "P=(z^3+delta z+gamma)(z^3+delta z-gamma); z'=z-P/P'",
  0.,0.,4.2,.25,160,true,true,true,true,false,"Critical lambda*",0.,.5,.25,.14,0.,1},
 {"A_DAGGER Alternating Cusp",
  "z'=exp(.045i) N_(delta,-gamma)(N_(delta,gamma)(z))",
  0.,0.,4.2,.25,160,true,true,true,true,false,"Critical lambda*",0.,.5,.25,.10,.03,1}
};

struct Diagnostics {
 double den2 = 1e300;
 double residual2 = 1e300;
};
enum class Step { ok, pole, cutoff };

inline bool finite(C z) { return twenty_common::finite(z); }
inline int phaseBin(C z) {
 const double t=(std::arg(z)+pi)/(2.*pi);
 return std::clamp(int(std::floor(16.*t)),0,15);
}
inline Step divide(C n,C d,double eps,C& out) {
 if(!finite(n)||!finite(d)||!std::isfinite(eps))return Step::cutoff;
 if(std::abs(d)<eps)return Step::pole;
 out=n/d;
 return finite(out)?Step::ok:Step::cutoff;
}
inline Step cubicNewton(C z,C E,C gamma,double eps,C& next,Diagnostics& diag) {
 const C z2=z*z;
 const C p=z2*z+E*z+gamma;
 const C d=3.*z2+E;
 diag.den2=std::norm(d);diag.residual2=std::norm(p);
 C correction;
 const Step st=divide(p,d,eps,correction);
 if(st!=Step::ok)return st;
 next=z-correction;
 return finite(next)?Step::ok:Step::cutoff;
}

inline Step advance(int mode,C z,C& memory,C gamma,double lambda,double lambda_star,
                    int iteration,C& next,Diagnostics& diag) {
 if(mode<0||mode>=10||!finite(z)||!finite(memory)||!finite(gamma)||
    !std::isfinite(lambda)||!std::isfinite(lambda_star))return Step::cutoff;
 const double delta=lambda-lambda_star;
 const C E0(delta,0.);
 constexpr double eps=1e-12;
 switch(mode) {
  case 0:
   return cubicNewton(z,E0,gamma,eps,next,diag);
  case 1: {
   C n0,n1;Diagnostics d0,d1;
   Step s0=cubicNewton(z,E0,gamma,eps,n0,d0);
   if(s0!=Step::ok)return s0;
   Step s1=cubicNewton(-z,E0,gamma,eps,n1,d1);
   if(s1!=Step::ok)return s1;
   constexpr double q=.55;
   next=(1.-q)*n0+q*(-n1);
   diag.den2=std::min(d0.den2,d1.den2);
   diag.residual2=std::min(d0.residual2,d1.residual2);
   return finite(next)?Step::ok:Step::cutoff;
  }
  case 2: {
   const double d2=delta*delta;
   const C E(delta+.72*d2/(1.+d2),.1584*delta*(1.-d2)/(1.+d2));
   return cubicNewton(z,E,gamma,eps,next,diag);
  }
  case 3: {
   const double radius=std::max(1e-12,std::abs(z));
   const double angle=2.*pi*.42*(std::log2(radius)+.25*double(iteration));
   return cubicNewton(z,E0,gamma*std::polar(1.,angle),eps,next,diag);
  }
  case 4: {
   const C z2=z*z;
   memory=.90*memory+.10*z2;
   return cubicNewton(z,E0+.45*memory,gamma,eps,next,diag);
  }
  case 5: {
   const C z2=z*z;
   memory=.92*memory+.08*z2;
   const C E=E0+.65*memory;
   const C projection=.65*memory/(1.+std::norm(memory));
   const C p=z2*z+E*z+gamma-projection;
   C d=3.*z2+E;
   constexpr double excision=1e-3;
   if(std::abs(d)<excision) {
    C direction=d+.25*memory+C(1e-5,0.);
    const double r=std::max(1e-12,std::abs(direction));
    d+=direction*(excision/r);
   }
   diag.den2=std::norm(d);diag.residual2=std::norm(p);
   C correction;
   Step st=divide(p,d,eps,correction);
   if(st!=Step::ok)return st;
   next=z-correction-.078*projection;
   return finite(next)?Step::ok:Step::cutoff;
  }
  case 6: {
   const C z2=z*z,z4=z2*z2;
   const C p=z4*z+E0*z+gamma;
   const C d=5.*z4+E0;
   diag.den2=std::norm(d);diag.residual2=std::norm(p);
   C correction;Step st=divide(p,d,eps,correction);
   if(st!=Step::ok)return st;
   next=z-correction;
   return finite(next)?Step::ok:Step::cutoff;
  }
  case 7: {
   const C z2=z*z,iq(0.,.55);
   const C p=z2*z+iq*z2+E0*z+gamma;
   const C d=3.*z2+2.*iq*z+E0;
   diag.den2=std::norm(d);diag.residual2=std::norm(p);
   C correction;Step st=divide(p,d,eps,correction);
   if(st!=Step::ok)return st;
   next=z-correction;
   return finite(next)?Step::ok:Step::cutoff;
  }
  case 8: {
   const C z2=z*z,common=z2*z+E0*z;
   const C a=common+gamma,b=common-gamma;
   const C p=a*b;
   const C d=(3.*z2+E0)*(a+b);
   diag.den2=std::norm(d);diag.residual2=std::norm(p);
   C correction;Step st=divide(p,d,eps,correction);
   if(st!=Step::ok)return st;
   next=z-correction;
   return finite(next)?Step::ok:Step::cutoff;
  }
  default: {
   C first,second;Diagnostics d1,d2;
   Step s1=cubicNewton(z,E0,gamma,eps,first,d1);
   if(s1!=Step::ok)return s1;
   Step s2=cubicNewton(first,E0,-gamma,eps,second,d2);
   if(s2!=Step::ok)return s2;
   next=second*std::polar(1.,.045);
   diag.den2=std::min(d1.den2,d2.den2);
   diag.residual2=std::min(d1.residual2,d2.residual2);
   return finite(next)?Step::ok:Step::cutoff;
  }
 }
}

inline Result evaluate(int mode,C pixel,C selected_gamma,bool julia,double lambda,
                       double lambda_star,int iterations,double bailout) {
 Result out;
 if(mode<0||mode>=10||!finite(pixel)||!finite(selected_gamma)||
    !std::isfinite(lambda)||!std::isfinite(lambda_star)) {
   out.cutoff=true;out.final_z=pixel;return out;
 }
 const auto& spec=specs[mode];
 if(lambda_star<spec.aux_lo||lambda_star>spec.aux_hi) {
   out.cutoff=true;out.final_z=pixel;return out;
 }
 const C gamma=julia?selected_gamma:pixel;
 C z=julia?pixel:C(.37,.19),memory(0.,0.);
 const int count=twenty_common::limit(iterations);
 const double cap=twenty_common::cutoff(bailout);
 out.final_z=z;
 for(int n=0;n<count;++n) {
   out.iterations=n;
   if(!finite(z)){out.cutoff=true;break;}
   if(std::abs(z)>cap){out.escaped=true;break;}
   out.trap=std::min(out.trap,std::abs(z));
   C next;Diagnostics diag;
   const Step st=advance(mode,z,memory,gamma,lambda,lambda_star,n,next,diag);
   if(st!=Step::ok) {
     out.pole=st==Step::pole;out.cutoff=st==Step::cutoff;break;
   }
   const double correction=std::abs(next-z);
   const double scale=1.+std::abs(z)+std::abs(gamma);
   const bool residual_small=diag.residual2<1e-18*scale*scale;
   const bool step_small=n>0&&correction<1e-9*(1.+std::abs(z));
   z=next;out.iterations=n+1;
   if(residual_small||step_small) {
     out.converged=true;out.basin=phaseBin(z);break;
   }
 }
 out.final_z=z;
 if((mode==4 || mode==5) && !out.escaped && !out.pole && !out.cutoff) {
   out.field=true;
   const double phase=std::arg(pixel);
   out.value=std::clamp(.50+.22*std::sin(phase)+.18*std::tanh(std::log1p(std::abs(memory))-.35)+.10*std::tanh(std::log1p(std::abs(z))),0.,1.);
 }
 return out;
}
} // namespace a_dagger_evans_ten
