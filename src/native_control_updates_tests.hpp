#pragma once
#include "native_control_updates.hpp"
#include <limits>
#include <ostream>

// WORKFLOW[WF08]: exercise the canonicalization and materialization policy used
// by the native setter; expectations include independent domain/transform facts.
namespace native_control_updates_tests {
inline bool run(std::ostream& out) {
    using namespace native_control_updates;
    int checks=0;bool ok=true;
    const auto ck=[&](bool pass,const char* name) {
        ++checks;if(!pass){ok=false;out<<"NATIVE_CONTROL_UPDATE_FAIL="<<name<<'\n';}
    };
    const auto close=[](double a,double b){return std::abs(a-b)<=1e-12*(1.+std::abs(b));};
    auto u=prepare(1.,-20.,.25,2.);
    ck(u.valid&&u.changed&&u.value==.25,"EXPOSURE_LOWER_BOUND");
    u=prepare(2.,20.,.25,2.);
    ck(u.valid&&!u.changed&&!should_submit(u)&&u.value==2.,"EXPOSURE_BOUND_NOOP");
    u=prepare(1.,std::nextafter(1.,2.),.25,2.);
    ck(u.valid&&u.changed,"EXACT_CHANGE_NOT_EPSILON_FILTERED");
    u=prepare(0.,-0.,-2.,2.);
    ck(u.valid&&u.changed&&std::signbit(u.value),"SIGNED_ZERO_CHANGE");
    u=prepare(-0.,-0.,-2.,2.);
    ck(u.valid&&!u.changed&&std::signbit(u.value),"SIGNED_ZERO_NOOP");
    ck(prepare(-0.,0.,-2.,2.).changed,"SIGNED_ZERO_REVERSE_CHANGE");
    for(double invalid:{std::numeric_limits<double>::quiet_NaN(),
                        std::numeric_limits<double>::infinity(),-std::numeric_limits<double>::infinity()}) {
        u=prepare(1.,invalid,.25,2.);
        ck(!u.valid&&!u.changed&&u.value==1.&&!should_submit(u,true),"NONFINITE_REJECTED");
    }
    ck(!prepare(1.,1.,2.,.25).valid,"REVERSED_RANGE_REJECTED");
    for(int g:{126,127}) {
        double order=4.;
        const double step=feff_wheel_step(g,3,.01);
        u=prepare(order,order+step,2.,12.,Encoding::Integer);
        ck(step==1.&&u.valid&&u.changed&&u.value==5.,"INTEGER_WHEEL_INCREMENT");
        u=prepare(u.value,u.value-step,2.,12.,Encoding::Integer);
        ck(u.changed&&u.value==order,"INTEGER_WHEEL_DECREMENT");
    }
    ck(feff_wheel_step(125,3,.01)==.01&&feff_wheel_step(126,4,.01)==.01,"OTHER_WHEEL_STEPS_PRESERVED");
    ck(!prepare(2.,1.,2.,12.,Encoding::Integer).changed&&
       !prepare(12.,13.,2.,12.,Encoding::Integer).changed,"INTEGER_BOUND_NOOPS");
    ck(prepare(4.,4.49,2.,12.,Encoding::Integer).value==4.&&
       prepare(4.,4.5,2.,12.,Encoding::Integer).value==5.,"INTEGER_HALF_BOUNDARY");
    ck(prepare(-2.,-2.5,-8.,8.,Encoding::Integer).value==-3.,"INTEGER_NEGATIVE_TIE");
    ck(prepare(32.,39.999,32.,1024.,Encoding::Iterations16).value==32.&&
       prepare(32.,40.,32.,1024.,Encoding::Iterations16).value==48.,"ITERATION_HALF_BOUNDARY");
    u=prepare(48.,48.2,32.,1024.,Encoding::Iterations16);
    ck(u.valid&&!u.changed&&!should_submit(u),"QUANTIZED_AUDIO_NOOP");
    ck(should_submit(u,true),"PRERENDER_BASE_SLOT_MATERIALIZED");
    ck(prepare(32.,-1e300,32.,1024.,Encoding::Iterations16).value==32.&&
       prepare(32.,1e300,32.,1024.,Encoding::Iterations16).value==1024.,"ITERATION_EXTREME_INPUT_CLAMP");
    for(const auto encoding:{Encoding::GaugeAmplitude2,Encoding::GaugeAmplitude3}) {
        const double scale=encoding==Encoding::GaugeAmplitude2?2.:3.;
        for(double amplitude:{.1,1.2,4.}) {
            u=prepare(0.,amplitude,.1,4.,encoding);
            ck(u.valid&&close(scale*std::exp(u.value),amplitude),"GAUGE_PHYSICAL_AMPLITUDE");
            ck(!prepare(u.value,amplitude,.1,4.,encoding).changed,"GAUGE_STORAGE_NOOP");
        }
        u=prepare(-0.,scale,.1,4.,encoding);
        ck(u.valid&&u.changed&&!std::signbit(u.value),"GAUGE_CANONICAL_SIGNED_ZERO");
        ck(!prepare(0.,-1.,-2.,4.,encoding).valid,"GAUGE_INVALID_LOG_REJECTED");
    }
    const double cutoffMax=64.*std::exp2(8.*(.49-.25));
    ck(prepare(.25,16.,16.,cutoffMax,Encoding::A48Cutoff).value==0.,"CUTOFF_LOWER_ENDPOINT");
    ck(prepare(0.,64.,16.,cutoffMax,Encoding::A48Cutoff).value==.25,"CUTOFF_NEUTRAL_ENDPOINT");
    ck(close(prepare(0.,cutoffMax,16.,cutoffMax,Encoding::A48Cutoff).value,.49),"CUTOFF_UPPER_ENDPOINT");
    u=prepare(0.,128.,16.,cutoffMax,Encoding::A48Cutoff);
    ck(u.valid&&u.value==.375&&64.*std::exp2(8.*(u.value-.25))==128.,"CUTOFF_OCTAVE_TRANSFORM");
    ck(!prepare(u.value,128.,16.,cutoffMax,Encoding::A48Cutoff).changed,"CUTOFF_STORAGE_NOOP");
    out<<"NATIVE_CONTROL_UPDATE_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
    return ok;
}
}
