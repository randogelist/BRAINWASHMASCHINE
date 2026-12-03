#pragma once
#include "cf3_b.hpp"
#include <limits>
#include <ostream>
namespace cf3_b_tests {
using C=cf3_b::C;
inline bool close(C a,C b,double t=1e-10){return std::abs(a-b)<=t*(1.+std::abs(b));}
inline bool run(std::ostream& out){
 bool all=true;int checks=0;auto ck=[&](bool x,const char* name){++checks;if(!x){all=false;out<<"CF3_B_FAIL="<<name<<'\n';}};
 const double q=.5,s=.7,z=.25;const C c(.2,.1);double product=1.;for(int j=0;j<6;++j)product*=1.+std::pow(q,j)*z;
 const double f=1./product,a1=2.,a2=4./3.,a3=8./21.,p1=a1*z*f,p2=a2*z*z*f,p3=a3*z*z*z*f;
 double logder=0.;for(int j=0;j<6;++j)logder-=std::pow(q,j)/(1.+std::pow(q,j)*z);
 double qp=1.;for(int j=0;j<6;++j)qp*=1.+std::pow(q,j+1)*z;
 double op=1.;for(int j=0;j<6;++j)op*=1.-std::pow(q,j)*z;
 double q2p=1.;for(int j=0;j<6;++j)q2p*=1.+std::pow(q,j+2)*z;
 C direct[10]={c+s*p3,c+s*p3/(1.+p2),c+s*(p1*p1-f*p2),c+s*p1*p3,c+s*z*z/qp,
 C(z,0.)-s*(p1-c)/(a1*f*(1.+z*logder)),C(z,0.)-s*(p3-c)/(a3*f*(3.*z*z+z*z*z*logder)),
 c+s*(1./q2p/f-1.)/z,c+s*p2*p3/(1.+p1*p1),c+s*p1*(-a1*z/op)};
 for(int mode=0;mode<10;++mode){
  auto p=cf3_b::prepare(mode,c,true,s,q);ck(p.valid,"PREPARE");C next;bool root=false;
  ck(cf3_b::step(p,C(z,0.),c,next,root)==cf3_b::Status::ok&&!root&&close(next,direct[mode]),"INDEPENDENT_FORMULA");
  auto r=cf3_b::evaluate(mode,C(.31,.12),c,true,s,q,32,64.);auto a=cf3_b::evaluatePrepared(C(.31,.12),p,32,64.);
  ck(r.final_z==a.final_z&&r.iterations==a.iterations&&r.pole==a.pole&&r.cutoff==a.cutoff&&r.converged==a.converged&&r.escaped==a.escaped,"PREPARED_PARITY");
  auto u=cf3_b::evaluate(mode,c,C(.9,.8),false,s,q,32,64.);auto v=cf3_b::evaluate(mode,C(.37,.19),c,true,s,q,32,64.);
  ck(u.final_z==v.final_z&&u.iterations==v.iterations&&u.pole==v.pole&&u.cutoff==v.cutoff,"PARAMETER_SEED");
  ck(!cf3_b::prepare(mode,c,true,s,.1).valid&&!cf3_b::prepare(mode,c,true,2.1,q).valid,"DOMAIN");
  ck(cf3_b::evaluate(mode,C(.1,0.),c,true,s,q,1,std::numeric_limits<double>::quiet_NaN()).cutoff,"NAN_BAILOUT");
  ck(cf3_b::evaluate(mode,C(mode==4?-2.:-1.,0.),c,true,s,q,1,64.).pole,"CLOCK_POLE");
 }
 {auto p=cf3_b::prepare(7,c,true,s,q);C next;bool root=false;ck(cf3_b::step(p,C(0.,0.),c,next,root)==cf3_b::Status::ok&&close(next,c+s*(1.+q-std::pow(q,6)-std::pow(q,7))),"DIFFERENCE_CONTINUATION_AT_ZERO");ck(cf3_b::step(p,C(-4.,0.),c,next,root)==cf3_b::Status::pole,"SHIFTED_CLOCK_ORIGINAL_POLE");}
 {auto p=cf3_b::prepare(6,C(0.,0.),true,1.,q);C next;bool root=false;ck(cf3_b::step(p,C(0.,0.),C(0.,0.),next,root)==cf3_b::Status::pole&&!root,"SHELL_NEWTON_ZERO_DERIVATIVE");}
 {auto p=cf3_b::prepare(4,c,true,s,q);C next;bool root=false;ck(cf3_b::step(p,C(-1.,0.),c,next,root)==cf3_b::Status::ok&&cf3_b::finite(next),"SHIFTED_CLOCK_REGULAR_AT_UNSHIFTED_POLE");}
 {auto r=cf3_b::evaluate(0,C(65.,0.),c,true,s,q,1,64.);ck(r.escaped&&r.iterations==0,"INITIAL_BAILOUT");}
 out<<"CF3_B_TEST="<<(all?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return all;
}
}
