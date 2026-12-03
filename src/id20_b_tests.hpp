#pragma once
#include "id20_b.hpp"
#include <algorithm>
#include <cmath>
#include <ostream>

namespace id20_b_tests {
inline bool run(std::ostream& os) {
 bool ok=true;int checks=0;
 auto ck=[&](bool b,const char* name){++checks;if(!b){ok=false;os<<"ID20_B_FAIL="<<name<<'\n';}};
 using namespace id20_b;
 auto qmap=prepare(0,1.1,-.7,.5);
 auto twice=torus_cross_ten::spectrum(1.0);
 ck(qmap.valid,"COCYCLE_PREPARATION");
 bool qcorrect=true;
 for(int i=0;i<5;++i)qcorrect=qcorrect&&std::abs(qmap.second.a[i]-(2*qmap.first.a[i]-twice.a[i]))<1e-15;
 ck(qcorrect,"COCYCLE_FOURIER_IDENTITY");
 for(double t:{.1,.5,1.5,2.5}) {
  const auto p=prepare(3,1.,1.,t);long double dot=0.,a2=0.,b2=0.;
  for(int j=0;j<modes;++j){const long double a=p.first.a[j],b=p.second.a[j];dot+=a*b;a2+=a*a;b2+=b*b;}
  ck(p.valid&&a2>0&&b2>0&&std::abs(dot)<1e-11L*std::sqrt(a2*b2)&&std::abs(a2-b2)<1e-11L*a2,"GRAM_ORTHOGONAL_EQUAL_NORM");
 }
 const auto p=prepare(6,.15,1.5,.5);double z=0.,dz=0.;parabolic(p,0.,z,dz);
 ck(p.valid&&z==0.&&dz==0.,"PARABOLIC_FIXED_ORIGIN");
 double xx=0.,yy=0.,vx=.6,vy=.8;
 ck(step(p,xx,yy,vx,vy)&&xx==0.&&yy==0.&&vx==.6&&vy==.8,"PARABOLIC_JACOBIAN_IDENTITY");
 bool positive=true,periodic=true,nontrivial=true;
 for(int j=0;j<=128;++j){const double u=double(j)/128.;double v=0.,d=0.,w=0.,wd=0.;
  parabolic(p,u,v,d);parabolic(p,u+1.,w,wd);
  positive=positive&&v>=0.;periodic=periodic&&std::abs(v-w)<1e-13&&std::abs(d-wd)<1e-12;
  if(j>0&&j<128)nontrivial=nontrivial&&v>0.;}
 ck(positive&&periodic&&nontrivial,"CORRELATION_NONNEGATIVE_PERIODIC_UNIQUE_ZERO");
 double a=0.,ap=0.,b=0.,bp=0.;const double h=1e-6,u=.314;
 parabolic(p,u-h,a,ap);parabolic(p,u+h,b,bp);parabolic(p,u,z,dz);
 ck(std::abs((b-a)/(2*h)-dz)<1e-8,"CORRELATION_ANALYTIC_DERIVATIVE");
 // Independent finite-difference Jacobians check analytic tangent updates and
 // determinant-one of all ten actual wrapped maps at regular torus points.
 for(int i=0;i<10;++i){
  const auto prep=prepare(i,.31,-.27,.5);const double x0=.231,y0=.413,eps=1e-6;
  auto point=[&](double x,double y,double& ox,double& oy){double tx=1.,ty=0.;bool good=step(prep,x,y,tx,ty);ox=x;oy=y;return good;};
  double xp=0.,yp=0.,xm=0.,ym=0.,xq=0.,yq=0.,xr=0.,yr=0.;
  const bool valid=point(x0+eps,y0,xp,yp)&&point(x0-eps,y0,xm,ym)&&point(x0,y0+eps,xq,yq)&&point(x0,y0-eps,xr,yr);
  const double j11=std::remainder(xp-xm,1.)/(2*eps),j21=std::remainder(yp-ym,1.)/(2*eps);
  const double j12=std::remainder(xq-xr,1.)/(2*eps),j22=std::remainder(yq-yr,1.)/(2*eps);
  ck(valid&&std::abs(j11*j22-j12*j21-1.)<2e-6,"AREA_PRESERVATION");
  double x=x0,y=y0,tx=.6,ty=.8;const bool stepped=step(prep,x,y,tx,ty);
  ck(stepped&&std::abs(tx-(.6*j11+.8*j12))<2e-6&&std::abs(ty-(.6*j21+.8*j22))<2e-6,"TANGENT_JACOBIAN");
  auto r=evaluatePrepared(C(x0,y0),prep,64);
  ck(!r.cutoff&&r.field&&r.iterations==64&&std::isfinite(r.value)&&r.value>=0.&&r.value<=1.,"FINITE_PORTRAIT");
 }
 ck(!prepare(-1,1.,1.,.5).valid&&!prepare(10,1.,1.,.5).valid&&!prepare(3,1.,1.,0.).valid,"INVALID_SCOPE");
 os<<"ID20_B_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
}
