#pragma once
#include "a_dagger_evans_ten.hpp"
#include <cmath>
#include <limits>
#include <ostream>

namespace a_dagger_evans_ten_tests {
using C=a_dagger_evans_ten::C;
inline bool closeValue(C a,C b,double tol=1e-10){return std::abs(a-b)<=tol*(1.+std::abs(b));}
inline bool run(std::ostream& out) {
 bool ok=true;int checks=0;
 auto ck=[&](bool v,const char* name){++checks;if(!v){ok=false;out<<"A_DAGGER_EVANS_FAIL="<<name<<'\n';}};
 const C z(.37,.28),gamma(.10,.03);const double lambda=.31,lambda_star=.24;
 for(int mode=0;mode<10;++mode) {
   C memory(0.,0.),next; a_dagger_evans_ten::Diagnostics d;
   const auto st=a_dagger_evans_ten::advance(mode,z,memory,gamma,lambda,lambda_star,0,next,d);
   ck(st==a_dagger_evans_ten::Step::ok&&a_dagger_evans_ten::finite(next)&&
      std::isfinite(d.den2)&&std::isfinite(d.residual2),"ONE_STEP_FINITE");
   const auto parameter=a_dagger_evans_ten::evaluate(mode,gamma,C(-.2,.1),false,lambda,lambda_star,1,100.);
   const auto julia=a_dagger_evans_ten::evaluate(mode,C(.37,.19),gamma,true,lambda,lambda_star,1,100.);
   ck(parameter.cutoff==julia.cutoff&&parameter.pole==julia.pole&&
      closeValue(parameter.final_z,julia.final_z),"DUAL_PLANE_SEED");
 }
 {
   C memory(0.,0.),next; a_dagger_evans_ten::Diagnostics d;
   const double delta=lambda-lambda_star;const C E(delta,0.);
   const C expected=z-(z*z*z+E*z+gamma)/(3.*z*z+E);
   ck(a_dagger_evans_ten::advance(0,z,memory,gamma,lambda,lambda_star,0,next,d)==a_dagger_evans_ten::Step::ok&&
      closeValue(next,expected),"CUBIC_NEWTON_FORMULA");
 }
 {
   C memory(0.,0.),next; a_dagger_evans_ten::Diagnostics d;
   const double delta=lambda-lambda_star;const C E(delta,0.),z2=z*z,z4=z2*z2;
   const C expected=z-(z4*z+E*z+gamma)/(5.*z4+E);
   ck(a_dagger_evans_ten::advance(6,z,memory,gamma,lambda,lambda_star,0,next,d)==a_dagger_evans_ten::Step::ok&&
      closeValue(next,expected),"C4_QUINTIC_FORMULA");
 }
 {
   C memory(0.,0.),next; a_dagger_evans_ten::Diagnostics d;
   const auto st=a_dagger_evans_ten::advance(5,C(0.,0.),memory,C(0.,0.),.25,.25,0,next,d);
   ck(st==a_dagger_evans_ten::Step::ok&&a_dagger_evans_ten::finite(next),"EXCISION_REGULARIZES_CUSP_POLE");
 }
 {
   const auto root=a_dagger_evans_ten::evaluate(0,C(-.5,0.),C(.125,0.),true,.25,.25,8,100.);
   ck(root.converged&&!root.pole&&!root.cutoff,"CUSP_ZERO_ROOT");
 }
 {
   const auto bad=a_dagger_evans_ten::evaluate(0,z,gamma,true,lambda,.75,8,100.);
   ck(bad.cutoff,"LAMBDA_STAR_RANGE_GUARD");
   const double nan=std::numeric_limits<double>::quiet_NaN();
   ck(a_dagger_evans_ten::evaluate(0,C(nan,0.),gamma,true,lambda,lambda_star,8,100.).cutoff,
      "NONFINITE_GUARD");
 }
 out<<"A_DAGGER_EVANS_TEN_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
 return ok;
}
} // namespace a_dagger_evans_ten_tests
