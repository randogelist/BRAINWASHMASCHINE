#pragma once
#include "nse_b_ten.hpp"
#include <limits>
#include <ostream>

namespace nse_b_ten_tests {
using nse_b_ten::C;
inline bool close_complex(C a,C b,double tol=1e-10) {return std::abs(a-b)<=tol*(1.+std::abs(b));}
inline bool run(std::ostream& os) {
  int checks=0; bool ok=true;
  auto ck=[&](bool b,const char* name){++checks;if(!b){ok=false;os<<"NSE_B_TEN_FAIL="<<name<<'\n';}};
  const double a=std::exp(-1.);
  const C z(.42,.31), c(-.16,.19); C r,ri,r2;
  ck(nse_b_ten::rational(z,a,r)&&nse_b_ten::rational(1./z,a,ri)&&close_complex(r,ri),"RECIPROCAL_IDENTITY");
  C fourier=0., phase=std::polar(1.,.73), power=1.;
  for(int k=1;k<=100;++k) {power*=phase;fourier+=std::pow(a,k)*power.real();}
  ck(nse_b_ten::rational(phase,a,ri)&&close_complex(ri,fourier,1e-12),"UNIT_CIRCLE_FOURIER");
  C dr,ddr,rp,rm,drp,drm,ignored; const double h=1e-5;
  ck(nse_b_ten::derivatives(z,a,r,dr,ddr)&&
     nse_b_ten::derivatives(z+h,a,rp,drp,ignored)&&
     nse_b_ten::derivatives(z-h,a,rm,drm,ignored)&&
     close_complex(dr,(rp-rm)/(2.*h),1e-7)&&close_complex(ddr,(drp-drm)/(2.*h),1e-7),"DERIVATIVES");
  ck(!nse_b_ten::rational(C(a,0.),a,ri)&&!nse_b_ten::rational(C(1./a,0.),a,ri),"RATIONAL_POLES");
  ck(nse_b_ten::rational(z,a*a,r2),"SCALE_VALUE");
  const double s=.3;
  for(int i=0;i<10;++i) {
    C expected=0., rr=r;
    if(i==2) nse_b_ten::rational(z*z,a,rr);
    if(i==7) nse_b_ten::rational(-z,a,rr);
    if(i==3) rr-=r2;
    if(i==4) rr+=r2;
    if(i==5) rr*=rr;
    if(i==6) rr*=z;
    if(i<8) expected=(i==1?z*z*z:z*z)+c+s*rr;
    else if(i==8) expected=z-s*(r-c)/dr;
    else {const C f=r-c;expected=z-s*2.*f*dr/(2.*dr*dr-f*ddr);}
    const auto out=nse_b_ten::evaluate(i,z,c,true,s,1.,1,100.);
    ck(out.iterations==1&&!out.pole&&!out.cutoff&&close_complex(out.final_z,expected,1e-10),"ONE_STEP_FORMULA");
    const auto pre=nse_b_ten::evaluate(i,z,c,true,s,1.,1,100.,a);
    ck(close_complex(out.final_z,pre.final_z)&&out.pole==pre.pole&&out.cutoff==pre.cutoff,"SCENE_PRECOMPUTED_DECAY");
    const auto px=nse_b_ten::evaluate(i,z,c,false,s,1.,1,100.);
    const C initial=i>=8?C(.6,.2):C(0.,0.);
    const auto equivalent=nse_b_ten::evaluate(i,initial,z,true,s,1.,1,100.);
    ck(close_complex(px.final_z,equivalent.final_z)&&px.pole==equivalent.pole&&px.converged==equivalent.converged,"PARAMETER_PLANE");
  }
  auto pole=nse_b_ten::evaluate(0,C(a,0.),c,true,s,1.,2,100.);
  auto square_pole=nse_b_ten::evaluate(2,C(std::sqrt(a),0.),c,true,s,1.,2,100.);
  ck(pole.pole&&square_pole.pole,"MAP_POLES");
  const C root(a,std::sqrt(1.-a*a));
  for(int i=8;i<10;++i) {
    const auto hit=nse_b_ten::evaluate(i,root,C(0.,0.),true,1.,1.,10,100.);
    ck(hit.converged&&!hit.pole&&hit.basin>=0&&close_complex(hit.final_z,root),"ROOT_CONVERGENCE");
    const auto nohit=nse_b_ten::evaluate(i,root,C(-.5,0.),true,0.,1.,1,100.);
    ck(!nohit.converged,"RESIDUAL_REQUIRED");
  }
  auto zero=nse_b_ten::evaluate(0,z,c,true,0.,1.,1,100.);
  ck(close_complex(zero.final_z,z*z+c),"ZERO_STRENGTH");
  for(int i=0;i<10;++i) {
    auto disabled=nse_b_ten::evaluate(i,C(a,0.),c,true,0.,1.,1,100.);
    ck(!disabled.pole&&!disabled.cutoff&&close_complex(disabled.final_z,i>=8?C(a,0.):C(i==1?a*a*a:a*a,0.)+c),"ZERO_STRENGTH_REMOVES_POLES");
  }
  const double nan=std::numeric_limits<double>::quiet_NaN();
  ck(nse_b_ten::evaluate(0,C(nan,0.),c,true,s,1.,1,100.).cutoff,"NONFINITE_INPUT");
  os<<"NSE_B_TEN_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
} // namespace nse_b_ten_tests
