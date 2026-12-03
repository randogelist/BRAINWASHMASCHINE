#pragma once
#include "nse_b_maps.hpp"
#include "nse_d_new.hpp"
#include <iostream>
#include <limits>
#include <cmath>
#include <complex>

// Independent hand-computable identities and limiting cases, not a proof of
// the NSE counterexamples or infinite-depth fractal classification.
namespace new_nse_tests {
using C=std::complex<double>;
inline bool complex_close(C a,C b,double tol=1e-10) {
  return std::abs(a-b)<tol*(1.+std::abs(b));
}
inline bool run(std::ostream& out) {
  int checks=0,errors=0;
  auto ck=[&](bool ok,const char* name) {
    ++checks; if(!ok){++errors;out<<"NSE_NEW_TEST_FAIL="<<name<<'\n';}
  };
  const double q=nse_b_maps::rho;
  C r,ri;
  for(C z:{C(.7,.1),C(1.2,.4),C(-.3,.8),C(0.,1.)}) {
    ck(nse_b_maps::rational(z,r)&&nse_b_maps::rational(1./z,ri)&&complex_close(r,ri),"B_R_RECIPROCAL");
    C rp,rm; const double e=1e-6;
    bool ok=nse_b_maps::rational(z+e,rp)&&nse_b_maps::rational(z-e,rm);
    C dr=.5*q*(1./((1.-q*z)*(1.-q*z))-1./((z-q)*(z-q)));
    ck(ok&&complex_close((rp-rm)/(2.*e),dr,2e-5),"B_R_DERIVATIVE");
  }
  ck(!nse_b_maps::rational(C(q,0),r),"B_FIRST_POLE");
  ck(!nse_b_maps::rational(C(1./q,0),r),"B_SECOND_POLE");
  C root(q,std::sqrt(1.-q*q));
  ck(nse_b_maps::rational(root,r)&&std::abs(r)<1e-12,"B_ROOT");
  ck(complex_close(nse_b_maps::shear_newton(root),root),"B_NEWTON_ROOT");
  for(double theta:{0.,.7,2.,3.}) {
    C z=std::polar(1.,theta);
    ck(nse_b_maps::rational(z,r)&&nse_b_maps::rt24(z,0.,ri)&&complex_close(r,ri,5e-11),"B_FOURIER_24");
    C x,y;
    ck(nse_b_maps::rt24(z,.13,x)&&nse_b_maps::rt24(1./z,.13,y)&&complex_close(x,y),"B_FOURIER_RECIPROCAL");
  }
  C f,df;nse_b_maps::borel_polynomial(0.,f,df);
  ck(complex_close(f,C(q/(1.-q),0),1e-13),"B_BOREL_A0");
  ck(complex_close(df,C(-q*(1.+q)/(4.*std::pow(1.-q,3)),0),1e-12),"B_BOREL_A1");
  const auto& bc=nse_b_maps::borel_coefficients();
  const double j2=q*(1.+11.*q+11.*q*q+q*q*q)/std::pow(1.-q,5);
  ck(complex_close(C(bc[2],0.),C(j2/64.,0.),1e-12),"B_BOREL_A2");
  for(C z:{C(0.,0.),C(1.,1.),C(.2,.2),C(.5,.5)}) {
    auto p=nse_b_maps::spectral(z,0.,8,false),q0=nse_b_maps::spectral(z,0.,8,true);
    ck(p.escaped==q0.escaped&&p.iterations==q0.iterations&&complex_close(p.final_z,q0.final_z),"B_TRANSPORT_T0");
  }
  // Invert the exact beta=1 shear displacement independently through 200
  // Fourier terms; the omitted tail is less than sum_{k>200} exp(-k)/k^2.
  { const double t=.7,y=.173,x0=.061; double displacement=0.;
    for(int k=1;k<=200;++k) { double k2=double(k)*k;
      displacement+=std::exp(-double(k))*(1.-std::exp(-t*k2))/k2*std::cos(2.*nse_b_maps::pi*k*y); }
    auto original=nse_b_maps::spectral(C(x0,y),0.,10,false);
    auto advected=nse_b_maps::spectral(C(x0+displacement,y),t,10,true);
    ck(original.escaped==advected.escaped&&original.iterations==advected.iterations&&complex_close(original.final_z,advected.final_z,1e-8),"B_TRANSPORT_FOURIER"); }
  ck(nse_b_maps::spectral(C(.5,.5),0,10,false).escaped,"B_SPECTRAL_GAP");
  ck(!nse_b_maps::spectral(C(0,0),0,10,false).escaped,"B_SPECTRAL_FIXED_CORNER");
  ck(nse_b_maps::evaluate(4,C(q,0),0,0,2,4).pole,"B_F_POLE");
  auto fx=nse_b_maps::evaluate(4,C(1,0),0,0,1,4);
  ck(complex_close(fx.final_z,C(25.+q/(1.-q),0)),"B_F_FIRST_ITERATE");
  for(C z:{C(.8,.2),C(1.2,.4),C(-.4,.6)}) {
    auto p=nse_b_maps::evaluate(4,z,0,0,1,4),v=nse_b_maps::evaluate(4,1./z,0,0,1,4);
    ck(complex_close(p.final_z,v.final_z),"B_F_RECIPROCAL");
    auto u=nse_b_maps::evaluate(6,z+1./z,0,0,1,8);
    ck(complex_close(u.final_z,p.final_z+1./p.final_z),"B_QUOTIENT_INTERTWINING");
    auto zt=nse_b_maps::evaluate(5,z,0,0,1,4);
    ck(complex_close(zt.final_z,p.final_z),"B_F_T0");
  }
  for(C z:{C(.2,-3.),C(.3,1.2)}) {
    auto p=nse_b_maps::evaluate(3,z,0,0,1,4);
    auto v=nse_b_maps::evaluate(3,-z,0,0,1,4);
    ck(complex_close(v.final_z,-p.final_z,1e-9),"B_JET_NEWTON_ODD");
  }
  { C z(.2,-3.);auto p=nse_b_maps::evaluate(3,z,0,0,1,4);
    auto v=nse_b_maps::evaluate(3,z+C(0,2*nse_b_maps::pi),0,0,1,4);
    ck(complex_close(v.final_z,p.final_z+C(0,2*nse_b_maps::pi),1e-9),"B_JET_NEWTON_PERIODIC"); }
  ck(!nse_d_new::anisotropic(C(0,0),10).escaped,"D_RECT_ORIGIN");
  ck(!nse_d_new::anisotropic(C(1,1),10).escaped,"D_RECT_UPPER_CORNER");
  ck(nse_d_new::anisotropic(C(.5,.5),10).escaped,"D_RECT_GAP");
  ck(nse_d_new::evaluate(1,C(1,0),0,0,10,4).escaped==nse_d_new::anisotropic(C(0,0),10).escaped,"D_RING_SLICE");
  ck(!nse_d_new::helical_slice(C(1,0),0,12).escaped,"D_HELICAL_FIXED");
  ck(nse_d_new::helical_slice(C(0,0),0,12).escaped,"D_HELICAL_GAP");
  ck(!nse_d_new::triangle(C(1,0),12).escaped,"D_TRIANGLE_FIXED");
  ck(nse_d_new::triangle(C(0,0),12).escaped,"D_TRIANGLE_GAP");
  ck(!nse_d_new::triangle(C(-.5,std::sqrt(3.)/2.),100).escaped,"D_TRIANGLE_UPPER_VERTEX");
  ck(!nse_d_new::triangle(C(-.5,-std::sqrt(3.)/2.),100).escaped,"D_TRIANGLE_LOWER_VERTEX");
  ck(nse_d_new::similarity_newton(C(1,0),0,0,10,4).converged,"D_NEWTON_ROOT");
  auto dn=nse_d_new::similarity_newton(C(1,0),0,std::log(2.),1,4);
  ck(complex_close(dn.final_z,C(52./51.,0)),"D_NEWTON_STEP");
  ck(nse_d_new::similarity_newton(C(0,0),0,0,5,4).pole,"D_NEWTON_POLE");
  ck(nse_d_new::similarity_newton(C(1,0),0,301,5,4).pole,"D_NEWTON_TAU_GUARD");
  ck(nse_d_new::helical_slice(C(1,0),std::numeric_limits<double>::infinity(),5).pole,"D_HELICAL_GUARD");
  ck(nse_d_new::cylinder_projection(C(3.,0.),.4,12).escaped,"D_PROJECTION_OUTSIDE");
  ck(nse_d_new::cylinder_projection(C(0.,0.),std::numeric_limits<double>::infinity(),12).pole,"D_PROJECTION_ANGLE_GUARD");
  { auto ray=nse_d_new::cylinder_projection(C(1.,.5),.4,12);
    ck(ray.field&&std::isfinite(ray.value)&&ray.value>=0.&&ray.value<=1.&&ray.iterations<=12,"D_PROJECTION_SCORE"); }

  ck(nse_d_new::helical_projection(C(2.,0.),.4,12).escaped,"D_HELIX_PROJECTION_OUTSIDE");
  ck(nse_d_new::helical_projection(C(0.,0.),std::numeric_limits<double>::infinity(),12).pole,"D_HELIX_PROJECTION_ANGLE_GUARD");
  { auto ray=nse_d_new::helical_projection(C(.5,.2),.4,12);
    ck((ray.field||ray.escaped)&&std::isfinite(ray.value)&&ray.value>=0.&&ray.value<=1.&&ray.iterations<=12,"D_HELIX_PROJECTION_SCORE"); }
  out<<"NSE_NEW_TEST="<<(errors?"FAIL":"PASS")<<" CHECKS="<<checks<<"\n";
  return errors==0;
}
}
