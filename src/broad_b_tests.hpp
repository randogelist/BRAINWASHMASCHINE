#pragma once
#include "broad_b.hpp"
#include <cmath>
#include <limits>
#include <ostream>

namespace broad_b_tests {
using C=broad_b::C;
inline bool closeValue(C a,C b,double tol=1e-10){return std::abs(a-b)<=tol*(1.+std::abs(b));}
inline bool run(std::ostream& out){
 bool ok=true;int checks=0;
 auto ck=[&](bool v,const char* name){++checks;if(!v){ok=false;out<<"BROAD_B_FAIL="<<name<<'\n';}};
 const C z(.37,.28),c(-.2,.3),L(.4,.2);const double s=.3,t=.6;C next;
 const C a=std::polar(.3,t),w=std::conj(z);
 const C expected[10]={
  c+s*((z-a)/(1.-std::conj(a)*z))*((z+.4)/(1.+.4*z)),
  z*z*z-3.*z+c+s/(z*z-t*t),
  c+s*std::pow((w-a)/(1.-std::conj(a)*w),2),
  z*z+c+s,
  z*z+c+s*std::conj(z)/(1.+t*std::norm(z)),
  (z*z-1.)/(z*z+t)+c+s*z,
  z*z+c+s*z/(1.+t*z+z*z),
  z*z+c+s*L*(z*z*z-z),
  z*z+c+s*std::sqrt(z*z+t),
  c+s*(z+1./z)+t*z*z
 };
 for(int i=0;i<10;++i){
  const auto status=broad_b::advance(i,z,c,L,s,t,0,next);
  ck(status==broad_b::Step::ok&&closeValue(next,expected[i]),"ONE_STEP_FORMULA");
 }
 ck(broad_b::advance(3,z,c,L,s,t,1,next)==broad_b::Step::ok&&
    closeValue(next,w*w+c+C(0.,t)),"ALTERNATING_ODD_STEP");
 ck(broad_b::advance(0,C(-2.5,0.),c,L,s,t,0,next)==broad_b::Step::pole,"BLASCHKE_POLE");
 ck(broad_b::advance(0,1./std::conj(a),c,L,s,t,0,next)==broad_b::Step::pole,"COMPLEX_POLE");
 ck(broad_b::advance(0,C(-2.5,0.),c,L,0.,t,0,next)==broad_b::Step::ok&&closeValue(next,c),"BLASCHKE_ZERO_REMOVES_POLE");
 ck(broad_b::advance(1,C(t,0.),c,L,s,t,0,next)==broad_b::Step::pole&&
    broad_b::advance(1,C(-t,0.),c,L,s,t,0,next)==broad_b::Step::pole,"CHEBYSHEV_POLES");
 ck(broad_b::advance(1,C(t,0.),c,L,0.,t,0,next)==broad_b::Step::ok&&closeValue(next,C(t*t*t-3*t,0.)+c),"CHEBYSHEV_ZERO_REMOVES_POLE");
 ck(broad_b::advance(2,1./a,c,L,s,t,0,next)==broad_b::Step::pole,"ANTI_MOBIUS_POLE");
 ck(broad_b::advance(2,1./a,c,L,0.,t,0,next)==broad_b::Step::ok&&closeValue(next,c),"ANTI_MOBIUS_ZERO_REMOVES_POLE");
 ck(broad_b::advance(5,C(0.,std::sqrt(t)),c,L,s,t,0,next)==broad_b::Step::pole,"TRANSFER_POLE");
 ck(broad_b::advance(6,C(0.,1.),c,L,s,0.,0,next)==broad_b::Step::pole,"TWO_POLE_ROOT");
 ck(broad_b::advance(6,C(0.,1.),c,L,0.,0.,0,next)==broad_b::Step::ok&&closeValue(next,C(-1.,0.)+c),"TWO_POLE_ZERO_REMOVES_POLE");
 ck(broad_b::advance(9,C(0.,0.),c,L,s,t,0,next)==broad_b::Step::pole,"RECIPROCAL_ZERO_POLE");
 ck(broad_b::advance(9,C(0.,0.),c,L,0.,t,0,next)==broad_b::Step::ok&&closeValue(next,c),"RECIPROCAL_ZERO_COUPLING");
 ck(broad_b::advance(8,C(0.,0.),c,L,s,-1.,0,next)==broad_b::Step::ok&&closeValue(next,c+C(0.,s)),"PRINCIPAL_SQRT_SHEET");
 // Every dual mode's parameter plane is equivalent to its explicitly seeded
 // Julia iteration with c equal to the pixel; reciprocal mode uses 0.5+0.2i.
 for(int i=0;i<10;++i){
   if(i==7)continue;
   const C seed=i==9?C(.5,.2):C(0.,0.);
   const auto parameter=broad_b::evaluate(i,z,c,false,s,t,1,100.);
   const auto reference=broad_b::evaluate(i,seed,z,true,s,t,1,100.);
   ck(closeValue(parameter.final_z,reference.final_z)&&parameter.pole==reference.pole&&parameter.cutoff==reference.cutoff,"DUAL_PLANE_SEED");
 }
 const auto atlas=broad_b::evaluate(7,L,c,true,s,t,1,100.);
 C atlasNext;const C atlasSeed(t,.1);
 ck(broad_b::advance(7,atlasSeed,c,L,s,t,0,atlasNext)==broad_b::Step::ok&&closeValue(atlas.final_z,atlasNext),"LAMBDA_ATLAS_SEMANTICS");
 const auto periodTwo=broad_b::evaluate(5,C(0.,0.),C(0.,0.),true,0.,1.,2,100.);
 ck(periodTwo.converged&&periodTwo.iterations==2&&closeValue(periodTwo.final_z,C(0.,0.)),"TRANSFER_TWO_STEP_RETURN");
 const auto onlyOne=broad_b::evaluate(5,C(0.,0.),C(0.,0.),true,0.,1.,1,100.);
 ck(!onlyOne.converged&&closeValue(onlyOne.final_z,C(-1.,0.)),"RETURN_REQUIRES_TWO_STEPS");
 const auto constant=broad_b::evaluate(0,z,c,true,0.,t,3,100.);
 ck(constant.converged&&constant.iterations==2&&closeValue(constant.final_z,c),"BLASCHKE_FINITE_FIXED_RETURN");
 const double nan=std::numeric_limits<double>::quiet_NaN();
 ck(broad_b::evaluate(0,C(nan,0.),c,true,s,t,1,100.).cutoff,"NONFINITE_PIXEL");
 ck(broad_b::evaluate(0,z,c,true,s,nan,1,100.).cutoff,"NONFINITE_SLIDER");
 ck(broad_b::evaluate(1,z,c,true,s,0.,1,100.).cutoff,"OUT_OF_RANGE_SLIDER");
 out<<"BROAD_B_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
} // namespace broad_b_tests
