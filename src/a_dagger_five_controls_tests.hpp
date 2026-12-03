#pragma once
#include "amp_core.hpp"
#include "native_control_updates.hpp"
#include "slider_circle.hpp"
#include <chrono>
#include <filesystem>
#include <limits>
#include <ostream>

// WORKFLOW[WF08] Parameter, persistence and independent trajectory-frame fixtures.
// Native event dispatch and GPU presentation require their separate runtime checks.
namespace a_dagger_five_controls_tests {
inline bool sameResult(const frk_extra::Result& a,const frk_extra::Result& b) {
    return a.iterations==b.iterations&&a.basin==b.basin&&a.escaped==b.escaped&&
           a.converged==b.converged&&a.pole==b.pole&&a.cutoff==b.cutoff&&a.field==b.field&&
           a.final_z==b.final_z&&a.value==b.value&&a.trap==b.trap;
}
inline bool run(std::ostream& out) {
    using C=amp::C;
    int checks=0;bool ok=true;
    const auto ck=[&](bool pass,const char* name,int mode=-1) {
        ++checks;if(!pass){ok=false;out<<"A_DAGGER_FIVE_CONTROL_FAIL="<<name<<" MODE="<<mode<<'\n';}
    };
    const auto path=std::filesystem::temp_directory_path()/
        ("frk_a_dagger_five_controls_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".view");
    struct Cleanup {
        std::filesystem::path path;
        ~Cleanup(){std::error_code error;std::filesystem::remove(path,error);}
    } cleanup{path};
    const auto rejects=[&](const amp::State& s) {
        amp::writeView(path,s);
        try{(void)amp::readView(path);return false;}catch(const std::exception&){return true;}
    };
    // The new range must not extend CLOWNFIESTA parameter semantics accidentally.
    for(int i=30;i<60;++i) {
        ck(&frk_extra::broad_spec(i)==&clown_thirty::spec(i-30),"CLOWN_SPEC_IDENTITY_PRESERVED",i);
        ck(frk_extra::broad_strength_lo(i)==clown_thirty::parameterStrengthLo(i-30)&&
           frk_extra::broad_strength_hi(i)==clown_thirty::parameterStrengthHi(i-30),"CLOWN_DOMAIN_PRESERVED",i);
    }
    try {
        for(int mode=0;mode<a_dagger_five::count;++mode) {
            const int index=60+mode,generation=339+mode,driver=356+mode;
            const auto& spec=frk_extra::broad_spec(index);
            const auto s=amp::defaults(25,generation);
            ck(frk_extra::extra_catalogue[generation-1].driver_id==driver&&
               &spec==&a_dagger_five::specs[mode],"APPENDED_ID_AND_SPEC",mode);
            ck(spec.dual&&spec.uses_c&&spec.uses_lambda&&spec.uses_aux&&!spec.aux_integer&&
               spec.default_plane==1,"CONTROL_ROLES_AND_PLANES",mode);
            ck(frk_extra::broad_strength_lo(index)==0.&&frk_extra::broad_strength_hi(index)==.5&&
               spec.aux_lo==0.&&spec.aux_hi==.5&&
               std::string(frk_extra::broad_strength_name(index))=="lambda scan","LAMBDA_DOMAINS_AND_LABEL",mode);
            ck(s.c==C(spec.c_real,spec.c_imag)&&s.alpha==C(spec.lambda,spec.aux_default)&&
               s.alpha.real()>=0.&&s.alpha.real()<=.5&&s.alpha.imag()>=0.&&s.alpha.imag()<=.5&&
               s.plane==1,"DEFAULTS_MATCH_SPEC",mode);
            const auto noOp=native_control_updates::prepare(s.alpha.real(),s.alpha.real(),0.,.5);
            ck(noOp.valid&&!noOp.changed&&!native_control_updates::should_submit(noOp)&&
               native_control_updates::should_submit(noOp,true),"AUDIO_NOOP_AND_PRERENDER_SLOT",mode);
            ck(native_control_updates::prepare(s.alpha.real(),-1.,0.,.5).value==0.&&
               native_control_updates::prepare(s.alpha.imag(),1.,0.,.5).value==.5,"MANUAL_SCALAR_CLAMP",mode);
            ck(!native_control_updates::prepare(s.alpha.real(),std::numeric_limits<double>::quiet_NaN(),0.,.5).valid,
               "NONFINITE_MANUAL_INPUT_REJECTED",mode);
            for(int plane=0;plane<=1;++plane) {
                auto state=s;state.plane=plane;
                const auto scene=amp::scene(state);
                ck(scene.extraParams.dagger_five_prepared&&scene.extraParams.dagger_five.mode==mode,
                   "SCENE_PREPARATION",mode);
                auto direct=scene.extraParams;direct.dagger_five_prepared=false;
                ck(sameResult(frk_extra::evaluate(driver,C(.23,.11),scene.extraParams),
                              frk_extra::evaluate(driver,C(.23,.11),direct)),"PREPARED_DIRECT_PARITY",mode);
                auto stale=scene.extraParams;stale.dagger_five.mode=(mode+1)%a_dagger_five::count;
                ck(sameResult(frk_extra::evaluate(driver,C(.23,.11),stale),
                              frk_extra::evaluate(driver,C(.23,.11),direct)),"STALE_PREPARATION_FALLBACK",mode);
                amp::writeView(path,state);const auto restored=amp::readView(path);
                ck(restored.family==25&&restored.generation==generation&&restored.plane==plane&&
                   restored.c==state.c&&restored.alpha==state.alpha&&restored.iterations==state.iterations&&
                   restored.cameras[plane].x==state.cameras[plane].x&&
                   restored.cameras[plane].y==state.cameras[plane].y&&
                   restored.cameras[plane].span==state.cameras[plane].span,"BOTH_PLANES_VIEW_ROUNDTRIP",mode);
            }
            for(double lambda:{0.,.5})for(double critical:{0.,.5}) {
                auto boundary=s;boundary.alpha={lambda,critical};amp::writeView(path,boundary);
                ck(amp::readView(path).alpha==boundary.alpha,"SCALAR_DOMAIN_CORNERS_LOAD",mode);
            }
            for(bool main:{false,true})for(double outside:{-.001,.501}) {
                auto invalid=s;
                if(main)invalid.alpha.real(outside);else invalid.alpha.imag(outside);
                ck(rejects(invalid),"OUTSIDE_SCALAR_DOMAIN_REJECTED",mode);
            }
            auto modified=s;modified.c=C(.21,-.17);modified.alpha=C(.12,.38);
            for(int preset=0;preset<4;++preset) {
                auto selected=modified;amp::preset(selected,preset);
                if(preset==0)ck(selected.c==s.c&&selected.alpha==s.alpha&&selected.plane==s.plane,
                                "RESET_PRESET_RESTORES_DEFAULTS",mode);
                else ck(selected.c==modified.c&&selected.alpha==modified.alpha,
                        "NONRESET_PRESET_PRESERVES_PARAMETERS",mode);
                ck(selected.plane==(preset==1?0:1),"PRESET_PLANE_SEMANTICS",mode);
                amp::writeView(path,selected);
                ck(amp::readView(path).alpha==selected.alpha,"PRESET_VIEW_ROUNDTRIP",mode);
            }
            const slider_circle::Axis lambdaAxis{0.,.5,.25},criticalAxis{0.,.5,.25};
            ck(slider_circle::fits(lambdaAxis,criticalAxis,.1),"LAMBDA_PAIR_CIRCLE_FITS",mode);
            const C initial=slider_circle::initial(lambdaAxis,criticalAxis),center=initial-.1;
            bool pathValid=true;
            for(int j=0;j<8;++j) {
                double lambda=0.,critical=0.;
                pathValid=slider_circle::map(lambdaAxis,criticalAxis,center+std::polar(.1,j*amp::pi/4.),lambda,critical)&&pathValid;
                auto frame=s;frame.alpha={lambda,critical};
                const auto prepared=amp::scene(frame);auto direct=prepared.extraParams;direct.dagger_five_prepared=false;
                pathValid=pathValid&&lambda>=0.&&lambda<=.5&&critical>=0.&&critical<=.5&&
                    sameResult(frk_extra::evaluate(driver,C(.23,.11),prepared.extraParams),
                               frk_extra::evaluate(driver,C(.23,.11),direct));
            }
            ck(pathValid,"INDEPENDENT_CIRCLE_FRAMES_MATCH_DIRECT",mode);
            const slider_circle::Axis gx{-2.,2.,s.c.real()},gy{-2.,2.,s.c.imag()};
            ck(slider_circle::fits(gx,gy,.0625),"SELECTED_GAMMA_CIRCLE_FITS",mode);
        }
    } catch(const std::exception& error) {
        ck(false,"UNEXPECTED_EXCEPTION");out<<"A_DAGGER_FIVE_CONTROL_EXCEPTION="<<error.what()<<'\n';
    }
    out<<"A_DAGGER_FIVE_CONTROL_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
    return ok;
}
} // namespace a_dagger_five_controls_tests
