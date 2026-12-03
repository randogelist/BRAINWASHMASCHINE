#pragma once
#include "a_dagger_five.hpp"
#include <limits>
#include <ostream>
#include <set>
#include <tuple>

namespace a_dagger_five_tests {
using C=a_dagger_five::C;
using Result=a_dagger_five::Result;
inline bool closeValue(C a,C b,double tolerance=1e-10){
 return std::abs(a-b)<=tolerance*(1.+std::abs(b));
}
inline bool sameResult(const Result& a,const Result& b){
 return a.iterations==b.iterations&&a.basin==b.basin&&a.escaped==b.escaped&&
  a.converged==b.converged&&a.pole==b.pole&&a.cutoff==b.cutoff&&a.field==b.field&&
  a.final_z==b.final_z&&a.trap==b.trap&&a.value==b.value;
}
inline bool run(std::ostream& out){
 bool passed=true;int checks=0;
 auto ck=[&](bool valid,const char* name){++checks;if(!valid){passed=false;out<<"A_DAGGER_FIVE_FAIL="<<name<<'\n';}};
 // Independent rational substitutions into the five original formulas.
 // First: z=1, delta=0, gamma=1. Second: z=1/2, delta=1/4, gamma=1/2.
 const double fixture1[]={-1.,-1./9.,-7./24.,748./28431.,41./60.};
 const double fixture2[]={13./2.,-35./32.,-23./12.,1721./914.,-3./40.};
 const C pixel(.62,.23),gamma(.12,.04);
 const double nan=std::numeric_limits<double>::quiet_NaN();
 for(int mode=0;mode<a_dagger_five::count;++mode){
  const auto one=a_dagger_five::evaluate(mode,C(1.,0.),C(1.,0.),true,.25,.25,1,100.);
  ck(!one.pole&&!one.cutoff&&one.iterations==1&&closeValue(one.final_z,C(fixture1[mode],0.)),"RATIONAL_ONE_STEP_ZERO_DELTA");
  const auto two=a_dagger_five::evaluate(mode,C(.5,0.),C(.5,0.),true,.5,.25,1,100.);
  ck(!two.pole&&!two.cutoff&&two.iterations==1&&closeValue(two.final_z,C(fixture2[mode],0.)),"RATIONAL_ONE_STEP_NONZERO_DELTA");
  const auto prepared=a_dagger_five::prepare(mode,gamma,true,.35,.15);
  ck(prepared.valid&&std::abs(prepared.delta-.2)<1e-15,"PREPARED_DELTA");
  const auto direct=a_dagger_five::evaluate(mode,pixel,gamma,true,.35,.15,64,64.);
  ck(sameResult(direct,a_dagger_five::evaluatePrepared(pixel,prepared,64,64.)),"PREPARED_WRAPPER_PARITY");
  const auto parameter=a_dagger_five::evaluate(mode,gamma,C(-.8,.7),false,.35,.15,64,64.);
  const auto dynamic=a_dagger_five::evaluate(mode,C(.37,.19),gamma,true,.35,.15,64,64.);
  ck(sameResult(parameter,dynamic),"PARAMETER_PLANE_SEED");
  ck(sameResult(parameter,a_dagger_five::evaluate(mode,gamma,C(.9,-.8),false,.35,.15,64,64.)),"PARAMETER_PLANE_IGNORES_SELECTED_GAMMA");
  const auto base=a_dagger_five::evaluate(mode,pixel,gamma,true,.35,.15,1,100.);
  ck(std::abs(base.final_z-a_dagger_five::evaluate(mode,pixel,gamma+C(.17,.03),true,.35,.15,1,100.).final_z)>1e-8,"GAMMA_EFFECTIVE");
  ck(std::abs(base.final_z-a_dagger_five::evaluate(mode,pixel,gamma,true,.45,.15,1,100.).final_z)>1e-8,"LAMBDA_EFFECTIVE");
  ck(std::abs(base.final_z-a_dagger_five::evaluate(mode,pixel,gamma,true,.35,.25,1,100.).final_z)>1e-8,"LAMBDA_STAR_EFFECTIVE");
  ck(a_dagger_five::prepare(mode,gamma,true,0.,.5).valid&&a_dagger_five::prepare(mode,gamma,true,.5,0.).valid,"CLOSED_SCAN_ENDPOINTS");
  ck(!a_dagger_five::prepare(mode,gamma,true,-.01,.25).valid&&!a_dagger_five::prepare(mode,gamma,true,.51,.25).valid,"LAMBDA_DOMAIN");
  ck(!a_dagger_five::prepare(mode,gamma,true,.25,-.01).valid&&!a_dagger_five::prepare(mode,gamma,true,.25,.51).valid,"LAMBDA_STAR_DOMAIN");
  ck(!a_dagger_five::prepare(mode,C(nan,0.),true,.25,.25).valid&&!a_dagger_five::prepare(mode,gamma,true,nan,.25).valid,"PREPARATION_FINITE_GUARD");
  ck(a_dagger_five::evaluate(mode,C(nan,0.),gamma,true,.35,.15,8,64.).cutoff&&
     a_dagger_five::evaluate(mode,pixel,gamma,true,.35,.15,8,nan).cutoff,"EVALUATION_FINITE_GUARD");
  const auto initial_escape=a_dagger_five::evaluate(mode,C(65.,0.),gamma,true,.35,.15,1,64.);
  ck(initial_escape.escaped&&initial_escape.iterations==0&&initial_escape.final_z==C(65.,0.),"INITIAL_BAILOUT");
  const auto& spec=a_dagger_five::specs[mode];
  ck(spec.dual&&spec.uses_c&&spec.uses_lambda&&spec.uses_aux&&!spec.aux_integer&&spec.default_plane==1&&
     spec.lambda>=0.&&spec.lambda<=.5&&spec.aux_default>=0.&&spec.aux_default<=.5,"DEFAULT_CONTROL_CONTRACT");
  std::set<std::tuple<int,int,bool,bool,bool,bool>> bins;int regular=0;
  for(int y=0;y<13;++y)for(int x=0;x<19;++x){
   const C z(spec.center_real+(double(x)/18.-.5)*spec.vertical_span*(16./9.),
             spec.center_imag+(double(y)/12.-.5)*spec.vertical_span);
   const auto r=a_dagger_five::evaluate(mode,z,C(spec.c_real,spec.c_imag),true,spec.lambda,spec.aux_default,96,64.);
   if(!r.pole&&!r.cutoff&&a_dagger_five::finite(r.final_z))++regular;
   bins.emplace(r.iterations,r.basin,r.escaped,r.converged,r.pole,r.cutoff);
  }
  ck(regular>100&&bins.size()>3,"DEFAULT_GRID_VARIATION");
 }
 ck(!a_dagger_five::prepare(-1,gamma,true,.25,.25).valid&&!a_dagger_five::prepare(5,gamma,true,.25,.25).valid,"MODE_DOMAIN");
 for(int mode:{0,1}){
  const auto root=a_dagger_five::evaluate(mode,C(-1.,0.),C(1.,0.),true,.25,.25,8,64.);
  ck(root.converged&&!root.pole&&!root.cutoff&&root.iterations==0&&root.final_z==C(-1.,0.),"CUBIC_EXACT_ROOT");
  const auto multiple=a_dagger_five::evaluate(mode,C(0.,0.),C(0.,0.),true,.25,.25,8,64.);
  ck(multiple.converged&&!multiple.pole&&multiple.iterations==0,"CUBIC_MULTIPLE_ROOT_BEFORE_DIVISION");
 }
 {
  const auto root=a_dagger_five::evaluate(2,C(.5,0.),C(0.,0.),true,0.,.25,8,64.);
  ck(root.converged&&!root.pole&&root.iterations==0,"DISCRIMINANT_MULTIPLE_ROOT_BEFORE_DIVISION");
  const double j=1.+a_dagger_five::beta;
  const auto reciprocal_root=a_dagger_five::evaluate(3,C(1.,0.),C(-j*j*j,0.),true,.25,.25,8,64.);
  ck(reciprocal_root.converged&&!reciprocal_root.pole&&closeValue(reciprocal_root.final_z,C(1.,0.)),"RECIPROCAL_COMPOSITION_ROOT");
 }
 ck(a_dagger_five::evaluate(0,C(1.,0.),C(2.,0.),true,.25,.25,1,64.).pole,"HALLEY_DENOMINATOR_POLE");
 for(int mode:{1,2,4})ck(a_dagger_five::evaluate(mode,C(0.,0.),C(1.,0.),true,.25,.25,1,64.).pole,"NONROOT_CRITICAL_POLE");
 ck(a_dagger_five::evaluate(2,C(.5,0.),C(1.,0.),true,0.,.25,1,64.).pole,"LIFT_SECOND_CRITICAL_POLE");
 ck(a_dagger_five::evaluate(3,C(0.,0.),C(0.,0.),true,.25,.25,8,64.).pole,"RECIPROCAL_ZERO_EXCLUDED");
 ck(a_dagger_five::evaluate(3,C(std::sqrt(a_dagger_five::beta),0.),C(1.,0.),true,.25,.25,8,64.).pole,"RECIPROCAL_CHAIN_CRITICAL_POLE");
 {
  const auto halted=a_dagger_five::evaluate(0,C(.25,0.),C(1.,0.),true,.0625,.25,12,64.);
  ck(!halted.converged&&!halted.pole&&!halted.cutoff&&halted.iterations==12&&halted.final_z==C(.25,0.),"HALLEY_NONROOT_STATIONARY_REJECTED");
  const auto tiny=a_dagger_five::evaluate(0,C(.25,0.),C(.03125+1e-11,0.),true,.0625,.25,12,64.);
  ck(!tiny.converged,"HALLEY_SMALL_RESIDUAL_CRITICAL_REJECTED");
  const auto cheb=a_dagger_five::evaluate(1,C(1.,0.),C(-4.,0.),true,.25,.25,12,64.);
  ck(!cheb.converged&&!cheb.pole&&cheb.iterations==12&&cheb.final_z==C(1.,0.),"CHEBYSHEV_NONROOT_STATIONARY_REJECTED");
 }
 {
  const auto escaped=a_dagger_five::evaluate(1,C(.05,0.),C(1.,0.),true,.25,.25,1,64.);
  ck(escaped.escaped&&!escaped.pole&&!escaped.cutoff&&escaped.iterations==1&&
     closeValue(escaped.final_z,C(-1423111./4.,0.)),"FINAL_BUDGET_STEP_BAILOUT");
 }
 {
  const auto one=a_dagger_five::evaluate(4,C(-1.,0.),C(1.,0.),true,.25,.25,1,64.);
  ck(!one.converged&&!one.pole&&one.iterations==1&&closeValue(one.final_z,C(-27./20.,0.)),"INERTIAL_ROOT_WITH_NONZERO_MOMENTUM");
  const auto two=a_dagger_five::evaluate(4,C(1.,0.),C(1.,0.),true,.25,.25,2,64.);
  ck(!two.cutoff&&!two.pole&&two.iterations==2&&closeValue(two.final_z,C(-2233879./6051600.,0.)),"INERTIAL_SECOND_STEP_FULL_MEMORY");
  const auto rest=a_dagger_five::evaluate(4,C(0.,0.),C(0.,0.),true,.25,.25,8,64.);
  ck(rest.converged&&!rest.pole&&rest.iterations==0,"INERTIAL_MULTIPLE_ROOT_EQUILIBRIUM");
  const auto flat=a_dagger_five::evaluate(4,C(1.,0.),C(.05,0.),true,.25,.25,1,64.);
  const auto after=a_dagger_five::evaluate(4,C(1.,0.),C(.05,0.),true,.25,.25,2,64.);
  ck(!flat.converged&&closeValue(flat.final_z,C(1.,0.))&&!after.converged&&closeValue(after.final_z,C(.65,0.)),"INERTIAL_SCALAR_STAGNATION_IS_NOT_STATE_RETURN");
  const auto converged=a_dagger_five::evaluate(4,C(.55,0.),C(-.125,0.),true,.25,.25,192,64.);
  ck(converged.converged&&!converged.pole&&!converged.cutoff&&
     std::abs(converged.final_z*converged.final_z*converged.final_z-.125)<1e-9,"INERTIAL_RESIDUAL_CONVERGENCE");
  (void)a_dagger_five::evaluate(4,C(2.,1.),C(-.6,.2),true,.1,.4,20,64.);
  ck(sameResult(two,a_dagger_five::evaluate(4,C(1.,0.),C(1.,0.),true,.25,.25,2,64.)),"MEMORY_RESET_EACH_EVALUATION");
 }
 out<<"A_DAGGER_FIVE_TEST="<<(passed?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
 return passed;
}
} // namespace a_dagger_five_tests
