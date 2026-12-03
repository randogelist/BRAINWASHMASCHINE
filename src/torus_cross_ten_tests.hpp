#pragma once
#include "torus_cross_ten.hpp"
#include <cmath>
#include <limits>
#include <ostream>

namespace torus_cross_ten_tests {
using torus_cross_ten::C;
inline double torusDiff(double a,double b) {double d=a-b;return d-std::round(d);}
inline bool closeTorus(double a,double b,double t=1e-9) {return std::abs(torusDiff(a,b))<=t;}
// Deliberately independent direct-trigonometric reference for map steps.
// mode=0: full series; mode=1: odd modes; mode=2: even modes.
inline double referenceD(double kappa,double x,int mode=0,bool derivative=false) {
  double v=0.;
  for(int k=1;k<=16;++k) {
    if((mode==1 && !(k%2)) || (mode==2 && (k%2)))continue;
    const double kd=double(k), w=std::exp(-kd)*(-std::expm1(-kappa*kd*kd))/(kd*kd);
    v+=derivative?-2.*torus_cross_ten::pi*kd*w*std::sin(2.*torus_cross_ten::pi*kd*x):
                   w*std::cos(2.*torus_cross_ten::pi*kd*x);
  }
  return v;
}
inline bool run(std::ostream& out) {
  bool ok=true;int checks=0;
  auto ck=[&](bool v,const char* name){++checks;if(!v){ok=false;out<<"TORUS_CROSS_TEN_FAIL="<<name<<'\n';}};
  auto invalid=torus_cross_ten::prepare(-1,1.,1.,.5);
  ck(!invalid.valid&&!torus_cross_ten::prepare(10,1.,1.,.5).valid,"INVALID_CANDIDATE");
  ck(!torus_cross_ten::prepare(0,std::numeric_limits<double>::quiet_NaN(),1.,.5).valid,"NAN_INPUT");
  ck(!torus_cross_ten::prepare(0,1.,1.,-.1).valid,"INVALID_AUXILIARY");
  auto parity=torus_cross_ten::prepare(0,1.,1.,.5);
  bool parityOk=true;for(int j=1;j<=torus_cross_ten::modes;++j) {
    const auto n=std::size_t(j-1);
    if(j%2==0)parityOk=parityOk&&parity.first.a[n]==0.&&parity.second.a[n]>0.;
    else parityOk=parityOk&&parity.second.a[n]==0.&&parity.first.a[n]>0.;
  }
  ck(parityOk,"EVEN_ODD_FOURIER_SELECTION");
  auto band=torus_cross_ten::prepare(1,1.,1.,.5);bool bandOk=true;
  for(double v:band.second.a)bandOk=bandOk&&v>0.;
  ck(bandOk,"HEAT_BAND_POSITIVE_COEFFICIENTS");
  for(int i=0;i<10;++i) {
    const auto& spec=torus_cross_ten::specs[i];const double aux=spec.aux_default;
    const auto p=torus_cross_ten::prepare(i,.45,.4,aux);
    double x=.245,y=.372,t=.217,vx=1.,vy=0.;
    const bool first=torus_cross_ten::step(p,x,y,t,vx,vy);
    const double xx=x,yy=y,tx=vx,ty=vy,phase=t;
    x=.245;y=.372;t=.217;vx=0.;vy=1.;
    const bool second=torus_cross_ten::step(p,x,y,t,vx,vy);
    ck(first&&second&&closeTorus(x,xx)&&closeTorus(y,yy)&&std::abs(tx*vy-vx*ty-1.)<1e-10,"AREA_PRESERVATION");
    // Direct reference applies the proposed coordinate formulas in their
    // stated composition order, independent of the optimized recurrence.
    double rx=.245,ry=.372,rt=.217;
    const double g=.45,d=.4,k=(i==3||i==4||i==9)?.5:aux;
    if(i==0) {rx+=g*referenceD(k,ry,1);ry+=d*referenceD(k,rx,2);}
    else if(i==1) {rx+=g*referenceD(k,ry);ry+=d*(referenceD(k+1.,rx)-referenceD(k,rx));}
    else if(i==2) {rx+=g*referenceD(k,ry);ry+=d*referenceD(k,rx,0,true)/(2.*torus_cross_ten::pi);}
    else if(i==3) {rx+=g*referenceD(.5,ry);ry+=d*referenceD(1.,2.*rx+aux);}
    else if(i==4) {rx+=aux+g*referenceD(.5,ry);ry+=d*referenceD(.5,rx);}
    else if(i==5) {ry-=d*referenceD(k,rx);rx-=g*referenceD(k,ry);ry+=d*referenceD(k,rx);rx+=g*referenceD(k,ry);}
    else if(i==6) {const double z=referenceD(k,rx+ry);rx+=g*z;ry-=g*z;const double z2=referenceD(k+.5,rx-ry);rx-=d*z2;ry-=d*z2;}
    else if(i==7||i==8) {rx+=g*referenceD(k,ry);const double a=rx,b=ry;
      if(i==7){rx=2.*a+b;ry=a+b;}else{rx=a+b;ry=-a;}ry+=d*referenceD(k+.5,rx);}
    else {rx+=g*referenceD(.5,ry+rt);ry+=d*referenceD(1.,rx-rt);rt+=aux;}
    ck(closeTorus(xx,rx,2e-12)&&closeTorus(yy,ry,2e-12)&&closeTorus(phase,rt,2e-12),"DIRECT_ONE_STEP_FORMULA");
    const double h=1e-6;
    auto point=[&](double px,double py) {double ph=.217,a=1.,b=0.;torus_cross_ten::step(p,px,py,ph,a,b);return C(px,py);};
    const C xp=point(.245+h,.372),xm=point(.245-h,.372),yp=point(.245,.372+h),ym=point(.245,.372-h);
    ck(std::abs(torusDiff(xp.real(),xm.real())/(2*h)-tx)<2e-6 &&
       std::abs(torusDiff(xp.imag(),xm.imag())/(2*h)-ty)<2e-6 &&
       std::abs(torusDiff(yp.real(),ym.real())/(2*h)-vx)<2e-6 &&
       std::abs(torusDiff(yp.imag(),ym.imag())/(2*h)-vy)<2e-6,"ANALYTIC_TANGENT");
    ck(i==9?closeTorus(phase,.217+aux):closeTorus(phase,.217),"PHASE_EVOLUTION");
    const auto one=torus_cross_ten::evaluatePrepared(C(.25,.375),p,8);
    const auto two=torus_cross_ten::evaluate(i,C(1.25,-.625),.45,.4,aux,8);
    ck(one.field&&!one.cutoff&&two.field&&!two.cutoff&&std::isfinite(one.value)&&one.value>=0.&&one.value<=1.&&
       closeTorus(one.final_z.real(),two.final_z.real(),1e-8)&&closeTorus(one.final_z.imag(),two.final_z.imag(),1e-8)&&
       std::abs(one.value-two.value)<1e-8,"PERIODIC_PREPARED_PARITY");
    if(i!=7&&i!=8) {
      auto zero=torus_cross_ten::prepare(i,0.,0.,aux);
      // Drift remains a translation when the two shear strengths vanish.
      double ax=.245,ay=.372,at=.217,avx=1.,avy=0.;
      const bool good=torus_cross_ten::step(zero,ax,ay,at,avx,avy);
      ck(good&&closeTorus(ax,.245+(i==4?aux:0.))&&closeTorus(ay,.372)&&std::abs(avx-1.)<1e-12&&std::abs(avy)<1e-12,"ZERO_KICKS");
    }
  }
  auto cat=torus_cross_ten::prepare(7,0.,0.,.5);double x=.2,y=.3,t=0.,vx=1.,vy=0.;
  ck(torus_cross_ten::step(cat,x,y,t,vx,vy)&&closeTorus(x,.7)&&closeTorus(y,.5)&&vx==2.&&vy==1.,"CAT_MATRIX");
  auto six=torus_cross_ten::prepare(8,0.,0.,.5);x=.2;y=.3;t=0.;vx=1.;vy=0.;bool sixOk=true;
  for(int i=0;i<6;++i)sixOk=torus_cross_ten::step(six,x,y,t,vx,vy)&&sixOk;
  ck(sixOk&&closeTorus(x,.2)&&closeTorus(y,.3)&&std::abs(vx-1.)<1e-12&&std::abs(vy)<1e-12,"SIXTH_ITERATE_IDENTITY");
  // The original shear approximation is a smooth finite Fourier sum; this
  // numerical test checks its actual coefficients, not infinite-series proof.
  auto p=torus_cross_ten::prepare(3,1.,1.,.13);double d,dp,ddp;
  torus_cross_ten::series(p.first,.173,d,dp,ddp,true);
  const double h=1e-6;double dl,sl,cl,dr,sr,cr;
  torus_cross_ten::series(p.first,.173-h,dl,sl,cl);torus_cross_ten::series(p.first,.173+h,dr,sr,cr);
  ck(std::abs((dr-dl)/(2*h)-dp)<1e-7&&std::abs((sr-sl)/(2*h)-ddp)<1e-6,"SPECTRUM_DERIVATIVES");
  out<<"TORUS_CROSS_TEN_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
} // namespace torus_cross_ten_tests
