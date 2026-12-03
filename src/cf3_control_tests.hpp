#pragma once
// WORKFLOW[WF08]: adapters, views and continuous trajectories for new modes.
#include "amp_core.hpp"
#include "native_control_updates.hpp"
#include "slider_circle.hpp"
#include <chrono>
#include <filesystem>
#include <limits>
#include <ostream>
namespace cf3_control_tests {
inline bool same(const frk_extra::Result& a,const frk_extra::Result& b){
 return a.iterations==b.iterations&&a.basin==b.basin&&a.escaped==b.escaped&&a.converged==b.converged&&a.pole==b.pole&&a.cutoff==b.cutoff&&a.field==b.field&&a.final_z==b.final_z&&a.value==b.value&&a.trap==b.trap;
}
inline bool run(std::ostream& out){
 using C=amp::C;int checks=0;bool all=true;
 auto ck=[&](bool x,const char* name,int i){++checks;if(!x){all=false;out<<"CF3_CONTROL_FAIL="<<name<<" MODE="<<i<<'\n';}};
 const auto path=std::filesystem::temp_directory_path()/("frk_cf3_controls_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".view");
 struct Cleanup {std::filesystem::path p;~Cleanup(){std::error_code e;std::filesystem::remove(p,e);}} cleanup{path};
 try {
  for(int i=30;i<60;++i){
   ck(&frk_extra::broad_spec(i)==&clown_thirty::spec(i-30),"LEGACY_CF_SPEC",i);
   ck(frk_extra::broad_strength_lo(i)==clown_thirty::parameterStrengthLo(i-30)&&frk_extra::broad_strength_hi(i)==clown_thirty::parameterStrengthHi(i-30),"LEGACY_CF_DOMAIN",i);
  }
  for(int i=60;i<65;++i){
   ck(&frk_extra::broad_spec(i)==&a_dagger_five::specs[i-60],"LEGACY_DAGGER_SPEC",i);
   ck(frk_extra::broad_strength_lo(i)==0.&&frk_extra::broad_strength_hi(i)==.5,"LEGACY_DAGGER_DOMAIN",i);
  }
  for(int i=65;i<95;++i){
   ck(&frk_extra::broad_spec(i)==&cf2_thirty::spec(i-65),"LEGACY_CF2_SPEC",i);
   ck(frk_extra::broad_strength_lo(i)==-2.&&frk_extra::broad_strength_hi(i)==2.,"LEGACY_CF2_DOMAIN",i);
  }
  for(int mode=0;mode<50;++mode){
   const auto& spec=cf3_fifty::spec(mode);const int generation=374+mode,driver=391+mode;
   const auto state=amp::defaults(25,generation);
   ck(&spec==&frk_extra::broad_spec(mode+95)&&frk_extra::extra_catalogue[generation-1].driver_id==driver,"REGISTRY_ID",mode);
   ck((spec.default_plane==0||spec.default_plane==1)&&state.plane==spec.default_plane&&state.c==C(spec.c_real,spec.c_imag)&&state.alpha==C(spec.lambda,spec.aux_default),"DEFAULT_SPEC",mode);
   ck((spec.default_plane==0||spec.default_plane==1)&&(!spec.dual?spec.default_plane==1:true),"PARAMETER_ROLES",mode);
   ck(spec.aux_lo<=spec.aux_default&&spec.aux_default<=spec.aux_hi&&(!spec.uses_aux||(spec.aux_name&&spec.aux_name[0])),"AUXILIARY_DOMAIN",mode);
   ck(frk_extra::broad_strength_lo(mode+95)==-2.&&frk_extra::broad_strength_hi(mode+95)==2.,"STRENGTH_DOMAIN",mode);
   const auto noOp=native_control_updates::prepare(state.alpha.real(),state.alpha.real(),-2.,2.);
   ck(noOp.valid&&!noOp.changed&&!native_control_updates::should_submit(noOp)&&native_control_updates::should_submit(noOp,true),"AUDIO_NOOP_AND_PRERENDER",mode);
   for(int plane=spec.dual?0:1;plane<=1;++plane){
    auto s=state;s.plane=plane;const auto scene=amp::scene(s);
    ck(scene.extraParams.cf3_prepared&&scene.extraParams.cf3.mode==mode,"PREPARED",mode);
    auto direct=scene.extraParams;direct.cf3_prepared=false;
    ck(same(frk_extra::evaluate(driver,C(.23,.11),scene.extraParams),frk_extra::evaluate(driver,C(.23,.11),direct)),"PREPARED_DIRECT",mode);
    auto stale=scene.extraParams;stale.cf3.mode=(mode+1)%50;
    ck(same(frk_extra::evaluate(driver,C(.23,.11),stale),frk_extra::evaluate(driver,C(.23,.11),direct)),"STALE_PREPARED_FALLBACK",mode);
    amp::writeView(path,s);const auto back=amp::readView(path);
    ck(back.family==25&&back.generation==generation&&back.plane==plane&&back.c==s.c&&back.alpha==s.alpha&&back.iterations==s.iterations,"VIEW_ROUNDTRIP",mode);
   }
   for(double bad:{-2.001,2.001}){
    auto s=state;s.alpha.real(bad);amp::writeView(path,s);bool rejected=false;try{(void)amp::readView(path);}catch(const std::exception&){rejected=true;}
    ck(rejected,"STRENGTH_OUTSIDE_REJECTED",mode);
   }
   for(int preset=0;preset<4;++preset){
    auto s=state;amp::preset(s,preset);
    ck(s.generation==generation&&s.plane==(preset==1&&spec.dual?1-spec.default_plane:spec.default_plane),"PRESET_PLANE",mode);
    amp::writeView(path,s);ck(amp::readView(path).generation==generation,"PRESET_VIEW",mode);
   }
   if(spec.uses_aux&&!spec.aux_integer&&spec.aux_hi>spec.aux_lo){
    slider_circle::Axis x{-2.,2.,0.},y{spec.aux_lo,spec.aux_hi,(spec.aux_lo+spec.aux_hi)*.5};
    double rad=std::min(.1,(spec.aux_hi-spec.aux_lo)/4.);ck(slider_circle::fits(x,y,rad),"CIRCLE_FITS",mode);
    const C initial=slider_circle::initial(x,y),center=initial-rad;bool valid=true;
    for(int j=0;j<8;++j){double a=0,b=0;valid=slider_circle::map(x,y,center+std::polar(rad,j*amp::pi/4.),a,b)&&valid;
      auto frame=state;frame.alpha=C(a,b);const auto scene=amp::scene(frame);auto direct=scene.extraParams;direct.cf3_prepared=false;
      valid=valid&&same(frk_extra::evaluate(driver,C(.23,.11),scene.extraParams),frk_extra::evaluate(driver,C(.23,.11),direct));}
    ck(valid,"CIRCLE_FRAME_PREPARATION",mode);
   }
  }
 } catch(const std::exception& e){all=false;out<<"CF3_CONTROL_EXCEPTION="<<e.what()<<'\n';}
 out<<"CF3_CONTROL_TEST="<<(all?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return all;
}
}
