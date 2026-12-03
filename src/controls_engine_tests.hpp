#pragma once
// Behavioral tests for the optional display and gauge controls.
#include "amp_core.hpp"
#include <cmath>
#include <complex>
#include <ostream>
namespace controls_engine_tests {
using C=std::complex<double>;
inline bool close(double x,double y,double tol=1e-10){return std::abs(x-y)<=tol*(1.+std::abs(y));}
inline bool same(const amp::Color& a,const amp::Color& b){return a==b;}
inline bool run(std::ostream& log){
 int checks=0;bool ok=true;
 auto ck=[&](bool condition,const char* name){++checks;if(!condition){ok=false;log<<"CONTROLS_TEST_FAIL="<<name<<'\n';}};
 double a=0.,b=0.,li=0.,ph=0.;
 ck(gauge_new::branch_amplitudes(C(0.,0.),a,b)&&a==2.&&b==3.,"LEGACY_AMPLITUDES");
 const C encoded(std::log(1.2/2.),std::log(2.1/3.));
 ck(gauge_new::branch_amplitudes(encoded,a,b)&&close(a,1.2)&&close(b,2.1),"LOG_AMPLITUDES");
 const C point(.37,-.42), offsets(.4,-.25);
 const C factor=1.+a*std::polar(1.,point.real()+offsets.real())+b*std::polar(1.,point.imag()+offsets.imag());
 ck(gauge_new::optical(point,1,li,ph,a,b,offsets)&&close(std::exp(li),std::norm(factor)/(1.+a*a+b*b))&&close(ph,std::arg(factor)),"ADJUSTED_FIRST_FACTOR");
 const C modes[]={C(0.,0.),C(.4,-.3),C(-.7,.6)};
 for(C shift:modes){double sum=0.;bool valid=true;const int n=2,grid=8;
  for(int x=0;x<grid;++x)for(int y=0;y<grid;++y){double l,p;const C z(2.*gauge_new::pi*x/grid,2.*gauge_new::pi*y/grid);
   if(gauge_new::optical(z,n,l,p,a,b,shift))sum+=std::exp(l);else valid=false;}
  ck(valid&&close(sum/(grid*grid),1.,1e-10),"PHASE_WEIGHT_TORUS_MEAN");
 }
 double weights=0.;const int n=4;
 for(uint32_t x=0;x<(1u<<n);++x)for(uint32_t y=0;y<(1u<<n);++y)
  weights+=gauge_new::address_weight(x,y,n,a,b);
 ck(close(weights,1.,1e-10),"VARIABLE_ADDRESS_MASS");
 ck(close(gauge_new::address_weight(1,0,1,a,b),a*a/(1.+a*a+b*b)),"VARIABLE_FIRST_BRANCH_WEIGHT");
 const C address(.875,gauge_new::sqrt3*.125);
 const auto weighted=gauge_new::evaluate(5,address,encoded,0.,1.,64,64.,true,offsets);
 const auto weighted_zero_phase=gauge_new::evaluate(5,address,encoded,0.,1.,64,64.,true,C(0.,0.));
 const auto weighted_default=gauge_new::evaluate(5,address,C(0.,0.),0.,1.,64,64.,true);
 ck(close(weighted.trap,a*a/(1.+a*a+b*b))&&close(weighted_default.trap,4./14.)&&
    !close(weighted.trap,weighted_default.trap),"WEIGHTED_RENDER_USES_AMPLITUDES");
 ck(weighted.trap==weighted_zero_phase.trap&&weighted.value==weighted_zero_phase.value,"WEIGHTED_PHASE_INDEPENDENT");
 const auto normalized1=gauge_new::evaluate(0,point,encoded,-2.,4.,64,64.,true,offsets);
 const auto normalized2=gauge_new::evaluate(0,point,encoded,2.,4.,64,64.,true,offsets);
 ck(normalized1.field&&normalized2.field&&normalized1.value==normalized2.value&&normalized1.trap==normalized2.trap,"NORMALIZED_GAUGE_INVARIANT");
 const auto raw1=gauge_new::evaluate(1,point,encoded,0.,4.,64,64.,true,offsets);
 const auto raw2=gauge_new::evaluate(1,point,encoded,2.,4.,64,64.,true,offsets);
 ck(raw1.field&&raw2.field&&close(raw2.trap,100.*raw1.trap),"VARIABLE_RAW_GAUGE_SCALING");
 const auto phase0=gauge_new::evaluate(2,point,encoded,0.,4.,64,64.,true,C(0.,0.));
 const auto phase1=gauge_new::evaluate(2,point,encoded,0.,4.,64,64.,true,offsets);
 ck(phase0.field&&phase1.field&&std::abs(phase0.value-phase1.value)>1e-5,"PHASE_OFFSETS_CHANGE_FIELD");
 const auto fixed0=gauge_new::evaluate(6,C(.3,.7),C(0.,0.),0.,4.,64,64.,true,C(0.,0.));
 const auto fixed1=gauge_new::evaluate(6,C(.3,.7),encoded,0.,4.,64,64.,true,offsets);
 ck(fixed0.field==fixed1.field&&fixed0.value==fixed1.value&&fixed0.trap==fixed1.trap,"CANONICAL_IFS_UNCHANGED");
 frk_extra::Params qp;qp.auxiliary=1.;qp.julia_c=encoded;qp.gauge_phase=offsets;
 const auto legacy=frk_extra::evaluate(238,point,qp);qp.gauge_controls=true;
 const auto interactive=frk_extra::evaluate(238,point,qp);
 ck(legacy.field&&interactive.field&&std::abs(legacy.trap-interactive.trap)>1e-5,"EXPLICIT_GAUGE_ADAPTER");
 for(int generation:{221,222,223,226}){
  auto s=amp::defaults(25,generation);s.c=encoded;s.seed=offsets;s.alpha.real(.7);
  for(int p=0;p<4;++p){auto v=s;amp::preset(v,p);
   ck(v.c==encoded&&v.seed==offsets&&v.alpha.real()==.7,"GAUGE_PRESET_PRESERVES_PARAMETERS");}
 }
 for(int p=0;p<4;++p){auto s=amp::defaults(25,173);s.spectralD=.43;amp::preset(s,p);ck(s.spectralD==.43,"A48_PRESET_PRESERVES_CUTOFF");}
 ck(amp::a48_cutoff(.25)==64.&&close(amp::a48_cutoff(0.),16.)&&amp::a48_cutoff(.49)>240.,"A48_CUTOFF_RANGE");
 ck(!frk_extra::a48_uses_cutoff(11)&&!frk_extra::a48_uses_cutoff(43)&&!frk_extra::a48_uses_cutoff(45)&&frk_extra::a48_uses_cutoff(0),"HARD_LIMIT_CONTROL_HIDDEN");
 const amp::Color basic={.2,.5,.8};ck(same(amp::extraColorAdjust(basic,0.,1.),basic),"COLOR_DEFAULT_EXACT");
 ck(!same(amp::extraColorAdjust(basic,.2,1.),basic)&&!same(amp::extraColorAdjust(basic,0.,2.),basic),"COLOR_CONTROLS_EFFECTIVE");
 {auto s=amp::defaults(25,1);auto baseline=amp::renderColor(point,amp::scene(s));s.hue=.3;s.bands=2.;
  ck(same(baseline,amp::renderColor(point,amp::scene(s))),"LEGACY_GPU_MODES_UNCHANGED");}
 {auto s=amp::defaults(25,221);s.alpha.imag(1.);const C zero(0.,gauge_new::pi);
  const auto baseline=amp::renderColor(zero,amp::scene(s));s.hue=.3;s.bands=2.;
  ck(same(baseline,amp::renderColor(zero,amp::scene(s))),"CUTOFF_COLOR_UNCHANGED");}
 {auto s=amp::defaults(25,173);s.spectralD=0.;const auto low=amp::renderColor(C(20.,0.),amp::scene(s));
  s.spectralD=.49;const auto high=amp::renderColor(C(20.,0.),amp::scene(s));
  ck(!same(low,high),"CUTOFF_SLIDER_CHANGES_CLASSIFICATION");}
 // Cached scene inputs must agree with independently assembled per-pixel
 // inputs, including invalid gauge branches and non-default A48 cutoffs.
 for(int generation:{173,184,220,221,222,223,224,225,226,227,228})for(int variant=0;variant<2;++variant){
  auto s=amp::defaults(25,generation);s.c=variant ? C(60.,0.) : encoded;
  s.seed=offsets;s.alpha={.4,4.};s.spectralD=.43;s.iterations=20;
  const auto scene=amp::scene(s);
  frk_extra::Params direct;direct.lambda=s.alpha.real();direct.auxiliary=s.alpha.imag();
  direct.julia_c=s.c;direct.julia=(s.plane==1);direct.iterations=s.iterations;
  direct.gauge_phase=s.seed;direct.gauge_controls=generation>=221;
  if(generation<=220)direct.bailout=amp::a48_cutoff(s.spectralD);
  const auto cached=frk_extra::evaluate(generation+17,point,scene.extraParams);
  const auto original=frk_extra::evaluate(generation+17,point,direct);
  ck(cached.field==original.field&&cached.cutoff==original.cutoff&&cached.pole==original.pole&&
     cached.value==original.value&&cached.trap==original.trap&&cached.final_z==original.final_z,
     "PREPARED_SCENE_EVALUATION_PARITY");
 }
 log<<"CONTROLS_ENGINE_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
}
