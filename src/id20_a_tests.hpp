#pragma once
#include "id20_a.hpp"
#include <array>
#include <cmath>
#include <ostream>

namespace id20_a_tests {
using C=id20_a::C;
inline bool close(double a,double b,double tol=1e-9){return std::isfinite(a)&&std::isfinite(b)&&std::abs(a-b)<=tol*(1.+std::abs(b));}
inline bool run(std::ostream& out){
  bool ok=true;int checks=0;
  auto ck=[&](bool v,const char* label){++checks;if(!v){ok=false;out<<"ID20_A_FAIL="<<label<<'\n';}};
  for(int i=0;i<4;++i){
    const auto p=id20_a::prepare(i,0.,0.,.5), shifted=id20_a::prepare(i,.15,0.,.5);
    const double reference=2.*std::sin(torus_cross_ten::pi/double(i+3))/.9365027652415605;
    ck(p.valid&&close(p.gamma,reference,1e-10)&&shifted.valid&&close(shifted.gamma-p.gamma,.15),"RESONANCE_CONTINUATION");
  }
  ck(!id20_a::prepare(-1,0.,0.,.5).valid&&!id20_a::prepare(10,0.,0.,.5).valid&&
     !id20_a::prepare(0,0.,0.,0.).valid,"PARAMETER_GUARDS");
  const auto p=id20_a::prepare(5,2.14,0.,.5);
  const double y=.7681561217558022;
  double h=0.,hp=0.,factor=0.;id20_a::twoData(p,y,h,hp,factor);
  ck(std::abs(std::remainder(h,1.))<1e-11,"PERIOD_TWO_SYMMETRY_ROOT");
  const double eps=1e-6;double h1=0.,h2=0.,tmp=0.,tmp2=0.;
  id20_a::twoData(p,y+eps,h1,tmp,tmp2);id20_a::twoData(p,y-eps,h2,tmp,tmp2);
  ck(close(hp,(h1-h2)/(2.*eps),2e-7),"PERIOD_TWO_SCALAR_DERIVATIVE");
  auto twice=[&](double px,double py){double a=0.,b=0.;id20_a::advance(p,px,py,a,b);id20_a::advance(p,px,py,a,b);return std::array<double,2>{px,py};};
  const double x=id20_a::wrap(-y);auto f0=twice(x,y);
  ck(id20_a::torus_distance(x,y,f0[0],f0[1])<1e-10,"PERIOD_TWO_ORBIT");
  auto xp=twice(x+eps,y),xm=twice(x-eps,y),yp=twice(x,y+eps),ym=twice(x,y-eps);
  const double trace=std::remainder(xp[0]-xm[0],1.)/(2.*eps)+std::remainder(yp[1]-ym[1],1.)/(2.*eps);
  ck(close(2.-trace,factor,2e-6),"PERIOD_TWO_RETURN_TRACE_FACTOR");
  // Independently reconstruct each finite near-recurrence using a complete orbit.
  for(int i=0;i<5;++i){
    const auto q=id20_a::prepare(i,i<4?0.:2.14,0.,.5);const int lag=i==4?2:i+3,N=7;
    std::array<C,16> orbit{};orbit[0]=C(.213,.341);double xx=orbit[0].real(),yy=orbit[0].imag();
    for(int j=1;j<N+lag;++j){double a=0.,b=0.;id20_a::advance(q,xx,yy,a,b);orbit[std::size_t(j)]=C(xx,yy);}
    double minDist=std::numeric_limits<double>::infinity();
    for(int j=0;j<N;++j){const auto v=orbit[std::size_t(j)],v1=orbit[std::size_t(j+1)],vn=orbit[std::size_t(j+lag)];
      if(i!=4||id20_a::torus_distance(v.real(),v.imag(),v1.real(),v1.imag())>1e-5)
        minDist=std::min(minDist,id20_a::torus_distance(v.real(),v.imag(),vn.real(),vn.imag()));}
    if(!std::isfinite(minDist))minDist=.5*std::sqrt(2.);
    auto result=id20_a::evaluatePrepared(orbit[0],q,N);
    ck(!result.cutoff&&result.field&&close(result.value,id20_a::fieldMap(minDist,q.gain,10.)),"RETURN_WINDOW_ORBIT");
  }
  // At N=1 check the singular-value vs directional stretch against the
  // closed 2x2 shear formula, independently of matrix-product accumulation.
  {
    const auto q=id20_a::prepare(9,1.5,0.,.5);double xx=.23,yy=.34,a=0.,b=0.;
    id20_a::advance(q,xx,yy,a,b);
    const double chi=(a+b)*(a+b)+(a*b)*(a*b);
    const double logSigma=std::asinh(.5*std::sqrt(chi));
    const double gap=std::max(0.,logSigma-.5*std::log1p(b*b));
    const auto r=id20_a::evaluatePrepared(C(.23,.34),q,1);
    ck(r.field&&!r.cutoff&&close(r.value,id20_a::fieldMap(gap,q.gain,40.),1e-10),"STRETCH_GAP_ONE_STEP");
  }
  for(int i=0;i<10;++i){
    const auto q=id20_a::prepare(i,i<4?0.:id20_a::specs[i].lambda,0.,.5);
    bool valid=q.valid;
    for(int k=0;k<8;++k){auto r=id20_a::evaluatePrepared(C(.07+.103*k,.13+.07*k),q,12);valid=valid&&r.field&&!r.cutoff&&std::isfinite(r.value)&&r.value>=0.&&r.value<=1.;}
    ck(valid,"FINITE_FIELD");
    const auto aa=id20_a::evaluatePrepared(C(.213,.341),q,12),
      bb=id20_a::evaluatePrepared(C(1.213,-.659),q,12);
    ck(aa.field==bb.field&&aa.cutoff==bb.cutoff&&close(aa.value,bb.value,2e-8),"TORUS_PERIODICITY");
  }
  out<<"ID20_A_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
} // namespace id20_a_tests
