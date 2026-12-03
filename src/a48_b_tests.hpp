#pragma once
#include "a48_b.hpp"
#include <ostream>
namespace a48_b_tests {
inline bool run(std::ostream& log){
 using namespace a48_b;bool good=true;int checks=0;
 auto ck=[&](bool b,const char* label){++checks;if(!b){good=false;log<<"A48_B_FAIL="<<label<<"\n";}};
 auto close=[](C x,C y,double tol=1e-9){return std::abs(x-y)<=tol*(1.+std::abs(y));};
 C v;int order;
 ck(heat_trunc(C(.001),4,v)&&close(v,1.-25.*.001+560.*1e-6-13650.*1e-9+376530.*1e-12,1e-12),"heat_T4");
 ck(switched_count(C(.25),16,order)&&order==4,"switch4");
 ck(switched_count(C(-.5),16,order)&&order==0,"switch_negative");
 ck(switched_count(C(.001),8,order)&&order==8,"switch_clipped");
 ck(!switched_count(C(0),16,order),"switch_zero");
 ck(sheet_product(C(0),v)&&close(v,1.-ee,2e-12),"sheet_product_zero");
 ck(!sheet_product(C(-.25),v),"sheet_product_pole");
 ck(stokes_newton(C(1./6.),v)&&close(v,C(1./6.),1e-12),"stokes_root");
 ck(!stokes_newton(C(1./3.),v),"stokes_pole");
 ck(jet_defect(C(0),v)&&close(v,ee-2.,1e-11),"defect_zero");
 ck(!jet_defect(C(2),v),"defect_cut");
 ck(jet_defect(C(-1),v)&&v.real()>0.&&v.real()<ee-2.&&std::abs(v.imag())<1e-12,"defect_negative");
 std::array<C,5> a{};ck(heat_moments(C(0),a)&&close(a[0],1.)&&close(4.*a[1],-25.)&&close(16.*a[2],1120.),"heat_moments_zero");
 ck(heat_ratio(C(0),v)&&close(v,4.),"heat_ratio_zero");
 ck(!heat_moments(C(-1),a),"heat_branch");
 ck(mellin_ratio(C(1),v)&&close(v,.298173681161597,2e-8),"mellin_one");
 ck(!mellin_ratio(C(1.5),v),"mellin_pole");
 ck(toda_beta(C(0),v)&&close(v,1.,2e-7),"toda_zero");
 ck(close(pade_num(0.)/pade_den(0.),1.),"pade_zero");
 ck(close(pade_derivative(0.),0.),"pade_critical");
 const auto root=evaluate(2,C(1./6.),C(0),1.,0.,30,20.,true);
 ck(root.converged&&!root.cutoff&&!root.pole,"stokes_converged");
 const auto pole=evaluate(2,C(1./3.),C(0),1.,0.,30,20.,true);
 ck(pole.pole&&!pole.escaped,"stokes_pole_class");
 const auto cut=evaluate(3,C(2.),C(0),1.,0.,1,20.,true);
 ck(cut.cutoff&&!cut.escaped,"defect_domain_class");
 const auto branch=evaluate(4,C(-1.),C(0),1.,0.,1,20.,true);
 ck(branch.cutoff&&!branch.escaped,"heat_domain_class");
 const auto a1=evaluate(9,C(.2,.1),C(.3,.2),.5,.4,1,20.,true);
 ck(close(a1.final_z,C(.4,0.)),"memory_simultaneous_x");
 const auto p=evaluate(5,C(.1,.2),C(-.3,.6),.8,0.,1,20.,false);
 ck(close(p.final_z,C(.1,.2)),"pade_parameter_seed");
 for(int i=0;i<10;++i){
  const auto& s=specs[i];const C point(s.center_real+.1,s.center_imag+.2);
  auto a=evaluate(i,point,C(s.c_real,s.c_imag),s.lambda,s.aux_default,3,30.,s.default_plane==1);
  ck(finite(a.final_z),"finite_result");
 }
 log<<"A48_B_CHECKS="<<checks<<" STATUS="<<(good?"PASS":"FAIL")<<"\n";return good;
}
}
