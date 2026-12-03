#pragma once
#include "clown_a.hpp"
#include <cmath>
#include <limits>
#include <ostream>
#include <set>
#include <tuple>

namespace clown_a_tests {
using C=clown_a::C;
inline bool closeValue(C a,C b,double tol=2e-10){return std::abs(a-b)<=tol*(1.+std::abs(b));}
inline bool sameResult(const twenty_common::Result& a,const twenty_common::Result& b){
 return a.iterations==b.iterations&&a.basin==b.basin&&a.escaped==b.escaped&&a.converged==b.converged&&a.pole==b.pole&&a.cutoff==b.cutoff&&a.final_z==b.final_z&&a.trap==b.trap;
}
inline bool run(std::ostream& os){
 bool ok=true;int checks=0;
 auto ck=[&](bool pass,const char* name){++checks;if(!pass){ok=false;os<<"CLOWN_A_FAIL="<<name<<'\n';}};
 const C c(.2,.1);const double s=.4;
 auto one=[&](int mode,C z,C selected,double strength,double aux){return clown_a::evaluate(mode,z,selected,true,strength,aux,1,1000.);};
 // Independent exact real-point reductions; these do not call the helpers.
 ck(closeValue(one(0,1.,c,s,0.).final_z,c+.6),"HEAT_GRAM_EXACT_AT_ONE");
 ck(closeValue(one(1,0.,c,s,.7).final_z,c+.28),"HEAT_SLAB_REMOVABLE_ZERO");
 ck(closeValue(one(2,.5,c,s,0.).final_z,c+.9),"BARRIER_EXACT_HALF");
 ck(closeValue(one(3,0.,c,s,.25).final_z,c+2./15.),"ORDER_DEFECT_EXACT_ZERO");
 ck(closeValue(one(4,0.,0.,s,1./6.).final_z,C(2./75.,0.)),"QUARTIC_NEWTON_RATIONAL_STEP");
 ck(closeValue(one(5,1.,c,s,.7).final_z,c+s*std::exp(.7)),"DEFECT_EXPONENTIAL_AT_ONE");
 ck(closeValue(one(6,C(-.7,-.1),c,.25,0.).final_z,C((1.-std::sqrt(33.))/8.,0.)),"IMPLICIT_NEGATIVE_REAL_FIXTURE");
 ck(closeValue(one(7,1.,c,s,0.).final_z,c+s*(std::sqrt(5.)-1.)/2.),"YOUNG_GOLDEN_RATIO_FIXTURE");
 ck(closeValue(one(8,1.,c,s,3.).final_z,c+s*27./8.),"RATIONAL_AMPLIFICATION_CUBIC_FIXTURE");
 ck(closeValue(one(9,1.,c,s,.75).final_z,c+.8),"COMPARISON_EXACT_AT_ONE");
 const C z(.42,.31),seed(.37,.19);
 for(int i=0;i<10;++i){
  const auto& spec=clown_a::specs[i];
  auto p=clown_a::prepare(i,C(spec.c_real,spec.c_imag),true,spec.lambda,spec.aux_default);
  ck(p.valid,"DEFAULT_PREPARATION");
  const auto a=clown_a::evaluatePrepared(z,p,17,64.);
  const auto b=clown_a::evaluate(i,z,p.selected,true,p.strength,p.aux,17,64.);
  ck(sameResult(a,b),"PREPARED_PARITY");
  const auto param=clown_a::evaluate(i,z,p.selected,false,p.strength,p.aux,1,64.);
  const auto direct=clown_a::evaluate(i,seed,z,true,p.strength,p.aux,1,64.);
  ck(sameResult(param,direct),"PARAMETER_PLANE_SEED_AND_C");
  const auto paramOther=clown_a::evaluate(i,z,C(20.,-20.),false,p.strength,p.aux,1,64.);
  ck(sameResult(param,paramOther),"PARAMETER_PLANE_IGNORES_SELECTED_C");
  const auto base=one(i,z,p.selected,p.strength,p.aux);
  const auto changedC=one(i,z,p.selected+C(.12,-.09),p.strength,p.aux);
  ck(!base.pole&&!base.cutoff&&!changedC.pole&&!changedC.cutoff&&!closeValue(base.final_z,changedC.final_z,1e-7),"C_SENSITIVITY");
  const double strength2=(i==6)?.55:(p.strength+.15);
  const auto changedS=one(i,z,p.selected,strength2,p.aux);
  ck(!changedS.pole&&!changedS.cutoff&&!closeValue(base.final_z,changedS.final_z,1e-7),"STRENGTH_SENSITIVITY");
  if(spec.uses_aux){
   const double aux2=spec.aux_integer?p.aux+1.:p.aux+.07;
   const auto changedAux=one(i,z,p.selected,p.strength,aux2);
   ck(!changedAux.pole&&!changedAux.cutoff&&!closeValue(base.final_z,changedAux.final_z,1e-7),"AUX_SENSITIVITY");
  }else ck(sameResult(base,one(i,z,p.selected,p.strength,.731)),"UNUSED_AUX_INVARIANT");
  std::set<std::tuple<int,int,int>> bins;int valid=0;
  for(int iy=0;iy<13;++iy)for(int ix=0;ix<19;++ix){
   const C pixel(spec.center_real+(ix-9)*spec.vertical_span/12.,spec.center_imag+(iy-6)*spec.vertical_span/12.);
   const auto r=clown_a::evaluatePrepared(pixel,p,64,64.);
   valid+=!r.pole&&!r.cutoff;
   bins.emplace(r.iterations,r.basin,(r.escaped?1:0)|(r.converged?2:0)|(r.pole?4:0)|(r.cutoff?8:0));
  }
  ck(valid>100,"DEFAULT_HAS_REGULAR_SAMPLES");
  ck(bins.size()>3,"DEFAULT_CLASSIFICATION_VARIATION");
 }
 ck(one(0,0.,c,s,0.).pole&&one(0,C(0.,1.),c,s,0.).pole,"GRAM_TRUE_POLES");
 const auto finalBudgetExit=clown_a::evaluate(0,C(.05,0.),0.,true,1.,0.,1,64.);
 ck(finalBudgetExit.escaped&&!finalBudgetExit.cutoff&&!finalBudgetExit.pole&&
    finalBudgetExit.iterations==1&&closeValue(finalBudgetExit.final_z,C(81000./401.,0.)),
    "FINITE_ESCAPE_AT_FINAL_BUDGET_STEP");
 ck(!one(0,0.,c,0.,0.).pole&&closeValue(one(0,0.,c,0.,0.).final_z,c),"GRAM_ZERO_COUPLING");
 ck(one(2,1.,c,s,0.).pole,"BARRIER_TRUE_POLE");
 ck(!one(2,1.,c,0.,0.).pole&&closeValue(one(2,1.,c,0.,0.).final_z,c+1.),"BARRIER_ZERO_COUPLING");
 ck(one(3,.75,c,s,.25).pole&&one(3,1.,c,s,.25).pole,"ORDER_TWO_POLES");
 ck(!one(3,1.,c,s,0.).pole&&closeValue(one(3,1.,c,s,0.).final_z,c),"ZERO_PULSE_REMOVES_ORDER_POLES");
 ck(one(4,5./12.,0.,1.,1./6.).pole,"NEWTON_CRITICAL_POLE");
 ck(one(4,1./3.,0.,1.,1./6.).converged,"NEWTON_RESIDUAL_ROOT");
 const auto stationary=one(4,5./12.,0.,0.,1./6.);
 ck(!stationary.converged&&!stationary.pole&&closeValue(stationary.final_z,5./12.),"ZERO_NEWTON_STRENGTH_NOT_CONVERGENCE");
 ck(one(5,30.,c,s,1.).cutoff,"EXP_OVERFLOW_IS_CUTOFF");
 ck(!one(5,30.,c,0.,1.).cutoff&&closeValue(one(5,30.,c,0.,1.).final_z,c),"ZERO_EXP_COUPLING_AVOIDS_OVERFLOW");
 ck(closeValue(one(6,-c,c,.4,0.).final_z,0.),"IMPLICIT_ORIGIN_BRANCH");
 ck(closeValue(one(6,.25,0.,.25,0.).final_z,.5),"IMPLICIT_BRANCH_COLLISION");
 ck(!clown_a::prepare(6,c,true,.99,0.).valid,"IMPLICIT_H_DOMAIN");
 const auto upper=one(7,C(-1.,1e-7),0.,1.,0.),lower=one(7,C(-1.,-1e-7),0.,1.,0.);
 ck(upper.final_z.imag()>.8&&lower.final_z.imag()<-.8&&closeValue(upper.final_z,std::conj(lower.final_z)),"YOUNG_PRINCIPAL_SHEET_LIMITS");
 ck(closeValue(one(7,0.,c,s,0.).final_z,c),"YOUNG_ZERO");
 ck(one(8,4.,c,s,4.).pole,"INTEGER_POWER_POLE");
 ck(clown_a::prepare(8,c,true,s,4.5).order==5,"INTEGER_ORDER_QUANTIZATION");
 ck(!clown_a::prepare(8,c,true,s,8.1).valid,"INTEGER_ORDER_DOMAIN");
 ck(one(9,2.,c,s,.25).pole,"COMPARISON_BRANCH_POLE");
 ck(!one(9,2.,c,0.,.25).pole&&closeValue(one(9,2.,c,0.,.25).final_z,c),"COMPARISON_ZERO_COUPLING");
 C kernel;
 ck(clown_a::heatSlab(C(1e-10,1e-10),.7,kernel)&&closeValue(kernel,.7-C(1e-10,1e-10)*(.49/2.),1e-13),"HEAT_SLAB_SMALL_ARGUMENT_STABILITY");
 const double nan=std::numeric_limits<double>::quiet_NaN();
 ck(one(1,C(nan,0.),c,s,.7).cutoff,"NONFINITE_PIXEL");
 ck(!clown_a::prepare(1,c,true,s,-.1).valid,"HEAT_INTERVAL_DOMAIN");
 ck(!clown_a::prepare(-1,c,true,s,0.).valid,"INVALID_MODE");
 os<<"CLOWN_A_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
} // namespace clown_a_tests
