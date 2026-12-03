#pragma once
#include "clown_b.hpp"
#include <limits>
#include <ostream>

namespace clown_b_tests {
using C=clown_b::C;
inline bool closeValue(C a,C b,double tolerance=1e-10){return std::abs(a-b)<=tolerance*(1.+std::abs(b));}
inline bool run(std::ostream& out){
 bool ok=true;int checks=0;
 auto ck=[&](bool condition,const char* name){++checks;if(!condition){ok=false;out<<"CLOWN_B_FAIL="<<name<<'\n';}};
 C f,df;
 ck(clown_b::phi(C(0.,0.),f,df)&&closeValue(f,.5)&&closeValue(df,1./6.),"PHI_REMOVABLE_VALUE_AND_DERIVATIVE");
 for(C z:{C(1e-5,2e-5),C(.3,.2),C(.7,.2),C(-1.2,.4)}){
  C minus,dminus,plus,dplus;const double h=1e-5;
  const bool valid=clown_b::phi(z,f,df)&&clown_b::phi(z-h,minus,dminus)&&clown_b::phi(z+h,plus,dplus);
  ck(valid&&closeValue(z*z*f+1.+z,std::exp(z),2e-12),"PHI_EXPONENTIAL_IDENTITY");
  ck(valid&&closeValue(df,(plus-minus)/(2.*h),2e-8),"PHI_ANALYTIC_DERIVATIVE");
 }
 const C z(.37,.28),c(-.2,.3);const double s=.7;
 C next,memoryNext;
 auto p=clown_b::prepare(0,c,true,s,0.);
 clown_b::phi(z,f,df);
 ck(clown_b::advance(p,z,c,p.memorySeed,next,memoryNext)==clown_b::Step::ok&&
    closeValue(next,c+s*(std::exp(z)-1.-z)/(z*z)),"EXPONENTIAL_CLOCK_STEP");
 p=clown_b::prepare(1,c,true,s,0.);
 ck(clown_b::advance(p,z,c,p.memorySeed,next,memoryNext)==clown_b::Step::ok&&
    closeValue(next,z-s*(f-c)/df),"PHI_NEWTON_STEP");
 ck(clown_b::evaluate(1,C(0.,0.),C(.5,0.),true,0.,0.,8,100.).converged,"PHI_TRUE_RESIDUAL_ROOT");

 const double alpha=.8;
 p=clown_b::prepare(2,c,true,s,alpha);
 const C Q=2.-2.*z+z*z;
 const C q=alpha*z*z*z-2.*alpha*z*z+(2.*alpha+1.)*z-1.;
 const C dq=3.*alpha*z*z-4.*alpha*z+2.*alpha+1.;
 ck(closeValue(clown_b::budgetCubic(z,p),(2.*z-2.+2.*alpha*z*Q)/2.),"BUDGET_LOG_DERIVATIVE_IDENTITY");
 const double h=1e-5;
 ck(closeValue(clown_b::budgetCubicPrime(z,p),
    (clown_b::budgetCubic(z+h,p)-clown_b::budgetCubic(z-h,p))/(2.*h),2e-9),"PLANAR_CUBIC_DERIVATIVE");
 ck(clown_b::advance(p,z,C(0.,0.),p.memorySeed,next,memoryNext)==clown_b::Step::ok&&
    closeValue(next,z-s*q/dq),"PLANAR_CUBIC_NEWTON_STEP");
 const auto cubicA=clown_b::evaluate(2,z,C(-7.,5.),false,s,alpha,9,100.);
 const auto cubicB=clown_b::evaluate(2,z,C(2.,-4.),true,s,alpha,9,100.);
 ck(closeValue(cubicA.final_z,cubicB.final_z)&&cubicA.iterations==cubicB.iterations&&
    !clown_b::specs[2].dual&&!clown_b::specs[2].uses_c,"PLANAR_CUBIC_UNUSED_C_AND_SINGLE_PLANE");
 ck(clown_b::evaluate(2,C(.5,0.),c,true,1.,alpha,8,100.).converged,"PLANAR_CUBIC_KNOWN_ROOT");

 p=clown_b::prepare(3,c,true,s,alpha);
 ck(clown_b::advance(p,z,c,p.memorySeed,next,memoryNext)==clown_b::Step::ok&&
    closeValue(next,z-s*(Q-c*std::exp(-alpha*z*z))/(2.*q)),"TRANSCENDENTAL_BUDGET_STEP");
 const C Hprime=std::exp(alpha*z*z)*(2.*z-2.+2.*alpha*z*Q);
 ck(closeValue(Hprime,2.*std::exp(alpha*z*z)*q),"TRANSCENDENTAL_DERIVATIVE_FACTORIZATION");
 const auto budgetPole=clown_b::evaluate(3,C(.5,0.),C(0.,0.),true,1.,alpha,1,100.);
 ck(budgetPole.pole&&!budgetPole.cutoff,"BUDGET_DIVISOR_POLE");
 ck(clown_b::evaluate(3,C(0.,0.),C(2.,0.),true,1.,alpha,8,100.).converged,"BUDGET_EXACT_RESIDUAL_ROOT");

 p=clown_b::prepare(4,c,true,19.,.6);
 const C T=1.+.6+z*z*z*z;
 const auto eigenStatus=clown_b::advance(p,z,c,p.memorySeed,next,memoryNext);
 const C eigen=next-c;
 ck(eigenStatus==clown_b::Step::ok&&closeValue(eigen*eigen-T*eigen+.6,0.),"GRAM_CHARACTERISTIC_POLYNOMIAL");
 ck(closeValue(eigen,.5*(T+std::sqrt(T*T-2.4))),"GRAM_PRINCIPAL_SHEET");
 const auto gramOne=clown_b::evaluate(4,C(0.,0.),c,true,-1.,1.,1,100.);
 ck(closeValue(gramOne.final_z,c+1.)&&!gramOne.pole,"GRAM_REPEATED_EIGENVALUE");
 const auto imaginarySheet=clown_b::evaluate(4,C(1.,1.),c,true,0.,3.,1,100.);
 ck(closeValue(imaginarySheet.final_z,c+C(0.,std::sqrt(3.))),"GRAM_NEGATIVE_REAL_PRINCIPAL_SQRT");
 const auto eigenA=clown_b::evaluate(4,z,c,true,-2.,.6,3,100.);
 const auto eigenB=clown_b::evaluate(4,z,c,true,2.,.6,3,100.);
 ck(closeValue(eigenA.final_z,eigenB.final_z)&&!clown_b::specs[4].uses_lambda,"GRAM_NO_SYNTHETIC_STRENGTH");

 const C w(.3,.1);
 p=clown_b::prepare(5,c,true,s,w.real());
 const C z1=c+z-s*(z*z+1.)/(z+w);
 const C z2=c+z1-s*(z1*z1+1.)/(z1+z);
 ck(closeValue((z*z+1.)-(w*w+1.),(z-w)*(z+w)),"SECANT_DIVIDED_DIFFERENCE");
 ck(clown_b::advance(p,z,c,w,next,memoryNext)==clown_b::Step::ok&&
    closeValue(next,z1)&&closeValue(memoryNext,z),"SECANT_SIMULTANEOUS_STATE_UPDATE");
 const auto memory=clown_b::evaluatePrepared(z,p,2,100.);
 ck(closeValue(memory.final_z,z2)&&memory.iterations==2,"SECANT_SECOND_STEP_USES_OLD_Z");
 const auto memoryPole=clown_b::evaluatePrepared(-w,p,1,100.);
 ck(memoryPole.pole&&!memoryPole.cutoff,"SECANT_MEMORY_POLE");
 const auto memoryAgain=clown_b::evaluatePrepared(z,p,2,100.);
 ck(closeValue(memoryAgain.final_z,memory.final_z),"SECANT_MEMORY_RESETS_PER_PIXEL");

 ck(clown_b::closestAnchor(C(.5,0.))==0,"CLOSEST_ANCHOR_TIE_FIRST_INDEX");
 p=clown_b::prepare(6,c,true,-2.,0.);
 for(unsigned l=0;l<3;++l){
  const C b=l==0?C(0.,0.):l==1?C(1.,0.):std::polar(1.,clown_b::pi/3.);
  const C sample=b+C(.05,.03),omega=std::polar(1.,2.*clown_b::pi*double(l)/3.);
  ck(clown_b::closestAnchor(sample)==l&&
     clown_b::advance(p,sample,c,p.memorySeed,next,memoryNext)==clown_b::Step::ok&&
     closeValue(next,c+b+omega*(sample-b)*(sample-b)),"CLOSEST_ANCHOR_BRANCH_FORMULA");
 }
 const auto switchA=clown_b::evaluate(6,z,c,true,-2.,0.,3,100.);
 const auto switchB=clown_b::evaluate(6,z,c,true,2.,0.,3,100.);
 ck(closeValue(switchA.final_z,switchB.final_z)&&!clown_b::specs[6].uses_lambda&&
    !clown_b::specs[6].uses_aux,"SWITCHING_UNUSED_CONTROLS_DISABLED");

 p=clown_b::prepare(7,c,true,s,0.);
 ck(clown_b::advance(p,z,c,p.memorySeed,next,memoryNext)==clown_b::Step::ok&&
    closeValue(next,c+s*(-3./std::sqrt(5.)*z*z*z+C(0.,1.)*(z*z+2.*c*z))),"MIXED_PROJECTED_CUBIC_STEP");
 p=clown_b::prepare(8,c,true,s,0.);
 const C A=30.+40.*z+45.*z*z+24.*z*z*z+10.*z*z*z*z;
 const C dA=40.+90.*z+72.*z*z+40.*z*z*z;
 ck(closeValue(clown_b::gram(z),A)&&closeValue(clown_b::gramPrime(z),dA),"CALORIC_GRAM_POLYNOMIAL");
 ck(closeValue(clown_b::gramPrime(z),(clown_b::gram(z+h)-clown_b::gram(z-h))/(2.*h),2e-9),"CALORIC_GRAM_DERIVATIVE");
 ck(clown_b::advance(p,z,c,p.memorySeed,next,memoryNext)==clown_b::Step::ok&&
    closeValue(next,z-s*(A-c)/dA),"CALORIC_GRAM_NEWTON_STEP");
 ck(clown_b::evaluate(8,C(0.,0.),C(30.,0.),true,0.,0.,9,100.).converged,"CALORIC_GRAM_RESIDUAL_ROOT");

 p=clown_b::prepare(9,c,true,s,0.);
 const C ratio=(z-1.)*(z-2.)/((z+1.)*(z+2.));
 ck(clown_b::advance(p,z,c,p.memorySeed,next,memoryNext)==clown_b::Step::ok&&
    closeValue(next,c+s*ratio*ratio),"SCHUR_RATIONAL_STEP");
 C reflected,unused;
 clown_b::advance(p,-z,c,p.memorySeed,reflected,unused);
 ck(closeValue(((next-c)/s)*((reflected-c)/s),1.),"SCHUR_RECIPROCAL_REFLECTION");
 for(double pole:{-1.,-2.}){
  const auto r=clown_b::evaluatePrepared(C(pole,0.),p,1,100.);
  ck(r.pole&&!r.cutoff,"SCHUR_FINITE_DIVISOR_POLE");
 }
 ck(closeValue(clown_b::evaluatePrepared(C(1.,0.),p,1,100.).final_z,c),"SCHUR_NUMERATOR_ZERO");

 for(int mode:{1,2,3,8}){
  const double aux=mode==2||mode==3?1.:0.;
  const auto r=clown_b::evaluate(mode,z,c,true,0.,aux,7,100.);
  ck(!r.converged&&!r.pole&&!r.cutoff&&r.iterations==7&&closeValue(r.final_z,z),"ZERO_RELAXATION_NOT_ROOT_EVIDENCE");
 }
 const double nan=std::numeric_limits<double>::quiet_NaN();
 ck(clown_b::evaluate(0,C(nan,0.),c,true,s,0.,4,100.).cutoff,"NONFINITE_PIXEL_CUTOFF");
 ck(!clown_b::prepare(3,c,true,s,0.).valid&&!clown_b::prepare(4,c,true,s,-.1).valid,"POSITIVE_PARAMETER_DOMAINS");
 ck(clown_b::evaluate(0,C(710.,0.),c,true,s,0.,1,1000.).cutoff,"EXPONENTIAL_NUMERICAL_CUTOFF");
 const auto escaped=clown_b::evaluate(7,C(2.,0.),c,true,1.,0.,1,3.);
 ck(escaped.escaped&&!escaped.cutoff&&!escaped.pole&&escaped.iterations==1,"FINITE_BAILOUT_AFTER_LAST_STEP");

 // WORKFLOW[WF08] Prepared/standalone and parameter-plane conventions must
 // agree; numerical diversity is checked without claiming fractal certification.
 for(int mode=0;mode<10;++mode){
  const auto& spec=clown_b::specs[mode];const C selected(spec.c_real,spec.c_imag);
  const auto prepared=clown_b::prepare(mode,selected,true,spec.lambda,spec.aux_default);
  const auto direct=clown_b::evaluate(mode,z,selected,true,spec.lambda,spec.aux_default,8,100.);
  const auto cached=clown_b::evaluatePrepared(z,prepared,8,100.);
  ck(prepared.valid&&closeValue(direct.final_z,cached.final_z)&&direct.iterations==cached.iterations&&
     direct.pole==cached.pole&&direct.cutoff==cached.cutoff,"PREPARED_STANDALONE_PARITY");
  if(spec.dual){
   const auto parameter=clown_b::evaluate(mode,z,selected,false,spec.lambda,spec.aux_default,1,100.);
   const auto seeded=clown_b::evaluate(mode,C(.37,.19),z,true,spec.lambda,spec.aux_default,1,100.);
   ck(closeValue(parameter.final_z,seeded.final_z)&&parameter.pole==seeded.pole&&
      parameter.cutoff==seeded.cutoff,"PARAMETER_PLANE_SEED");
  }
  bool have=false,varied=false;clown_b::Result first;
  for(int y=0;y<5;++y)for(int x=0;x<5;++x){
   const C pixel(spec.center_real+spec.vertical_span*(double(x)/4.-.5),
                 spec.center_imag+spec.vertical_span*(double(y)/4.-.5));
   const auto r=clown_b::evaluatePrepared(pixel,prepared,24,100.);
   if(!r.cutoff&&!r.pole){
    if(!have){first=r;have=true;}
    else if(!closeValue(first.final_z,r.final_z,1e-7)||first.iterations!=r.iterations||
            first.escaped!=r.escaped||first.converged!=r.converged)varied=true;
   }
  }
  ck(have&&varied,"DEFAULT_VIEW_NUMERICAL_VARIATION");
 }
 out<<"CLOWN_B_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
} // namespace clown_b_tests
