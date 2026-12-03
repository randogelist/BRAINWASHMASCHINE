#pragma once
#include "cf2_b.hpp"
#include <limits>
#include <ostream>
namespace cf2_b_tests {
using C=cf2_b::C;
inline bool close(C a,C b,double t=1e-9){return std::abs(a-b)<=t*(1.+std::abs(b));}
inline bool same(const cf2_b::Result&a,const cf2_b::Result&b){return a.iterations==b.iterations&&a.basin==b.basin&&a.escaped==b.escaped&&a.converged==b.converged&&a.pole==b.pole&&a.cutoff==b.cutoff&&a.final_z==b.final_z&&a.trap==b.trap;}
inline bool run(std::ostream& out){
 int checks=0;bool ok=true;auto ck=[&](bool b,const char* s){++checks;if(!b){ok=false;out<<"CF2_B_FAIL="<<s<<'\n';}};
 // m(0)=(3,14,98,794): unscaled exact finite-moment fixtures.
 const double exact[]={98.,1512.,98./9.,49./505.,7./3.};
 for(int i=0;i<5;++i){auto p=cf2_b::prepare(i,C(0.),true,1.,0.);C next,f,df;
   ck(cf2_b::step(p,C(0.),C(0.),next,f,df)==cf2_b::Status::ok&&close(next,C(exact[i],0.)),"ZERO_MOMENTS_EXACT");
 }
 // Independent H derivative trigonometric substitution at z=pi/2,tau=0.
 const double pi=3.14159265358979323846; const C z(pi/2.,0.),c(.2,.1);const double ratio=-1.2;
 const C expected[]={z+.4*ratio,c+.6*ratio,c+.5*ratio*ratio,z-(C(-1.,0.)-c)/1.2,z-((C(1.,0.)-c)/-2.4)};
 const double gain[]={.4,.6,.5,1.,1.};
 for(int i=5;i<10;++i){auto p=cf2_b::prepare(i,c,true,gain[i-5],0.);C next,f,df;
   ck(cf2_b::step(p,z,c,next,f,df)==cf2_b::Status::ok&&close(next,expected[i-5]),"HEAT_DERIVATIVE_FIXTURE");
 }
 for(int i=0;i<10;++i){const auto& sp=cf2_b::specs[i];const C selected(sp.c_real,sp.c_imag),pixel(.37,.19);
   const auto p=cf2_b::prepare(i,selected,true,sp.lambda,sp.aux_default);
   ck(p.valid,"DEFAULT_PREPARE");
   ck(same(cf2_b::evaluate(i,pixel,selected,true,sp.lambda,sp.aux_default,40,64.),cf2_b::evaluatePrepared(pixel,p,40,64.)),"PREPARED_PARITY");
   if(i!=5){const auto a=cf2_b::evaluate(i,selected,C(.4,.2),false,sp.lambda,sp.aux_default,30,64.);
     const auto b=cf2_b::evaluate(i,C(.37,.19),selected,true,sp.lambda,sp.aux_default,30,64.);ck(same(a,b),"PLANE_SEED");}
   ck(!cf2_b::prepare(i,selected,true,2.01,sp.aux_default).valid,"STRENGTH_DOMAIN");
   ck(cf2_b::evaluate(i,pixel,selected,true,sp.lambda,sp.aux_default,8,std::numeric_limits<double>::quiet_NaN()).cutoff,"NONFINITE_BAILOUT");
   ck(cf2_b::evaluate(i,C(65.,0.),selected,true,sp.lambda,sp.aux_default,1,64.).escaped,"INITIAL_ESCAPE");
 }
 ck(!cf2_b::prepare(-1,C(0.),true,1.,0.).valid&&!cf2_b::prepare(10,C(0.),true,1.,0.).valid,"MODE_DOMAIN");
 ck(!cf2_b::prepare(6,C(0.),true,1.,.51).valid,"TAU_DOMAIN");
 for(int i:{5,6,7})ck(cf2_b::evaluate(i,C(0.),C(.2,0.),true,1.,0.,1,64.).pole,"ZERO_FLOW_SINGULAR");
 ck(cf2_b::evaluate(8,C(0.),C(0.),true,1.,0.,1,64.).converged,"ZERO_CRITICAL_ROOT");
 ck(cf2_b::evaluate(9,C(0.),C(0.),true,1.,0.,1,64.).pole,"COLLISION_UNDEFINED_EXACT_ROOT");
 ck(!cf2_b::evaluate(8,C(.5,0.),C(2.,0.),true,0.,0.,8,64.).converged,"ZERO_STRENGTH_NONROOT");
 const auto last=cf2_b::evaluate(0,C(0.),C(0.),true,1.,0.,1,64.);
 ck(last.escaped&&last.iterations==1&&close(last.final_z,C(98.,0.)),"POST_STEP_BAILOUT");
 const auto dynamic=cf2_b::evaluate(5,C(.5,.1),C(50.,0.),true,.4,.1,8,64.);
 ck(same(dynamic,cf2_b::evaluate(5,C(.5,.1),C(-80.,0.),false,.4,.1,8,64.)),"FLOW_C_UNUSED_AND_SINGLE_PLANE");
 out<<"CF2_B_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
} // namespace cf2_b_tests
