#pragma once
#include "a48_d.hpp"
#include <ostream>
#include <cmath>
namespace a48_d_tests {
using C=std::complex<double>;
inline bool closeval(C x,C y,double tol=1e-8){return std::abs(x-y)<=tol*(1.+std::abs(y));}
inline bool run(std::ostream& out){int checks=0;bool okay=true;
 auto ck=[&](bool v,const char* label){++checks;if(!v){okay=false;out<<"A48_D_FAIL="<<label<<"\n";}};
 C z,d,v;
 ck(a48_special::E(-1.,z)&&closeval(z,0.),"GAMMA_E_MINUS_ONE");
 ck(a48_special::E(0.,z)&&closeval(z,1.),"GAMMA_E_ZERO");
 ck(a48_special::E(1.,z)&&closeval(z,2.),"GAMMA_E_ONE");
 ck(a48_special::E(2.,z)&&closeval(z,2.5),"GAMMA_E_TWO");
 ck(a48_special::E_with_derivative(-1.,z,d)&&closeval(d,.596347362323194,1e-8),"GAMMA_E_DERIVATIVE_AT_NEGATIVE_INTEGER");
 ck(a48_special::moment(0.,z)&&closeval(z,1.),"MOMENT_ZERO");
 ck(a48_special::moment(1.,z)&&closeval(z,25.),"MOMENT_ONE");
 ck(a48_special::moment(2.,z)&&closeval(z,1120.),"MOMENT_TWO");
 ck(!a48_special::moment(-2.5,z),"MOMENT_POLE_GUARD");
 ck(a48_special::erfc(0.,z)&&closeval(z,1.),"ERFC_ZERO");
 ck(a48_special::erfc(1.,z)&&closeval(z,std::erfc(1.)),"ERFC_ONE");
 ck(a48_d::second_borel(0.,z,&d)&&closeval(z,1.)&&closeval(d,-25.),"SECOND_BOREL_ZERO_JET");
 ck(a48_d::second_borel(.01,z)&&closeval(z,.7636266,1e-5),"SECOND_BOREL_POINT");
 ck(a48_d::second_borel(.02468604406226714,z,&d) && std::abs(z+.02468604406226714*d)<1e-10,"SECOND_BOREL_CRITICAL_SEED");
 ck(!a48_d::second_borel(7.,z),"SECOND_BOREL_DOMAIN_GUARD");
 ck(a48_d::jet_log(0.,z)&&closeval(z,0.),"JET_LOG_ZERO");
 ck(a48_d::jet_log(.2,z)&&closeval(z,.2/(1.-std::exp(-.2))-1.),"JET_LOG_VALUE");
 ck(a48_d::gamma_cross(0.,z)&&closeval(z,0.),"GAMMA_RATIO_ZERO");
 ck(a48_d::gamma_cross(1.,z)&&closeval(z,5./8.),"GAMMA_RATIO_ONE");
 ck(a48_d::gamma_cross(2.,z)&&closeval(z,64./75.),"GAMMA_RATIO_TWO");
 { C zz(.066190339819862609,2.4979004180211195),u,v; const double h=1e-5; ck(a48_d::gamma_cross(zz+h,u) && a48_d::gamma_cross(zz-h,v) && std::abs((u-v)/(2.*h))<1e-6,"GAMMA_RATIO_CRITICAL_SEED");}
 { C u,v;const double h=1e-5,zc=-1.9729124546317816; ck(a48_special::moment(zc+h,u)&&a48_special::moment(zc-h,v)&&std::abs((u-v)/(2.*h))<1e-6,"MOMENT_CRITICAL_SEED");}
 const auto& j=a48_d::J3();double sw=0.,sm=0.,sm2=0.;for(int i=0;i<3;i++){sw+=j.weight[i];sm+=j.weight[i]*j.roots[i];sm2+=j.weight[i]*j.roots[i]*j.roots[i];}
 ck(closeval(sw,1.)&&closeval(sm,25.)&&closeval(sm2,1120.),"J3_MOMENT_RECONSTRUCTION");
 ck(a48_d::echo(0.,z)&&closeval(z,0.),"ECHO_ZERO");
 ck(a48_d::echo(.001,z)&&closeval(z,.001*.001,1e-7),"ECHO_QUADRATIC_JET");
 ck(a48_d::echo(1e-8,z)&&std::abs(z.real()-1e-16)<1e-22 && std::abs(z.imag())<1e-24,"ECHO_TINY_Z_STABILITY");
 for(double root:{25.33632974,97.68272013,289.29531966}){C p=a48_d::christoffel(root),dp=a48_d::christoffel_derivative(root);ck(std::abs(p/dp)<1e-6,"CHRISTOFFEL_ROOT");}
 auto r=a48_d::evaluate(0,std::sqrt(2.)-1.,0.,1.,.5,5,16.,true);ck(r.converged&&r.basin==0,"RADIAL_EXACT_ROOT");
 r=a48_d::evaluate(1,C(0.,std::sqrt(2.)),0.,1.,.5,5,16.,true);ck(r.converged&&r.basin==0,"AXIAL_EXACT_ROOT");
 r=a48_d::evaluate(2,0.,C(.3,.2),.6,.5,1,16.,true);ck(closeval(r.final_z,C(.3,.2)-1.),"STRAIN_RATIO_FIRST_STEP");
 r=a48_d::evaluate(2,-1.,0.,1.,.25,1,16.,true);ck(!r.pole && closeval(r.final_z,-2.),"STRAIN_RATIO_REMOVABLE_T_POLE");
 r=a48_d::evaluate(3,1.,C(.3,.2),.6,0.,1,16.,true);ck(closeval(r.final_z,C(.3,.2)),"TRIAD_CRITICAL_VALUE");
 r=a48_d::evaluate(5,0.,C(.3,.2),.6,0.,1,16.,true);ck(closeval(r.final_z,C(.3,.2)),"COTH_CRITICAL_VALUE");
 r=a48_d::evaluate(7,0.,C(.3,.2),.6,0.,1,16.,true);ck(closeval(r.final_z,C(.3,.2)),"SECOND_BOREL_FIRST_STEP");
 r=a48_d::evaluate(8,0.,C(.3,.2),.6,0.,1,16.,true);ck(closeval(r.final_z,C(.3,.2)),"ECHO_FIRST_STEP");
 r=a48_d::evaluate(10,1.,C(-.792,0),.03,0.,1,16.,true);ck(closeval(r.final_z,1.-.03*.792),"MEMORY_SYNC_STEP");
 r=a48_d::evaluate(11,0.,C(.3,.2),.6,0.,1,16.,true);ck(closeval(r.final_z,C(.9,.2)),"MOMENT_FIRST_STEP");
 out<<"A48_D_TEST="<<(okay?"PASS":"FAIL")<<" CHECKS="<<checks<<"\n";return okay;
}
}
