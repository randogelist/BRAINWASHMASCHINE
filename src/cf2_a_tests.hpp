#pragma once
#include "cf2_a.hpp"
#include <ostream>
#include <limits>

namespace cf2_a_tests {
using C=cf2_a::C;
inline bool close(C x,C y,double tol=1e-10){return std::abs(x-y)<=tol*(1.+std::abs(y));}
inline bool run(std::ostream& out){
 int n=0;bool pass=true;auto ck=[&](bool b,const char* name){++n;if(!b){pass=false;out<<"CF2_A_FAIL="<<name<<'\n';}};
 C h,d;ck(cf2_a::heat(C(0.,0.),1.5,h,d)&&close(h,1.5)&&close(d,-1.125),"HEAT_REMOVABLE");
 const double E=std::exp(-1.);ck(cf2_a::heat(C(1.,0.),1.,h,d)&&close(h,1.-E)&&close(d,2.*E-1.),"HEAT_VALUE_DERIVATIVE");
 for(int mode=0;mode<10;++mode){
  const double aux=mode<5?1.:.5;auto p=cf2_a::prepare(mode,C(.2,.1),true,.7,aux);ck(p.valid,"DEFAULT_PREPARE");
  const C x(.32,.14);auto a=cf2_a::evaluatePrepared(x,p,40,64.),b=cf2_a::evaluate(mode,x,C(.2,.1),true,.7,aux,40,64.);
  ck(a.final_z==b.final_z&&a.iterations==b.iterations&&a.escaped==b.escaped&&a.pole==b.pole&&a.cutoff==b.cutoff&&a.converged==b.converged,"PREPARED_DIRECT");
  auto parameter=cf2_a::evaluate(mode,C(.2,.1),C(.9,.8),false,.7,aux,40,64.);
  auto dyn=cf2_a::evaluate(mode,C(.37,.19),C(.2,.1),true,.7,aux,40,64.);
  ck(parameter.final_z==dyn.final_z&&parameter.iterations==dyn.iterations&&parameter.pole==dyn.pole&&parameter.cutoff==dyn.cutoff,"PLANE_SEED");
  ck(!cf2_a::prepare(mode,C(0.,0.),true,.7,mode<5?.01:.1).valid,"AUX_DOMAIN");
  ck(cf2_a::evaluate(mode,x,C(.2,.1),true,.7,aux,4,std::numeric_limits<double>::quiet_NaN()).cutoff,"BAILOUT_FINITE");
  ck(cf2_a::evaluate(mode,C(65.,0.),C(.2,.1),true,.7,aux,4,64.).escaped,"INITIAL_ESCAPE");
 }
 // Direct one-step identities at z=0: H_1=1, H_2=2, H'_1=-1/2.
 const C c(.2,.1);const double s=.7;
 for(int mode=0;mode<4;++mode){auto p=cf2_a::prepare(mode,c,true,s,1.);C next;bool root=false;auto status=cf2_a::step(p,C(0.,0.),c,next,root);const double f[]={-1.,0.,1.,-.5};ck(status==cf2_a::Step::ok&&!root&&close(next,c+s*f[mode]),"HEAT_STEP_ORIGIN");}
 {auto p=cf2_a::prepare(4,C(.5,0.),true,1.,1.);C next;bool root=false;ck(cf2_a::step(p,C(0.,0.),C(.5,0.),next,root)==cf2_a::Step::ok&&close(next,1.),"HEAT_NEWTON_FIRST_STEP");}
 {auto p=cf2_a::prepare(3,c,true,1.,1.);C next;bool root=false;ck(cf2_a::step(p,C(0.,2.*3.14159265358979323846),c,next,root)==cf2_a::Step::pole,"HEAT_LOG_POLE");p.strength=0.;ck(cf2_a::step(p,C(0.,2.*3.14159265358979323846),c,next,root)==cf2_a::Step::pole,"HEAT_LOG_ZERO_STRENGTH_POLE");}
 {const double q=.5;auto p=cf2_a::prepare(5,c,true,.7,q);C next;bool root=false;ck(cf2_a::step(p,C(.4,0.),c,next,root)==cf2_a::Step::ok&&close(next,c+.7*1.4/(1.+std::pow(q,6)*.4)),"FINITE_CLOCK_TELESCOPE");ck(cf2_a::step(p,C(-1.,0.),c,next,root)==cf2_a::Step::pole,"CLOCK_ORIGINAL_DOMAIN_POLE");}
 {const double q=.5;auto p=cf2_a::prepare(7,c,true,1.,q);const C x(.3,.2);C f,ld;ck(cf2_a::clock(x,q,f,ld)==cf2_a::Step::ok,"CLOCK_REGULAR");const C analytic=p.a2*f*(2.*x+x*x*ld);C fplus,lplus,fminus,lminus;const double eps=1e-6;cf2_a::clock(x+eps,q,fplus,lplus);cf2_a::clock(x-eps,q,fminus,lminus);const C approx=p.a2*((x+eps)*(x+eps)*fplus-(x-eps)*(x-eps)*fminus)/(2.*eps);ck(close(analytic,approx,1e-8),"SHELL_DERIVATIVE_INDEPENDENT");}
 {auto p=cf2_a::prepare(7,C(0.,0.),true,1.,.5);C next;bool root=false;ck(cf2_a::step(p,C(0.,0.),C(0.,0.),next,root)==cf2_a::Step::pole&&!root,"SHELL_MULTIPLE_ROOT_EXCLUDED");}
 out<<"CF2_A_TEST="<<(pass?"PASS":"FAIL")<<" CHECKS="<<n<<'\n';return pass;
}
}
