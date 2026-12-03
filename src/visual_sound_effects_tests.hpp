#pragma once
#include "visual_sound_effects.hpp"
#include <cmath>
#include <ostream>
namespace visual_sound_effects_tests {
inline bool run(std::ostream& out) {
    using namespace visual_sonification;
    bool ok=true;
    const auto check=[&](bool b,const char* s) {
        out<<"VISUAL_SOUND_EFFECTS_TEST="<<s<<" RESULT="<<(b?"PASS":"FAIL")<<'\n';
        ok=ok&&b;
    };
    const auto neutral=effectsSettings({{0.f,0.f,0.f,0.f}});
    const auto full=effectsSettings({{1.f,1.f,1.f,1.f}});
    check(neutral.echo==0.&&neutral.chorus==0.&&neutral.drive==0.&&neutral.pulse==0.,
          "ZERO_DEFAULTS_EXACT");
    check(full.echo==1.&&full.chorus==1.&&full.drive==1.&&full.pulse==1.,
          "MAXIMUM_SETTINGS");
    const auto limits=effectsSettings({{-1.f,5.f,2.f,-2.f}});
    check(limits.echo==0.&&limits.chorus==1.&&limits.drive==1.&&limits.pulse==0.,
          "INPUT_CLAMP");
    StereoEffects original;
    bool identity=true;
    for(int i=0;i<18000;++i){
        const double x=.37*std::sin(.01*i),y=.13*std::cos(.017*i);
        const auto t=original.process(x,y,neutral);
        identity=identity && t[0]==x && t[1]==y;
    }
    check(identity,"ALL_EFFECTS_ZERO_BIT_EXACT_IDENTITY");
    check(original.process(2.,-2.,neutral)==std::array<double,2>{2.,-2.},
          "MASTER_GAIN_AND_CLIP_ORDER_UNCHANGED");
    StereoEffects silence;
    bool silent=true;
    for(int i=0;i<24000;++i){
        const auto t=silence.process(0.,0.,full);
        silent=silent && t[0]==0. && t[1]==0.;
    }
    check(silent,"NO_SOURCE_NO_SOUND_WITH_ALL_FX");
    // 240-ms ping-pong delay: first bounce L, second bounce R.
    StereoEffects echo;
    const EffectsSettings echoOnly{1.,0.,0.,0.};
    double first=0.,second=0.,premature=0.;
    for(int i=0;i<3*11520;++i){
        const auto t=echo.process(i==0?.4:0.,0.,echoOnly);
        if(i==11520)first=t[0];
        if(i==23040)second=t[1];
        if(i>32 && i<11500)premature=std::max(premature,std::fabs(t[0])+std::fabs(t[1]));
    }
    check(first>.14 && second>.04,"ECHO_PING_PONG_TWO_REPEATS");
    check(premature==0.,"ECHO_NO_EARLY_PRE_ECHO");
    StereoEffects chorus;
    const EffectsSettings chorusOnly{0.,1.,0.,0.};
    double stereoDifference=0.,chorusDifference=0.;
    for(int i=0;i<4800;++i){
        const double x=.20*std::sin(6.2831853071795864769*330*i/48000.);
        const auto y=chorus.process(x,x,chorusOnly);
        if(i>1600){
            stereoDifference=std::max(stereoDifference,std::fabs(y[0]-y[1]));
            chorusDifference=std::max(chorusDifference,std::fabs(y[0]-x));
        }
    }
    check(stereoDifference>.003 && chorusDifference>.01,"CHORUS_MODULATED_STEREO");
    StereoEffects drive;
    const EffectsSettings driveOnly{0.,0.,1.,0.};
    std::array<double,2> driven{};
    for(int i=0;i<4800;++i)driven=drive.process(.13,-.13,driveOnly);
    check(driven[0]>.14 && driven[0]<1. && driven[1]==-driven[0],
          "DRIVE_BOUNDED_NONLINEAR_GAIN");
    StereoEffects rhythm;
    const EffectsSettings pulseOnly{0.,0.,0.,1.};
    double minPulse=1.,maxPulse=0.;
    for(int i=0;i<48000;++i){
        const auto v=rhythm.process(.4,.4,pulseOnly)[0];
        if(i>6000){minPulse=std::min(minPulse,v);maxPulse=std::max(maxPulse,v);}
    }
    check(minPulse<.19&&maxPulse>.35,"PULSE_AUDIBLE_RHYTHMIC_RANGE");
    StereoEffects fx;
    bool finite=true;
    for(int i=0;i<48000;++i){
        const auto v=fx.process(i%2?4.:-4.,i%3?3.:-3.,full);
        finite=finite&&std::isfinite(v[0])&&std::isfinite(v[1])&&
            std::fabs(v[0])<=1.&&std::fabs(v[1])<=1.;
    }
    check(finite,"EXTREME_FULL_FX_BOUNDED_STEREO_PCM");
    fx.reset();
    bool clear=true;
    for(int i=0;i<20000;++i){
        const auto v=fx.process(0.,0.,full);
        clear=clear && v[0]==0.&&v[1]==0.;
    }
    check(clear,"RESET_CLEARS_ECHO_AND_CHORUS_HISTORY");
    StereoEffects toggled;
    double maxStep=0.;
    double last=0.;
    for(int i=0;i<24000;++i){
        const EffectsSettings requested=i<5000?neutral:(i<13000?full:neutral);
        // Smooth sine input: a zero-crossing cannot create a parameter click.
        const double input=.10*std::sin(6.2831853071795864769*330*i/48000.);
        const auto v=toggled.process(input,input,requested);
        maxStep=std::max(maxStep,std::fabs(v[0]-last));
        last=v[0];
    }
    check(maxStep<.035,"LIVE_SLIDER_CHANGES_SMOOTH_NO_HARD_CLICK");
    return ok;
}
} // namespace visual_sound_effects_tests
