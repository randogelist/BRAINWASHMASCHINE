#pragma once
#include "audio_circle.hpp"
#include <cmath>
#include <iostream>
#include <limits>

namespace audio_circle_tests {
inline bool close_scalar(double a,double b,double tol=1e-11) {
    return std::abs(a-b)<=tol*(1.+std::abs(b));
}
inline bool close_complex(audio_circle::Complex a,audio_circle::Complex b,double tol=1e-11) {
    return close_scalar(a.real(),b.real(),tol)&&close_scalar(a.imag(),b.imag(),tol);
}
inline bool run(std::ostream& out) {
    using namespace audio_circle;
    int checks=0,errors=0;
    auto ck=[&](bool ok,const char* name){++checks;if(!ok){++errors;out<<"AUDIO_CIRCLE_TEST_FAIL="<<name<<'\n';}};
    Motion m;Config c{1.,1.,.5};const Complex initial(2.,3.);
    ck(!m.running(),"INITIAL_STOPPED");
    ck(m.start(initial,c,10.),"START");
    ck(m.running(),"RUNNING");
    ck(m.current()==initial,"NO_START_JUMP");
    ck(m.center()==Complex(1.,3.),"INITIAL_CENTER");
    ck(close_scalar(m.frequency(0.,true),.5),"LOW_AUDIO_SLOWER");
    ck(close_scalar(m.frequency(.5,true),1.),"NEUTRAL_AUDIO");
    ck(close_scalar(m.frequency(1.,true),1.5),"HIGH_AUDIO_FASTER");
    ck(close_scalar(m.frequency(-2.,true),.5)&&close_scalar(m.frequency(3.,true),1.5),"AUDIO_CLAMP");
    ck(close_scalar(m.frequency(0.,false),1.),"INACTIVE_BASE");
    ck(close_scalar(m.frequency(std::numeric_limits<double>::quiet_NaN(),true),1.),"NAN_AUDIO_BASE");
    ck(m.advance(10.,.5,true)==initial,"ZERO_ELAPSED");
    ck(close_complex(m.advance(10.25,.5,true),Complex(1.,4.)),"QUARTER_TURN");
    ck(close_complex(m.advance(10.50,.5,true),Complex(0.,3.)),"HALF_TURN");
    ck(close_complex(m.advance(10.75,.5,true),Complex(1.,2.)),"THREE_QUARTER_TURN");
    ck(close_complex(m.advance(11.,.5,true),initial),"FULL_TURN");
    ck(close_complex(m.advance(1000011.25,.5,true),Complex(1.,4.)),"LONG_ELAPSED_NOT_CAPPED");
    const Complex before=m.current();
    ck(m.configure(Config{2.,1.,.5}),"CONFIGURE_RADIUS");
    ck(m.current()==before,"RADIUS_EDIT_NO_JUMP");
    ck(close_scalar(std::abs(m.current()-m.center()),2.),"RADIUS_EDIT_CENTER");
    ck(close_complex(m.advance(1000011.5,.5,true),m.center()+std::polar(2.,audio_circle::tau/2.)),"RADIUS_EDIT_CONTINUES");
    ck(!m.configure(Config{-1.,1.,.5}),"NEGATIVE_RADIUS_REJECTED");
    ck(!m.configure(Config{1.,2.1,.5}),"FREQUENCY_LIMIT_REJECTED");
    ck(!m.configure(Config{1.,1.,1.1}),"DEPTH_LIMIT_REJECTED");
    ck(!m.configure(Config{1.,std::numeric_limits<double>::infinity(),.5}),"NONFINITE_CONFIG_REJECTED");
    ck(!m.start(Complex(std::numeric_limits<double>::infinity(),0.),c,0.),"NONFINITE_C_REJECTED");
    const Complex prior=m.current();
    ck(m.advance(std::numeric_limits<double>::quiet_NaN(),1.,true)==prior,"NONFINITE_TIME_IGNORED");
    ck(m.advance(1000011.4,1.,true)==prior,"BACKWARD_CLOCK_IGNORED");
    ck(m.configure(Config{2.,1.,1.}),"FULL_DEPTH");
    ck(close_scalar(m.frequency(0.,true),0.),"ZERO_SPEED_ALLOWED");
    ck(m.advance(1000012.4,0.,true)==prior,"ZERO_SPEED_HOLDS_POSITION");
    ck(close_complex(m.advance(1000012.65,1.,true),m.center()+std::polar(2.,audio_circle::tau)),"HIGH_LEVEL_DOUBLE_SPEED");
    const Complex paused=m.current();m.syncClock(2000012.65);
    ck(m.current()==paused,"SYNC_CLOCK_NO_JUMP");
    ck(close_complex(m.advance(2000012.90,1.,true),m.center()+std::polar(2.,audio_circle::tau/2.)),"SYNC_CLOCK_RESUME");
    ck(m.configure(Config{0.,1.,.5}),"ZERO_RADIUS_ALLOWED");
    const Complex fixed=m.current();m.advance(2000013.2,1.,true);
    ck(close_complex(m.current(),fixed),"ZERO_RADIUS_FIXED");
    m.stop();ck(!m.running(),"STOPPED");
    ck(m.advance(1000020.,1.,true)==m.current(),"STOP_HOLDS_POSITION");
    out<<"AUDIO_CIRCLE_TEST="<<(errors?"FAIL":"PASS")<<" CHECKS="<<checks<<'\n';
    return errors==0;
}
}
