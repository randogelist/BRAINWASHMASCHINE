#pragma once
#include "amp_core.hpp"
#include "native_control_updates.hpp"
#include "slider_circle.hpp"
#include <chrono>
#include <filesystem>
#include <limits>
#include <ostream>

// WORKFLOW[WF08]: portable parameter/view/trajectory contract checks. Native
// layout, input events and actual GPU frame presentation remain runtime checks.
namespace clown_controls_tests {
inline bool run(std::ostream& out) {
    using native_control_updates::Encoding;
    int checks=0;bool ok=true;
    const auto ck=[&](bool pass,const char* name,int mode=-1) {
        ++checks;if(!pass){ok=false;out<<"CLOWN_CONTROL_FAIL="<<name<<" MODE="<<mode<<'\n';}
    };
    for(int i=0;i<30;++i) {
        ck(frk_extra::broad_strength_lo(i)==(i<20?-2.:0.)&&
           frk_extra::broad_strength_hi(i)==(i<20?2.:.5),"LEGACY_BROAD_STRENGTH_DOMAIN",i);
        ck(std::string(frk_extra::broad_strength_name(i))==(i<20?"Map strength":"lambda scan"),
           "LEGACY_BROAD_STRENGTH_LABEL",i);
    }
    const auto path=std::filesystem::temp_directory_path()/
        ("frk_clown_controls_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".view");
    struct Cleanup {
        std::filesystem::path path;
        ~Cleanup(){std::error_code error;std::filesystem::remove(path,error);}
    } cleanup{path};
    const auto rejects=[&](const amp::State& s) {
        amp::writeView(path,s);
        try{(void)amp::readView(path);return false;}catch(const std::exception&){return true;}
    };
    try {
        for(int mode=0;mode<30;++mode) {
            const int index=30+mode;
            const auto& spec=frk_extra::broad_spec(index);
            const double lo=frk_extra::broad_strength_lo(index),hi=frk_extra::broad_strength_hi(index);
            const auto s=amp::defaults(25,309+mode);
            ck(std::isfinite(lo)&&std::isfinite(hi)&&lo<hi&&s.alpha.real()>=lo&&s.alpha.real()<=hi,
               "DEFAULT_STRENGTH_IN_DOMAIN",mode);
            ck(std::isfinite(spec.aux_lo)&&std::isfinite(spec.aux_hi)&&spec.aux_lo<=spec.aux_hi&&
               s.alpha.imag()>=spec.aux_lo&&s.alpha.imag()<=spec.aux_hi&&
               (!spec.aux_integer||s.alpha.imag()==std::round(s.alpha.imag())),"DEFAULT_AUX_IN_DOMAIN",mode);
            ck(!spec.uses_aux||(spec.aux_name&&spec.aux_name[0]),"ACTIVE_AUXILIARY_ROLE_NAMED",mode);
            ck(frk_extra::broad_strength_name(index)&&frk_extra::broad_strength_name(index)[0],
               "STRENGTH_ROLE_NAMED",mode);
            const auto strength=native_control_updates::prepare(s.alpha.real(),s.alpha.real(),lo,hi);
            const auto aux=native_control_updates::prepare(s.alpha.imag(),s.alpha.imag(),spec.aux_lo,spec.aux_hi,
                spec.aux_integer?Encoding::Integer:Encoding::Real);
            ck(strength.valid&&!strength.changed&&aux.valid&&!aux.changed,"DEFAULT_CONTROL_NOOP",mode);
            amp::writeView(path,s);
            const auto restored=amp::readView(path);
            ck(restored.family==s.family&&restored.generation==s.generation&&restored.plane==s.plane&&
               restored.c==s.c&&restored.alpha==s.alpha&&restored.iterations==s.iterations&&
               restored.cameras[s.plane].x==s.cameras[s.plane].x&&
               restored.cameras[s.plane].y==s.cameras[s.plane].y&&
               restored.cameras[s.plane].span==s.cameras[s.plane].span,"DEFAULT_VIEW_ROUNDTRIP",mode);
            auto boundary=s;boundary.alpha.real(lo);amp::writeView(path,boundary);
            ck(amp::readView(path).alpha.real()==lo,"STRENGTH_BOUNDARY_VIEW",mode);
            boundary.alpha.real(std::nextafter(lo,-std::numeric_limits<double>::infinity()));
            ck(rejects(boundary),"STRENGTH_OUTSIDE_VIEW_REJECTED",mode);
            boundary=s;boundary.alpha.imag(std::nextafter(spec.aux_hi,std::numeric_limits<double>::infinity()));
            ck(rejects(boundary),"AUX_OUTSIDE_VIEW_REJECTED",mode);
            if(spec.uses_aux&&spec.aux_integer) {
                const double direction=s.alpha.imag()<spec.aux_hi?1.:-1.;
                const auto step=native_control_updates::prepare(s.alpha.imag(),s.alpha.imag()+direction,
                    spec.aux_lo,spec.aux_hi,Encoding::Integer);
                ck(step.valid&&step.changed&&step.value==s.alpha.imag()+direction,"INTEGER_AUX_UNIT_STEP",mode);
                const auto noise=native_control_updates::prepare(step.value,step.value+.1*direction,
                    spec.aux_lo,spec.aux_hi,Encoding::Integer);
                ck(noise.valid&&!noise.changed,"INTEGER_AUDIO_CANONICAL_NOOP",mode);
                boundary=s;boundary.alpha.imag(spec.aux_lo+.5);
                ck(rejects(boundary),"FRACTIONAL_INTEGER_VIEW_REJECTED",mode);
            }
            if(spec.uses_lambda&&spec.uses_aux&&!spec.aux_integer&&spec.aux_hi>spec.aux_lo) {
                const slider_circle::Axis x{lo,hi,(lo+hi)*.5};
                const slider_circle::Axis y{spec.aux_lo,spec.aux_hi,(spec.aux_lo+spec.aux_hi)*.5};
                ck(slider_circle::fits(x,y,.1),"CONTINUOUS_PARAMETER_CIRCLE_FITS",mode);
                const std::complex<double> initial=slider_circle::initial(x,y),center=initial-.1;
                bool pathValid=true;
                for(int j=0;j<8;++j) {
                    double a=0.,b=0.;
                    const auto point=center+std::polar(.1,j*amp::pi/4.);
                    pathValid=slider_circle::map(x,y,point,a,b)&&pathValid;
                    const auto px=native_control_updates::prepare(x.value,a,x.lo,x.hi);
                    const auto py=native_control_updates::prepare(y.value,b,y.lo,y.hi);
                    pathValid=pathValid&&px.valid&&py.valid&&px.value==a&&py.value==b;
                }
                ck(pathValid,"CONTINUOUS_CIRCLE_WITHOUT_CLIPPING",mode);
            }
        }
    } catch(const std::exception& e) {
        ck(false,"UNEXPECTED_EXCEPTION");out<<"CLOWN_CONTROL_EXCEPTION="<<e.what()<<'\n';
    }
    out<<"CLOWN_CONTROL_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
    return ok;
}
}
