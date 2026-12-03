#pragma once
#include "a_ten.hpp"
#include <ostream>
namespace a_ten_tests {
using a_ten::C;
inline bool close_enough(C a,C b,double tol=1e-9){return std::abs(a-b)<=tol*(1.+std::abs(b));}
inline bool run(std::ostream& os){
  bool all=true;int count=0;
  auto ck=[&](bool ok,const char* label){++count;if(!ok){all=false;os<<"A_TEN_FAIL="<<label<<'\n';}};
  using a_ten::evaluate;
  ck(close_enough(evaluate(0,C(.2,.1),0.,.5,1,100.,true).final_z,1.5*C(.2,.1)-.5*C(.2,.1)*C(.2,.1)*C(.2,.1)),"GRADIENT_STEP");
  ck(!evaluate(0,C(1.,0),0.,2.,5,100.,true).converged,"GRADIENT_REPELLING_ROOT");
  ck(evaluate(0,C(1.,0),0.,.5,5,100.,true).converged,"GRADIENT_ATTRACTING_ROOT");
  {C tau(.7,.2),seed=std::sqrt((1.+tau)/(3.*tau));ck(close_enough(evaluate(0,tau,0.,.5,1,100.,false).final_z,(1.+tau)*seed-tau*seed*seed*seed),"GRADIENT_PARAMETER");}
  ck(close_enough(evaluate(1,0.,0.,0.,1,100.).final_z,C(4./3.,0)),"HALLEY_PROFILE");
  ck(evaluate(1,-3.,0.,0.,1,100.).pole,"HALLEY_POLE");
  ck(close_enough(evaluate(2,C(-1.8,0),0.,0.,1,100.).final_z,C(29.5-5.-37.5,0)),"SCHWARZIAN_STEP");
  ck(evaluate(2,C(5,0),0.,0.,2,100.).escaped,"SCHWARZIAN_FIXED_DOMAIN");
  ck(close_enough(evaluate(3,1.,0.,0.,1,100.).final_z,C(2.,0)),"COLLISION_NEWTON_STEP");
  {C g,dg;double mass;bool ok=a_fourier_stream::theta(0.,g,dg,mass);auto r=evaluate(4,C(.1,.2),0.,0.,1,100.);ck(ok&&close_enough(r.final_z,C(.1,.2)-4.*dg/g),"FOURIER_SLOPE_STEP");}
  ck(std::abs(a_ten::p3(C(.1173019663,0)))<1e-8,"SPECTRAL_POLYNOMIAL_ROOT");
  {C z(.5,.2);auto r=evaluate(5,z,0.,0.,1,100.);ck(close_enough(r.final_z,z-a_ten::p3(z)/a_ten::dp3(z)),"SPECTRAL_NEWTON_STEP");}
  {C z(.3,.2),g;bool ok=a_ten::g3(z,g);auto r=evaluate(6,z,0.,0.,1,100.);ck(ok&&close_enough(r.final_z,128.+g),"SPECTRAL_CANTOR_STEP");}
  ck(evaluate(6,C(4,0),0.,0.,2,100.).escaped,"SPECTRAL_FIXED_DOMAIN");
  {C energy(700.,100.),w=a_ten::b1/(energy-a_ten::a1);auto r=evaluate(7,w,0.,0.,1,100.);ck(!r.escaped&&close_enough(r.final_z,0.,1e-8),"SCHUR_FIRST_BRANCH");}
  ck(close_enough(evaluate(8,C(1.,0),C(.5,0),0.,1,100.).final_z,C(1.45,0)),"PROJECTIVE_STEP");
  {C z(.4,.3),c(.5,.2);auto r=evaluate(9,z,c,0.,1,100.,true);ck(close_enough(r.final_z,-z/(z*z+c*c)),"SYMBOL_STEP");}
  {C c(.5,.2);auto r=evaluate(9,c,0.,0.,1,100.,false);ck(close_enough(r.final_z,-1./(2.*c)),"SYMBOL_PARAMETER_CRITICAL_STEP");}
  ck(evaluate(9,0.,0.,0.,1,100.,false).pole,"SYMBOL_DEGENERATE");
  ck(evaluate(9,C(.2,.3),C(.5,0),0.,200,8.,true).converged,"SYMBOL_ATTRACTING_TWO_CYCLE");
  ck(!evaluate(9,C(1000.,0),C(.5,0),0.,1,8.,true).escaped,"SYMBOL_INFINITY_RETURNS");
  ck(evaluate(8,C(1.,.2),C(.5,.25),0.,100,64.).field,"PROJECTIVE_FINITE_ANGLE_FIELD");
  ck(!evaluate(6,C(1.75103429,0),0.,0.,1,100.).escaped,"SPECTRAL_FOCUSED_CAMERA");
  ck(!evaluate(7,C(7.201132065,-1.39178292),0.,0.,1,100.).escaped,"SCHUR_FOCUSED_CAMERA");
  os<<"A_TEN_CHECKS="<<count<<" STATUS="<<(all?"PASS":"FAIL")<<'\n';return all;
}
}
