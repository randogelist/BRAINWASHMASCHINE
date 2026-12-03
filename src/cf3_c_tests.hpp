#pragma once
#include "cf3_c.hpp"
#include <limits>
#include <ostream>
#include <set>
#include <tuple>
namespace cf3_c_tests {
using C=cf3_c::C;using Result=cf3_c::Result;
inline bool close(C a,C b,double tol=1e-9){return std::abs(a-b)<=tol*(1.+std::abs(b));}
inline bool same(const Result&a,const Result&b){return a.iterations==b.iterations&&a.basin==b.basin&&a.escaped==b.escaped&&a.converged==b.converged&&a.pole==b.pole&&a.cutoff==b.cutoff&&a.final_z==b.final_z&&a.trap==b.trap&&a.value==b.value&&a.field==b.field;}
inline bool run(std::ostream&out){
 bool ok=true;int checks=0;const auto ck=[&](bool v,const char* id,int mode=-1){++checks;if(!v){ok=false;out<<"CF3_C_FAIL="<<id<<" MODE="<<mode<<'\n';}};
 // z=0,t=1: m=(3,14,98,794,6818); independent closed-form substitutions.
 const double expected[]={4.,17./3.,1019./9.,10851.,427./49.,1./7.,33./98.,2./7.,2.,7.};
 for(int mode=0;mode<10;++mode){
  const auto one=cf3_c::evaluate(mode,C(0.),C(1.),true,1.,1.,1,1000.);
  ck(!one.pole&&!one.cutoff&&one.iterations==1&&close(one.final_z,C(expected[mode])),"ONE_STEP_RATIONAL",mode);
  const auto p=cf3_c::prepare(mode,C(.12,.07),true,.7,.8);
  ck(p.valid&&p.mode==mode,"PREPARE",mode);
  const auto a=cf3_c::evaluate(mode,C(.42,.13),C(.12,.07),true,.7,.8,40,64.);
  ck(same(a,cf3_c::evaluatePrepared(C(.42,.13),p,40,64.)),"PREPARED_PARITY",mode);
  const auto base=cf3_c::evaluate(mode,C(.42,.13),C(.12,.07),true,.7,.8,1,1000.);
  const auto timed=cf3_c::evaluate(mode,C(.42,.13),C(.12,.07),true,.7,1.1,1,1000.);
  const auto stronger=cf3_c::evaluate(mode,C(.42,.13),C(.12,.07),true,1.1,.8,1,1000.);
  ck(!base.cutoff&&!base.pole&&!timed.cutoff&&!timed.pole&&std::abs(base.final_z-timed.final_z)>1e-9,"CLOCK_IS_EFFECTIVE",mode);
  ck(!base.cutoff&&!base.pole&&!stronger.cutoff&&!stronger.pole&&std::abs(base.final_z-stronger.final_z)>1e-9,"STRENGTH_IS_EFFECTIVE",mode);
  const C gamma(.22,.19);
  const auto b=cf3_c::evaluate(mode,gamma,C(7.,2.),false,.7,.8,30,64.);
  const auto d=cf3_c::evaluate(mode,C(.37,.19),gamma,true,.7,.8,30,64.);
  ck(same(b,d),"PARAMETER_PLANE",mode);
  ck(!cf3_c::prepare(mode,C(0),true,.5,.09).valid&&!cf3_c::prepare(mode,C(0),true,.5,2.01).valid,"CLOCK_BOUNDS",mode);
  ck(!cf3_c::prepare(mode,C(0),true,-2.1,1.).valid&&!cf3_c::prepare(mode,C(0),true,2.1,1.).valid,"STRENGTH_BOUNDS",mode);
  const auto invalid=cf3_c::evaluate(mode,C(0),C(0),true,1.,1.,2,std::numeric_limits<double>::quiet_NaN());
  ck(invalid.cutoff,"NONFINITE_BAILOUT",mode);
  const auto spec=cf3_c::specs[mode];std::set<std::tuple<int,int,bool,bool,bool,bool>> bins;int regular=0;
  for(int y=0;y<12;++y)for(int x=0;x<18;++x){C z(spec.center_real+(double(x)+.5-9.)/18.*spec.vertical_span*16./9.,spec.center_imag+(double(y)+.5-6.)/12.*spec.vertical_span);
   auto r=cf3_c::evaluate(mode,z,C(spec.c_real,spec.c_imag),true,spec.lambda,spec.aux_default,64,64.);if(!r.cutoff&&!r.pole)++regular;bins.emplace(r.iterations,r.basin,r.escaped,r.converged,r.pole,r.cutoff);}
  ck(regular>0&&bins.size()>1,"DEFAULT_SAMPLE_VARIETY",mode);
 }
 C outv;ck(cf3_c::ratio(C(1),C(0),outv)==cf3_c::Status::pole,"ZERO_DENOMINATOR");
 ck(!cf3_c::prepare(-1,C(0),true,1,1).valid&&!cf3_c::prepare(10,C(0),true,1,1).valid,"MODE_BOUNDS");
 // Determinant identity: det Hankel = (4-1)^2(9-1)^2(9-4)^2 exp(-14tz).
 const C z(.11,.07);const double t=.7;C moments[5]={};for(double l:{1.,4.,9.}){C e=std::exp(-t*l*z);double pw=1.;for(int k=0;k<5;++k){moments[k]+=pw*e;pw*=l;}}
 C det=moments[0]*(moments[2]*moments[4]-moments[3]*moments[3])-moments[1]*(moments[1]*moments[4]-moments[2]*moments[3])+moments[2]*(moments[1]*moments[3]-moments[2]*moments[2]);
 ck(close(det,14400.*std::exp(-14.*t*z),1e-8),"HANKEL_VANDERMONDE");
 // Mean derivative formula independently checked against central difference.
 auto mean=[&](C w){C num=0.,den=0.;for(double l:{1.,4.,9.}){C e=std::exp(-t*l*w);den+=e;num+=l*e;}return num/den;};
 const C analytic=t*(moments[1]*moments[1]-moments[0]*moments[2])/(moments[0]*moments[0]);
 ck(close((mean(z+1e-5)-mean(z-1e-5))/(2e-5),analytic,1e-7),"MEAN_DERIVATIVE");
 out<<"CF3_C_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
}
