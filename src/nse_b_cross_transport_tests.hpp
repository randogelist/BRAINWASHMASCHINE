#pragma once
#include "nse_b_cross_transport.hpp"
#include <limits>
#include <ostream>

namespace nse_b_cross_transport_tests {
inline bool run(std::ostream& out) {
  using namespace nse_b_cross_transport;
  bool ok=true;int checks=0;
  auto ck=[&](bool value,const char* name) {++checks;if(!value){ok=false;out<<"B_CROSS_TRANSPORT_FAIL="<<name<<'\n';}};
  const auto p=prepare(.5,.8);
  ck(p.valid,"PREPARED");
  double d0,s0,d1,s1;
  displacement_and_slope(p,.31,d0,s0);
  displacement_and_slope(p,1.31,d1,s1);
  ck(std::abs(d0-d1)<1e-13 && std::abs(s0-s1)<1e-12,"PERIODIC");
  const double h=1e-6;
  double dm,sm,dp,sp;
  displacement_and_slope(p,.31-h,dm,sm);
  displacement_and_slope(p,.31+h,dp,sp);
  ck(std::abs((dp-dm)/(2.*h)-s0)<1e-8,"DISPLACEMENT_DERIVATIVE");

  const C point(.23,.41);
  const auto result=evaluatePrepared(point,p,25);
  const auto shifted=evaluatePrepared(point+C(3.,-2.),p,25);
  ck(result.field && !result.cutoff && result.iterations==25 &&
     result.value>=0. && result.value<=1.,"GROWTH_FINITE");
  ck(std::abs(result.final_z-shifted.final_z)<1e-9 && std::abs(result.value-shifted.value)<1e-9,
     "TORUS_PERIODIC");
  const auto zero=evaluate(point,0.,.8,25);
  ck(zero.field && std::abs(zero.final_z-point)<1e-15 && std::abs(zero.value-.5)<1e-15,
     "ZERO_COUPLING_IDENTITY");
  const auto noheat=evaluate(point,1.,0.,25);
  ck(noheat.field && std::abs(noheat.final_z-point)<1e-15 && std::abs(noheat.value-.5)<1e-15,
     "ZERO_TIME_IDENTITY");
  const auto one=evaluatePrepared(point,p,1);
  const auto xp=evaluatePrepared(point+C(h,0.),p,1).final_z;
  const auto xm=evaluatePrepared(point-C(h,0.),p,1).final_z;
  const auto yp=evaluatePrepared(point+C(0.,h),p,1).final_z;
  const auto ym=evaluatePrepared(point-C(0.,h),p,1).final_z;
  const C jx=(xp-xm)/(2.*h),jy=(yp-ym)/(2.*h);
  ck(std::abs(jx.real()*jy.imag()-jy.real()*jx.imag()-1.)<1e-7,"FINITE_DIFF_DETERMINANT_ONE");
  double dy,ry,dx,rx;
  displacement_and_slope(p,one.final_z.real(),dy,ry);
  const double oldy=wrap(one.final_z.imag()-dy);
  displacement_and_slope(p,oldy,dx,rx);
  const double oldx=wrap(one.final_z.real()-dx);
  ck(std::abs(C(oldx,oldy)-point)<1e-13,"INVERSE_SHEARS");
  const double nan=std::numeric_limits<double>::quiet_NaN();
  ck(!prepare(nan,1.).valid && !prepare(1.,nan).valid && !prepare(1.,-1.).valid &&
     evaluate(C(nan,0.),1.,1.,5).cutoff,"INVALID_INPUT");
  out<<"B_CROSS_TRANSPORT_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
  return ok;
}
} // namespace nse_b_cross_transport_tests
