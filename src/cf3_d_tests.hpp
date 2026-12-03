#pragma once
#include "cf3_d.hpp"
#include <limits>
#include <ostream>
namespace cf3_d_tests {
using C=cf3_d::C;
inline bool same(const cf3_d::Result&a,const cf3_d::Result&b){return a.iterations==b.iterations&&a.escaped==b.escaped&&a.converged==b.converged&&a.pole==b.pole&&a.cutoff==b.cutoff&&a.final_z==b.final_z;}
inline bool run(std::ostream& out){
 bool ok=true;int checks=0;auto ck=[&](bool b,const char* label,int m){++checks;if(!b){ok=false;out<<"CF3_D_FAIL="<<label<<" MODE="<<m<<'\n';}};
 const C z(.34,.21),w(.17,-.13),c(.12,.09);const double nan=std::numeric_limits<double>::quiet_NaN();
 const auto close=[](C a,C b){return std::abs(a-b)<1e-10*(1.+std::abs(b));};
 for(int mode=0;mode<20;++mode){
  const auto& spec=cf3_d::specs[mode];const double aux=spec.aux_default;
  auto p=cf3_d::prepare(mode,c,true,.7,aux);ck(p.valid,"PREP",mode);
  C got,nw;auto st=cf3_d::advance(p,z,w,c,got,nw);ck(st==cf3_d::Step::ok,"STEP",mode);
  C f=0.;const double A=std::exp(aux),B=.3*std::exp(4.*aux);
  const auto h=[&](C x){return C(A*std::cos(x)+B*std::cos(2.*x));};
  const auto h1=[&](C x){return C(-A*std::sin(x)-2.*B*std::sin(2.*x));};
  const auto h2=[&](C x){return C(-A*std::cos(x)-4.*B*std::cos(2.*x));};
  const auto h3=[&](C x){return C(A*std::sin(x)+8.*B*std::sin(2.*x));};
  const auto R=[](C x,double r){return (x*x+r)/(1.+r*x*x);};
  const auto D=[](C x){return C(1.+std::sqrt(1.+x*x)-std::sqrt(4.+x*x));};
  const auto F=[](C x){return C((std::exp(x)-1.-x)/(x*x));};
  switch(mode){case 0:f=h(z)*h(z);break;case 1:f=h3(z)/h1(z);break;case 2:f=h(z)*h2(z)/(h1(z)*h1(z));break;case 3:f=std::pow(h1(z)/h(z),2);break;case 4:f=h1(z)-h1(w);break;
   case 5:f=R(z,aux)*R(z,-.25);break;case 6:f=R(z,aux)/R(z,-.25);break;case 7:f=R(z,aux)+R(z,-.25);break;case 8:f=R(z,aux)*(2.*z*(1.-aux*aux)/std::pow(1.+aux*z*z,2));break;case 9:f=R(z,aux)*R(w,aux);break;
   case 10:f=D(z)*D(z);break;case 11:f=D(z)/(1.+D(z));break;case 12:f=z*D(z);break;case 13:f=D(z)*std::exp(-aux*D(z));break;case 14:f=std::exp(-aux*D(z))*std::exp(-aux*D(w));break;
   case 15:f=F(z)*F(z)*F(z);break;case 16:f=z*F(z);break;case 17:f=F(z)/(1.+z*z);break;case 18:f=F(z+1.)/F(z);break;case 19:f=F(z)+F(w);break;}
  ck(close(got,c+.7*f),"FORMULA",mode);
  const bool mem=mode==4||mode==9||mode==14||mode==19;ck(nw==(mem?z:w),"MEMORY",mode);
  auto dyn=cf3_d::evaluate(mode,z,c,true,.7,aux,48,64.);ck(same(dyn,cf3_d::evaluatePrepared(z,p,48,64.)),"PREPARED",mode);
  auto x=cf3_d::evaluate(mode,c,C(-.8,.7),false,.7,aux,48,64.);auto y=cf3_d::evaluate(mode,C(.37,.19),c,true,.7,aux,48,64.);ck(same(x,y),"PLANES",mode);
  ck(cf3_d::evaluate(mode,C(nan,0),c,true,.7,aux,5,64.).cutoff&&cf3_d::evaluate(mode,z,c,true,.7,aux,5,nan).cutoff,"FINITE",mode);
  ck(cf3_d::evaluate(mode,C(65.,0),c,true,.7,aux,1,64.).escaped,"BAILOUT",mode);
  ck(!cf3_d::prepare(mode,c,true,2.1,aux).valid,"STRENGTH",mode);
 }
 C outv,outw; auto h0=cf3_d::prepare(1,c,true,1.,.1);ck(cf3_d::advance(h0,0.,0.,c,outv,outw)==cf3_d::Step::pole,"H1ZERO",1);
 auto p=cf3_d::prepare(17,c,true,1.,0.);ck(cf3_d::advance(p,C(0.,1.),0.,c,outv,outw)==cf3_d::Step::pole,"PHI_GATE_POLE",17);
 auto ratio=cf3_d::prepare(6,c,true,1.,.35);ck(cf3_d::advance(ratio,C(.5,0.),0.,c,outv,outw)==cf3_d::Step::pole,"RATIO_ZERO_POLE",6);
 auto branch=cf3_d::prepare(10,c,true,1.,0.);ck(cf3_d::advance(branch,C(0.,1.2),0.,c,outv,outw)==cf3_d::Step::ok&&cf3_d::finite(outv),"PRINCIPAL_SQRT_BRANCH",10);
 C u,du;ck(cf3_d::phi(0.,u,du)&&close(u,.5)&&close(du,1./6.),"PHI_ORIGIN",17);
 ck(!cf3_d::prepare(-1,c,true,1.,0.).valid&&!cf3_d::prepare(20,c,true,1.,0.).valid,"MODE",-1);
 out<<"CF3_D_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
}
