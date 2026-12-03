#pragma once
#include "cf2_c.hpp"
#include <limits>
#include <ostream>
#include <tuple>
#include <set>
namespace cf2_c_tests {
inline bool close_value(cf2_c::C a,cf2_c::C b,double tol=1e-10){return std::abs(a-b)<=tol*(1.+std::abs(b));}
inline bool same(const cf2_c::Result& a,const cf2_c::Result& b){return a.iterations==b.iterations&&a.basin==b.basin&&a.escaped==b.escaped&&a.converged==b.converged&&a.pole==b.pole&&a.cutoff==b.cutoff&&a.final_z==b.final_z&&a.trap==b.trap;}
inline bool run(std::ostream& out){
 using namespace cf2_c;bool ok=true;int checks=0;const auto ck=[&](bool v,const char* n){++checks;if(!v){ok=false;out<<"CF2_C_FAIL="<<n<<'\n';}};
 const C z(1.,0.),c(.25,0.);const double d=1.+std::sqrt(2.)-std::sqrt(5.),dp=1./std::sqrt(2.)-1./std::sqrt(5.),dpp=1./(2.*std::sqrt(2.))-4./(5.*std::sqrt(5.));
 const double expected[]={-.125,2.25,11./12.,.25,.75,.25+d,.25+std::exp(-d),1.25-std::exp(-d),1.-(dp-.25)/dpp,.25+std::exp(-d)-1.};
 for(int i=0;i<count;++i){
  const double aux=i<5?.5:1.;const auto one=evaluate(i,z,c,true,1.,aux,1,64.);
  ck(!one.cutoff&&!one.pole&&!one.escaped&&one.iterations==1&&close_value(one.final_z,C(expected[i],0.)),"INDEPENDENT_FIRST_STEP");
  const auto p=prepare(i,c,true,1.,aux);ck(p.valid,"PREPARATION");
  const auto x=evaluate(i,C(.42,.23),c,true,1.,aux,20,64.);
  ck(same(x,evaluatePrepared(C(.42,.23),p,20,64.)),"PREPARED_PARITY");
  ck(same(evaluate(i,c,C(9.,8.),false,1.,aux,20,64.),evaluate(i,C(.37,.19),c,true,1.,aux,20,64.)),"PARAMETER_PLANE_SEED");
  ck(evaluate(i,C(.5,.2),c,true,1.,aux,2,std::numeric_limits<double>::quiet_NaN()).cutoff,"NONFINITE_BAILOUT");
  ck(!prepare(i,c,true,1.,i<5?1.:i==5||i==8?1.:0.).valid || !specs[i].uses_aux,"AUX_DOMAIN");
  ck(!prepare(i,c,true,3.,aux).valid,"STRENGTH_DOMAIN");
 }
 ck(!prepare(3,c,true,1.,rho).valid,"COMMUTATOR_DISTINCT_PARAMETERS");
 ck(prepare(3,c,true,1.,0.).valid&&prepare(3,c,true,1.,.9).valid,"COMMUTATOR_DOMAIN_ENDPOINTS");
 ck(evaluate(0,C(0.,0.),c,true,1.,.5,1,64.).pole,"PROJECTIVE_CRITICAL_POLE");
 ck(evaluate(1,C(0.,1./std::sqrt(.5)),c,true,1.,.5,1,64.).pole,"PROJECTIVE_POLE");
 ck(evaluate(1,C(0.,std::sqrt(.5)),c,true,1.,.5,1,64.).pole,"RECIPROCAL_ZERO_POLE");
 ck(evaluate(8,C(0.,1.),c,true,1.,0.,1,64.).cutoff,"ANGULAR_BRANCH_POINT");
 ck(evaluate(8,C(0.,1.5),c,true,1.,0.,1,64.).cutoff,"ANGULAR_BRANCH_CUT");
 const auto two=evaluate(4,z,c,true,1.,.5,2,64.);ck(close_value(two.final_z,C(13./164.,0.)),"PROJECTIVE_MEMORY_TWO_STEPS");
 const double first=.25+std::exp(-d)-1.;const double dfirst=1.+std::sqrt(1.+first*first)-std::sqrt(4.+first*first);
 const auto two2=evaluate(9,z,c,true,1.,1.,2,64.);ck(close_value(two2.final_z,C(.25+std::exp(-dfirst)-std::exp(-d),0.)),"TRANSPORT_MEMORY_TWO_STEPS");
 (void)evaluate(9,C(5.,2.),C(-3.,1.),true,.3,1.2,20,64.);ck(same(two2,evaluate(9,z,c,true,1.,1.,2,64.)),"MEMORY_RESET");
 ck(evaluate(1,C(0.,.7072),C(0.,0.),true,2.,.5,1,64.).escaped,"FINAL_STEP_ESCAPE");
 for(int i=0;i<count;++i){const auto& sp=specs[i];std::set<std::tuple<int,int,bool,bool,bool,bool>> bins;int regular=0;
  for(int y=0;y<12;++y)for(int x=0;x<18;++x){C pix(sp.center_real+(x/17.-.5)*sp.vertical_span*16./9.,sp.center_imag+(y/11.-.5)*sp.vertical_span);auto r=evaluate(i,pix,C(sp.c_real,sp.c_imag),true,sp.lambda,sp.aux_default,64,64.);if(!r.pole&&!r.cutoff)++regular;bins.emplace(r.iterations,r.basin,r.escaped,r.converged,r.pole,r.cutoff);}
  ck(regular>0&&bins.size()>1,"DEFAULT_SAMPLE_VARIETY");
 }
 out<<"CF2_C_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
}
