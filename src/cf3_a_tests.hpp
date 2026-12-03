#pragma once
#include "cf3_a.hpp"
#include <ostream>
#include <limits>
namespace cf3_a_tests {
using C=cf3_a::C;
inline bool close(C a,C b,double tol=1e-10){return std::abs(a-b)<=tol*(1.+std::abs(b));}
inline bool run(std::ostream& out){
 int checks=0;bool ok=true;const auto ck=[&](bool b,const char* name){++checks;if(!b){ok=false;out<<"CF3_A_FAIL="<<name<<'\n';}};
 C f,d,dd;ck(cf3_a::phi(0.,f,d,dd)&&close(f,.5)&&close(d,1./6.)&&close(dd,1./12.),"PHI_ZERO_JET");
 ck(cf3_a::phi(1.,f,d,dd)&&close(f,std::exp(1.)-2.)&&close(d,3.-std::exp(1.))&&close(dd,3.*std::exp(1.)-8.),"PHI_ONE_JET");
 const double nan=std::numeric_limits<double>::quiet_NaN();
 for(int i=0;i<10;++i){const auto sp=cf3_a::specs[i];const C c(.2,.1),z(.31,.14);const auto p=cf3_a::prepare(i,c,true,.7,sp.aux_default);
  ck(p.valid,"PREPARE");const auto a=cf3_a::evaluatePrepared(z,p,35,64.),b=cf3_a::evaluate(i,z,c,true,.7,sp.aux_default,35,64.);
  ck(a.final_z==b.final_z&&a.iterations==b.iterations&&a.pole==b.pole&&a.cutoff==b.cutoff&&a.converged==b.converged&&a.escaped==b.escaped,"PREPARED_PARITY");
  const auto param=cf3_a::evaluate(i,c,C(.9,.2),false,.7,sp.aux_default,35,64.),dyn=cf3_a::evaluate(i,C(.37,.19),c,true,.7,sp.aux_default,35,64.);
  ck(param.final_z==dyn.final_z&&param.iterations==dyn.iterations&&param.pole==dyn.pole&&param.cutoff==dyn.cutoff,"PARAMETER_PLANE_SEED");
  ck(cf3_a::evaluate(i,z,c,true,.7,sp.aux_default,4,nan).cutoff,"NONFINITE_BAILOUT");
  ck(cf3_a::evaluate(i,C(65.,0.),c,true,.7,sp.aux_default,4,64.).escaped,"INITIAL_ESCAPE");
 }
 // Independent one-step origin fixtures from the entire Taylor coefficients.
 const double expected[]={0.,1.,1./6.,1./3.,-2.,-12.,0.,.25,std::exp(1.)-2.5};
 for(int i=0;i<9;++i){auto p=cf3_a::prepare(i,C(0.,0.),true,1.,i==8?1.:0.);C next;bool root=false;auto status=cf3_a::step(p,C(0.,0.),C(0.,0.),next,root);
  ck(status==cf3_a::Step::ok&&!root&&close(next,expected[i]),"ORIGIN_ONE_STEP");}
 {auto p=cf3_a::prepare(9,C(.25,0.),true,1.,0.);C next;bool root=false;ck(cf3_a::step(p,C(0.,0.),C(.25,0.),next,root)==cf3_a::Step::pole,"MIRROR_NEWTON_ZERO_DERIVATIVE");}
 {auto p=cf3_a::prepare(3,C(0.,0.),true,0.,0.);C next;bool root=false;
  // Phi has a removable value 1/2 at zero, even with zero gain.
  ck(cf3_a::step(p,C(0.,0.),C(0.,0.),next,root)==cf3_a::Step::ok&&next==C(0.,0.),"ZERO_GAIN_VALID_POINT");}
 {auto p=cf3_a::prepare(8,C(0.,0.),true,1.,0.);ck(!p.valid,"TIME_DIFFERENCE_ZERO_EXCLUDED");}
 ck(!cf3_a::prepare(-1,0.,true,1.,0.).valid&&!cf3_a::prepare(10,0.,true,1.,0.).valid,"MODE_DOMAIN");
 ck(!cf3_a::prepare(0,0.,true,2.1,0.).valid,"STRENGTH_DOMAIN");
 {const auto result=cf3_a::evaluate(6,C(8.,0.),C(0.,0.),true,2.,0.,1,64.);ck(result.escaped&&result.iterations==1,"FINAL_STEP_ESCAPE");}
 out<<"CF3_A_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
}
