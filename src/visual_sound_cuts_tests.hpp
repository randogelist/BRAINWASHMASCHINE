#pragma once
#include "visual_sound_cuts.hpp"
#include <array>
#include <cmath>
#include <ostream>
namespace visual_sound_cuts_tests {
inline bool run(std::ostream& out) {
    using namespace visual_sonification;
    bool ok=true;
    const auto check=[&](bool condition,const char* label) {
        out<<"VISUAL_SOUND_CUTS_TEST="<<label<<" RESULT="
           <<(condition?"PASS":"FAIL")<<'\n';
        ok=ok && condition;
    };
    const CutSettings zero{},gate{1.,0.,0.,0.},snap{0.,1.,0.,0.},
        bits{0.,0.,1.,0.},hold{0.,0.,0.,1.},all{1.,1.,1.,1.};
    const auto bound=cutSettings({{-1.f,3.f,.5f,2.f}});
    check(bound.gate==0.&&bound.snap==1.&&bound.bits==.5&&bound.hold==1.,
          "SLIDER_INPUT_BOUNDS");
    StereoCuts identity;
    bool equal=true;
    for(int i=0;i<9000;++i){
        const double x=.23*std::sin(.051*i),y=.13*std::cos(.028*i);
        const auto sample=identity.process(x,y,zero);
        equal=equal&&sample[0]==x&&sample[1]==y;
    }
    check(equal,"ALL_ZERO_STRICT_IDENTITY");
    check(identity.process(2.,-2.,zero)==std::array<double,2>{2.,-2.},
          "ZERO_BYPASS_RETAINS_LEGACY_GAIN_CLIP_ORDER");
    StereoCuts silence;
    bool muted=true;
    for(int i=0;i<12000;++i){
        const auto sample=silence.process(0.,0.,all);
        muted=muted&&sample[0]==0.&&sample[1]==0.;
    }
    check(muted,"ALL_MAXIMUM_WITHOUT_SOURCE_IS_SILENT");
    StereoCuts gates,baseline;
    double mutedTail=0.,baselineTail=0.,leading=0.;
    for(int i=0;i<24000;++i){
        const double tone=.17*std::sin(6.2831853071795864769*310*i/48000.)*
                          std::exp(-double(i)/6000.);
        const auto cut=gates.process(tone,tone,gate);
        const auto raw=baseline.process(tone,tone,zero);
        if(i>=18000){mutedTail+=std::fabs(cut[0]);baselineTail+=std::fabs(raw[0]);}
        if(i>1500&&i<3500)leading+=std::fabs(cut[0]);
    }
    check(leading>20.,"GATE_RETAINS_LOUD_ONSET");
    check(mutedTail<baselineTail*.15,"GATE_SHARPENS_TAIL_SILENCE");
    StereoCuts accent;
    double accentDiff=0.,accentEnergy=0.;
    for(int i=0;i<12000;++i){
        const double x=.11*std::sin(6.2831853071795864769*4000*i/48000.);
        const auto sample=accent.process(x,0.,snap);
        if(i>3000){accentDiff+=std::fabs(sample[0]-x);accentEnergy+=std::fabs(sample[0]);}
        if(i==11999)check(sample[1]==0.,"SNAP_STEREO_CHANNEL_ISOLATION");
    }
    check(accentDiff>80. && accentEnergy>200.,"SNAP_SHARPENS_TRANSIENT_BAND");
    StereoCuts crushed;
    double crushDiff=0.;
    bool bounded=true;
    for(int i=0;i<10000;++i){
        const double x=.14*std::sin(6.2831853071795864769*501*i/48000.);
        const auto sample=crushed.process(x,-x,bits);
        if(i>2500)crushDiff+=std::fabs(sample[0]-x);
        bounded=bounded && sample[0]==-sample[1] &&
            std::fabs(sample[0])<=1. && std::fabs(sample[1])<=1.;
    }
    check(crushDiff>25.,"BIT_DEPTH_AUDIBLY_QUANTIZES");
    check(bounded,"BIT_DEPTH_STEREO_SYMMETRY_AND_RANGE");
    StereoCuts held;
    unsigned still=0,monoLeak=0;
    double old=0.;
    for(int i=0;i<12000;++i){
        const double x=.00007*i;
        const auto sample=held.process(x,0.,hold);
        if(i>5000 && std::fabs(sample[0]-old)<.00001)++still;
        if(sample[1]!=0.)++monoLeak;
        old=sample[0];
    }
    check(still>4000,"SAMPLE_HOLD_CREATES_DISCRETE_LOCAL_EDGES");
    check(monoLeak==0,"SAMPLE_HOLD_NO_CROSS_CHANNEL_LEAKAGE");
    StereoCuts extreme;
    bool finite=true;
    for(int i=0;i<48000;++i){
        const auto sample=extreme.process(i%2?4.:-4.,i%3?3.:-3.,all);
        finite=finite && std::isfinite(sample[0]) && std::isfinite(sample[1])&&
           std::fabs(sample[0])<=1.&&std::fabs(sample[1])<=1.;
    }
    check(finite,"FULL_CUTS_FINITE_BOUNDED_PCM");
    extreme.reset();
    bool resetClean=true;
    for(int i=0;i<4800;++i){
        const double x=.06*std::sin(.12*i);
        const auto sample=extreme.process(x,-x,zero);
        resetClean=resetClean&&sample[0]==x&&sample[1]==-x;
    }
    check(resetClean,"RESET_RESTORES_BIT_EXACT_NEUTRAL");
    // Every mono transient remains on its original channel.
    StereoCuts allLeft;
    bool isolated=true;
    for(int i=0;i<48000;++i){
        const double x=.15*std::sin(6.2831853071795864769*230*i/48000.);
        const auto sample=allLeft.process(x,0.,all);
        isolated=isolated && sample[1]==0.;
    }
    check(isolated,"ALL_CUTS_NO_STEREO_CROSSTALK");
    return ok;
}
}
