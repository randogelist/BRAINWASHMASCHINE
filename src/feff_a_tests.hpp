#pragma once
#include "feff_a_radial_maps.hpp"
#include "nse_a_transfer.hpp"
#include "feff_a_extra_maps.hpp"
#include <algorithm>
#include <cmath>
#include <complex>
#include <ostream>
// Exact cross-checks of the new finite models; no PDE claims.
namespace feff_a_tests {
inline bool run(std::ostream& out) {
 int checks=0,failures=0;
 auto verify=[&](bool ok,const char *tag){++checks;if(!ok){++failures;out<<"FEFF_A_TEST_FAIL="<<tag<<"\n";}};
 auto almost_equal=[](std::complex<double> a,std::complex<double> b,double d=1e-10){return std::abs(a-b)<=d*(1+std::abs(b));};
using C=std::complex<double>; using namespace feff_a_radial;
 for(int n=2;n<=12;++n){
  for(C x:{C(.2,.4),C(-2.2,.3),C(1.5,-.5)}){
   const C z=1./(1.+x);auto a=evaluate(0,x,0,n,1,100);auto b=evaluate(1,z,0,n,1,100);
   verify(!a.pole&&!b.pole&&almost_equal(1./(1.+a.final_z),b.final_z,1e-8),"RADIAL_RECIPROCAL_CONJUGACY");
  }
 }
 auto r=evaluate(0,0.,0,2,1,100);verify(almost_equal(r.final_z,C(5./16.,0)),"N2_POINT_ZERO");
 r=evaluate(1,1.,0,2,1,100);verify(almost_equal(r.final_z,C(16./21.,0)),"N2_POINT_RECIPROCAL");
 for(C root:{C(-2,1),C(-2,-1)}){r=evaluate(0,root,0,2,50,100);verify(r.converged&&almost_equal(r.final_z,root),"N2_ROOT");}
 r=evaluate(0,-1.,0,2,5,100);verify(!r.pole&&!r.converged&&almost_equal(r.final_z,-1.),"RADIAL_POLE_FIXED_CONTINUATION");
 for(C root:{C(-2.,1.),C(-2.,-1.)}) {
  auto a=feff_a_radial::evaluate(0,root+C(1e-6,0),0,2,100,100);
  auto b=feff_a_radial::evaluate(0,root-C(1e-6,0),0,2,100,100);
  auto c=feff_a_radial::evaluate(1,1./(1.+root+C(1e-6,0)),0,2,100,100);
  auto d=feff_a_radial::evaluate(1,1./(1.+root-C(1e-6,0)),0,2,100,100);
  verify(a.converged&&b.converged&&a.basin==b.basin,"RADIAL_ROOT_COLOR_STABILITY");
  verify(c.converged&&d.converged&&c.basin==d.basin&&a.basin==c.basin,"RADIAL_CHART_COLOR_STABILITY");
 }

 for(C z:{C(.2,.4),C(-.4,.3),C(1.3,.2),C(2,0)}){
  auto a=evaluate(2,z,0,2,1,100);auto b=evaluate(3,z*z,0,2,1,100);
  verify(!a.pole&&!b.pole&&almost_equal(a.final_z*a.final_z,b.final_z,1e-9),"HALLEY_SQUARE_SEMICONJUGACY");
  auto neg=evaluate(2,-z,0,2,1,100);verify(almost_equal(neg.final_z,-a.final_z),"HALLEY_ODDNESS");
 }
 r=evaluate(2,2.,0,2,1,100);verify(almost_equal(r.final_z,C(104./85.,0)),"HALLEY_DIRECT_ONE_STEP");
 for(C root:{C(0,0),C(1,0),C(-1,0)}) {r=evaluate(2,root,0,2,10,100);verify(r.converged,"HALLEY_ROOT");}
 {
  using namespace a_transfer; const double b=std::sqrt(495.),v=530./(27.*std::sqrt(55.));
  const C energy(25.5,.3),eta=(energy-25.)/b;
  C x=(eta-v)/2.,y=eta/2.,z=1.;
  const C invariant=x*x+y*y+z*z-2.*x*y*z-1.;
  verify(almost_equal(invariant,C(14045./8019.,0),1e-11),"TRACE_INITIAL_INVARIANT");
  for(int n=1;n<=5;++n){ C nxt=2.*x*y-z;z=y;y=x;x=nxt;
   auto got=fibonacci_trace(energy,1.,n,1000.);
   verify(!got.escaped&&almost_equal(got.final_z,x,1e-10),"TRACE_RECURRENCE");
   verify(almost_equal(x*x+y*y+z*z-2.*x*y*z-1.,invariant,1e-9),"TRACE_INVARIANT");
  }
  verify(std::abs(axis_hamiltonian_derivative(.2606898534))<1e-8,"KICK_FIXED_POINT");
  auto hit=kicked(C(.2606898534,0),.05,.12,1,100);verify(almost_equal(hit.final_z,C(.2606898534,0),1e-9),"KICK_FIXED_STATE");
  const C p(.3,.2);const double h=1e-6;auto step=[&](C u){return kicked(u,.05,.12,1,100).final_z;};
  const C dx=(step(p+C(h,0))-step(p-C(h,0)))/(2*h),dy=(step(p+C(0,h))-step(p-C(0,h)))/(2*h);
  verify(std::abs(dx.real()*dy.imag()-dx.imag()*dy.real()-1.)<1e-8,"KICK_AREA_PRESERVING");
  auto H=[&](double X,double Z){return stream_hamiltonian(X,Z,1.);};
  double dHdx=(H(p.real()+h,p.imag())-H(p.real()-h,p.imag()))/(2*h);
  double dHdz=(H(p.real(),p.imag()+h)-H(p.real(),p.imag()-h))/(2*h);
  const double sq=2*p.real()+p.imag()*p.imag();
  const double phi2=std::exp(-sq)*(sq*sq+4*sq+5)/std::pow(1+sq,3);
  verify(std::abs(dHdx-(4*phi_prime(sq)+8*p.real()*phi2))<1e-8,"STREAM_AXIAL_COMPONENT");
  verify(std::abs(dHdz-8*p.real()*p.imag()*phi2)<1e-8,"STREAM_RADIAL_COMPONENT");
  auto fld=frozen_stream(p,1.);verify(fld.field&&std::abs(fld.value-(.5+.45*std::tanh(H(p.real(),p.imag()))))<1e-12,"STREAM_VALUE");
 }
 {
  using namespace feff_a_extra_maps;
  for(C z:{C(.2,.4),C(-.4,.3),C(1.3,.2)}){
   auto a=feff_a_extra_maps::evaluate(0,z,0,0,1,100),b=feff_a_extra_maps::evaluate(1,z*z,0,0,1,100);
   verify(!a.pole&&!b.pole&&almost_equal(a.final_z*a.final_z,b.final_z,1e-9),"CUBIC_NEWTON_SQUARE");
   auto y=feff_a_extra_maps::evaluate(3,z,0,0,1,100),xi=feff_a_extra_maps::evaluate(4,(z*z-C(1,0))/4.,0,0,1,100);
   verify(!y.pole&&!xi.pole&&almost_equal((y.final_z*y.final_z-C(1,0))/4.,xi.final_z,1e-9),"BOREL_SQUARE");
   auto h=feff_a_extra_maps::evaluate(6,z,0,0,1,100),hs=feff_a_extra_maps::evaluate(7,z*z,0,0,1,100);
   verify(!h.pole&&!hs.pole&&almost_equal(h.final_z*h.final_z,hs.final_z,1e-8),"H_JET_SQUARE");
   C f,df;bool ok=jet_function(z,f,df);const double d=1e-6;C fp,dp,fm,dm;
   bool ok2=jet_function(z+C(d,0),fp,dp)&&jet_function(z-C(d,0),fm,dm);
   verify(ok&&ok2&&almost_equal((fp-fm)/(2*d),df,1e-8),"H_JET_DERIVATIVE");
  }
  for(C w:{C(0,1./std::sqrt(6.)),C(0,-1./std::sqrt(6.))}) {
   auto h=feff_a_radial::evaluate(4,w,0,2,4,100);verify(h.field&&std::abs(h.value-1.)<1e-12,"SCHWARZ_TRAP_ZERO");
  }
  bool valid=false; const C g0=gram2(0.,valid);verify(valid&&almost_equal(g0,1.),"GRAM_VALUE_ZERO");
  const double d=1e-6;C gp=gram2(d,valid),gm=gram2(-d,valid);verify(valid&&almost_equal((gp-gm)/(2*d),1.,1e-8),"GRAM_FIRST_MOMENT");
  auto rp=feff_a_extra_maps::evaluate(5,1.,0,0,1,100);verify(rp.pole,"A_REPELLER_ORIGINAL_POLE");
  auto re=feff_a_extra_maps::evaluate(6,1.,0,0,5,100);verify(!re.pole&&!re.escaped&&almost_equal(re.final_z,1.),"A_JET_ORIGINAL_POLE_REMOVABLE");
  C v,dv;verify(jet_function(C(1e-5,0),v,dv)&&almost_equal(v/(C(1e-15,0)),C(4./3.,0),1e-8),"A_JET_ORIGIN_ORDER");
  for(C w:{C(0,0),C(1,0),C(-1,0)}){auto z=feff_a_extra_maps::evaluate(0,w,0,0,10,100);verify(z.converged,"A_CUBIC_ROOT");}
  for(C seed:{C(1e-4,0),C(1e-5,0),C(1e-6,0),C(-1e-6,0),C(0,1e-6),C(1e-6,1e-6)}) {
   auto h=feff_a_extra_maps::evaluate(6,seed,0,0,100,100);
   verify(h.converged&&!h.pole&&h.basin==0,"A_TRIPLE_ZERO_CONVERGENCE");
   auto q=feff_a_extra_maps::evaluate(7,seed*seed,0,0,100,100);
   verify(q.converged&&!q.pole&&q.basin==0,"A_TRIPLE_ZERO_QUOTIENT");
  }

 }
 out<<"FEFF_A_TEST="<<(failures?"FAIL":"PASS")<<" CHECKS="<<checks<<"\n";
 return failures==0;
}
}
