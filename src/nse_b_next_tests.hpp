#pragma once
#include "nse_b_next.hpp"
#include <cmath>
#include <ostream>

namespace nse_b_next_tests {
using C=nse_b_next::C;
inline bool closeValue(C a,C b,double tol=1e-9) {return std::abs(a-b)<=tol*(1.+std::abs(b));}
inline bool run(std::ostream& os) {
  bool ok=true;int checks=0;
  auto ck=[&](bool pass,const char* name){++checks;if(!pass){ok=false;os<<"NSE_B_NEXT_FAIL="<<name<<'\n';}};
  const double a=std::exp(-1.), strength=.23, k=.5;
  const C z(.62,.37), c(-.21,.19), q(1.,.2); C r,rinv,h,j;
  ck(nse_b_next::rational(z,a,r)&&nse_b_next::rational(1./z,a,rinv)&&closeValue(r,rinv),"R_RECIPROCAL");
  ck(nse_b_next::heatJet(z,a,h),"HEAT_JET_FINITE");
  const C unit=std::polar(1.,.71);C hk,hsum=0.,power=1.;
  for(int i=1;i<=80;++i){power*=unit;hsum-=std::pow(a,i)*double(i*i)*power.real();}
  ck(nse_b_next::heatJet(unit,a,hk)&&closeValue(hk,hsum,1e-11),"HEAT_JET_FOURIER");
  C dr,ddr;const C d1=1.-a*z,d2=z-a;
  dr=.5*a*(1./(d1*d1)-1./(d2*d2));
  ddr=a*(a/(d1*d1*d1)+1./(d2*d2*d2));
  ck(nse_b_next::logJet(z,a,j)&&closeValue(j,(z*dr+z*z*ddr)/(z*dr)),"LOG_JET_IDENTITY");
  C ji;ck(nse_b_next::logJet(1./z,a,ji)&&closeValue(ji,-j),"LOG_JET_INVERSION");
  C j0;ck(nse_b_next::logJet(C(0.,0.),a,j0)&&closeValue(j0,C(1.,0.)),"LOG_JET_ZERO_REGULAR");
  const C dddr=3.*a*(a*a/(d1*d1*d1*d1)-1./(d2*d2*d2*d2));
  ck(closeValue(dddr/dr-1.5*(ddr/dr)*(ddr/dr),-6./((z*z-1.)*(z*z-1.))),"SCHWARZIAN_IDENTITY");
  auto cay=nse_b_next::evaluate(3,z,c,true,strength,1.,1,100.);
  auto cayi=nse_b_next::evaluate(3,1./z,c,true,strength,1.,1,100.);
  ck(!cay.cutoff&&!cayi.cutoff&&closeValue(cayi.final_z,1./cay.final_z),"CAYLEY_RECIPROCAL");
  const double diff=1e-6;
  auto cp=nse_b_next::evaluate(3,z+diff,c,true,strength,1.,1,100.);
  auto cm=nse_b_next::evaluate(3,z-diff,c,true,strength,1.,1,100.);
  const double cayGrowth=.5+.5*std::tanh(3.*std::log(std::abs((cp.final_z-cm.final_z)/(2.*diff))));
  ck(cay.field&&std::abs(cay.value-cayGrowth)<1e-7,"CAYLEY_TANGENT_GROWTH");
  auto caypole=nse_b_next::evaluate(3,C(a,0.),c,true,strength,1.,1,100.);
  ck(!caypole.pole&&!caypole.cutoff&&closeValue(caypole.final_z,C(-a,0.)),"CAYLEY_REMOVABLE_POLE");
  C rc;ck(nse_b_next::rational(c,a,rc),"MOVING_PARAMETER");
  auto mv=nse_b_next::evaluate(4,z,c,true,strength,1.,1,100.);
  ck(!mv.pole&&!mv.cutoff&&closeValue(mv.final_z,z+strength/(r-rc)),"MOVING_RECIPROCAL_FORMULA");
  auto mp=nse_b_next::evaluate(4,z+diff,c,true,strength,1.,1,100.);
  auto mm=nse_b_next::evaluate(4,z-diff,c,true,strength,1.,1,100.);
  const double mvGrowth=.5+.5*std::tanh(3.*std::log(std::abs((mp.final_z-mm.final_z)/(2.*diff))));
  ck(mv.field&&std::abs(mv.value-mvGrowth)<1e-7,"MOVING_TANGENT_GROWTH");
  auto mvrem=nse_b_next::evaluate(4,C(a,0.),c,true,strength,1.,1,100.);
  ck(!mvrem.pole&&!mvrem.cutoff&&closeValue(mvrem.final_z,C(a,0.)),"MOVING_REMOVABLE_R_POLE");
  ck(nse_b_next::evaluate(4,c,c,true,strength,1.,1,100.).pole&&nse_b_next::evaluate(4,1./c,c,true,strength,1.,1,100.).pole,"MOVING_PAIR_POLES");
  const C s=z+1./z, ds=1.+a*a-a*s, factor=a*(1.-a*a)/(2.*ds*ds);
  ck(closeValue((z*dr)*(z*dr),(s*s-4.)*factor*factor),"QUOTIENT_JET_IDENTITY");
  auto quotient=nse_b_next::evaluate(5,s,c,true,strength,1.,1,100.);
  ck(closeValue(quotient.final_z,s*s+c+strength*(s*s-4.)*factor*factor),"QUOTIENT_FIRST_STEP");
  nse_b_next::Heat h1,hplus,hminus,h2,h3;
  const double eps=1e-5;
  ck(nse_b_next::heat(q,k,h1)&&nse_b_next::heat(q,k+eps,hplus)&&nse_b_next::heat(q,k-eps,hminus)&&closeValue((hplus.u-hminus.u)/(2.*eps),-h1.l2,1e-8),"HEAT_EQUATION");
  ck(h1.terms<=128&&std::isfinite(h1.tail),"HEAT_TAIL_TEST");
  bool seriesParity=true;
  for(double kk : {.1,.3,1.}) for(C zz : {C(.5,.1),C(.7,.7),C(1.7,.3),C(1.,0.)}) {
    nse_b_next::Heat x;seriesParity=seriesParity&&nse_b_next::heat(zz,kk,x);
    C u=0.,l2=0.,l4=0.;const double rad=std::abs(zz),ang=std::arg(zz);
    for(int n=1;n<=128;++n) {
      const double nd=double(n),b=-nd-kk*nd*nd,rr=nd*std::log(rad);
      const C t=.5*(std::polar(std::exp(b+rr),nd*ang)+std::polar(std::exp(b-rr),-nd*ang));
      u+=t;l2+=nd*nd*t;l4+=nd*nd*nd*nd*t;
    }
    seriesParity=seriesParity&&closeValue(x.u,u,2e-11)&&closeValue(x.l2,l2,2e-11)&&closeValue(x.l4,l4,2e-11);
  }
  ck(seriesParity,"HEAT_RECURRENCE_DIRECT_SUM");
  nse_b_next::Heat hp;
  ck(nse_b_next::heat(C(1.2,0.),k,hp)&&hp.u.real()>0.&&
     (hp.l4/hp.u-(hp.l2/hp.u)*(hp.l2/hp.u)).real()>=-1e-12,"HEAT_VARIANCE_POSITIVE");
  ck(nse_b_next::heat(C(1.2,0.),2.*k,h2)&&nse_b_next::heat(C(1.2,0.),3.*k,h3)&&
     (hp.u*h3.u-h2.u*h2.u).real()>=-1e-12,"HEAT_GRAM_POSITIVE");
  auto hv=nse_b_next::evaluate(6,q,c,true,strength,k,1,100.);
  ck(!hv.cutoff&&closeValue(hv.final_z,q*q+c+strength*(h1.l4/h1.u-(h1.l2/h1.u)*(h1.l2/h1.u))),"HEAT_VARIANCE_STEP");
  ck(nse_b_next::evaluate(6,C(0.,0.),c,true,strength,k,1,100.).cutoff,"HEAT_ZERO_CUTOFF");
  auto hp1=nse_b_next::evaluate(6,q,c,false,strength,k,1,100.);
  auto hp2=nse_b_next::evaluate(6,C(1.,0.),q,true,strength,k,1,100.);
  ck(closeValue(hp1.final_z,hp2.final_z)&&hp1.cutoff==hp2.cutoff,"HEAT_PARAMETER_NONZERO_SEED");
  auto tri=nse_b_next::evaluate(8,z,c,true,strength,1.,1,100.);
  ck(closeValue(tri.final_z,std::conj(z)*std::conj(z)+c+strength*std::conj(r)),"TRICORN_FORMULA");
  for(int i=0;i<9;++i) {
    const auto zero=nse_b_next::evaluate(i,z,c,true,0.,i==2?0.:(i==6||i==7?k:1.),1,100.);
    const C expect=(i==3||i==4)?z:i==8?std::conj(z)*std::conj(z)+c:z*z+c;
    ck(!zero.cutoff&&!zero.pole&&closeValue(zero.final_z,expect),"ZERO_COUPLING_REDUCTION");
  }
  ck(nse_b_next::evaluate(2,C(1.,0.),c,true,strength,1.,1,100.).pole,"SCHWARZIAN_POLE");
  ck(!nse_b_next::evaluate(2,C(a,0.),c,true,strength,1.,1,100.).pole,"SCHWARZIAN_REMOVABLE_R_POLE");
  auto gate=nse_b_next::evaluate(2,z,c,true,strength,.2,1,100.);
  ck(closeValue(gate.final_z,z*z+c-6.*C(strength,.2)/((z*z-1.)*(z*z-1.))),"SCHWARZIAN_COMPLEX_COUPLING");
  os<<"NSE_B_NEXT_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
} // namespace nse_b_next_tests
