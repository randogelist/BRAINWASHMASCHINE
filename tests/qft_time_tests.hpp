#pragma once
#include "../src/amp_core.hpp"
#include "../src/qft_prerender.hpp"
#include <chrono>
#include <filesystem>
#include <sstream>

namespace qft {
inline bool runTimeTests(std::ostream& out){
    bool pass=true;int count=0;
    auto check=[&](bool ok,const char* label){++count;if(!ok){pass=false;out<<"QFT_TIME_FAIL="<<label<<'\n';}};
    auto timeComplexNear=[](C a,C b,double e=2e-12){return std::abs(a-b)<=e*(1+std::abs(a)+std::abs(b));};
    PhaseSettings s;s.timeEnabled=true;s.dt=.2;s.iterations=8;s.epsilon=.17;s.q=.63;
    s.anchor={.12,-.07};s.rho=.87;s.memoryTime=1.3;s.escapeRadius=100;
    const C seed{.37,.21};
    for(int mode:{0,1}){
        s.time=0;const auto initial=portrait(seed,mode,s,true);
        check(initial.z==seed&&initial.m==seed-s.anchor&&initial.escaped==-1&&initial.logSensitivity==0,"t0_identity");
        for(bool continuous:{false,true}){
            s.continuousMemory=continuous;
            for(double t:{s.dt,2.5*s.dt,4*s.dt}){
                s.time=t;s.matchedStep=false;
                // Independent composition uses explicit prescribed durations,
                // not phaseTimePlan or the time-portrait implementation.
                const int whole=t==s.dt?1:t==4*s.dt?4:2;
                const double residual=t==2.5*s.dt?.5*s.dt:0;
                C z=seed,m=seed-s.anchor;
                auto step=[&](double h){
                    const double retain=continuous?std::exp(-h/s.memoryTime):std::pow(s.rho,h/s.dt);
                    m=mode==1?retain*m+(1-retain)*(z-s.anchor):z-s.anchor;
                    z=kick(z,m,s.epsilon*h,s).value;
                };
                for(int i=0;i<whole;++i)step(s.dt);if(residual>0)step(residual);
                const auto actual=portrait(seed,mode,s);
                check(timeComplexNear(actual.z,z)&&timeComplexNear(actual.m,m),"direct_step_composition");
                s.matchedStep=true;const auto matched=portrait(seed,mode,s);
                check(actual.z==matched.z&&actual.m==matched.m,"time_ignores_static_method");
            }
            s.time=4*s.dt;const auto timed=portrait(seed,mode,s,true);
            auto old=s;old.timeEnabled=false;old.matchedStep=true;old.iterations=4;
            const auto legacy=portrait(seed,mode,old,true);
            check(timed.z==legacy.z&&timed.m==legacy.m&&timed.minDenominator==legacy.minDenominator,"integer_matched_legacy_parity");
            check(std::abs(timed.logSensitivity*s.time-legacy.logSensitivity*old.iterations)<1e-11,"physical_sensitivity_normalization");
            s.epsilon=0;s.time=2.5*s.dt;
            const auto identity=portrait(seed,mode,s,true);
            check(timeComplexNear(identity.z,seed)&&timeComplexNear(identity.m,seed-s.anchor),"zero_epsilon_initialized_field");
            if(mode==1){
                const double retain=continuous?std::exp(-s.time/s.memoryTime):std::pow(s.rho,s.time/s.dt);
                const double trace=2*(1-retain+retain*retain);
                const double sigma=std::sqrt((trace+std::sqrt(trace*trace-4*retain*retain))/2);
                check(std::abs(identity.logSensitivity-std::log(sigma)/s.time)<2e-8,"echo4_exact_zero_epsilon_sensitivity");
            }
            s.epsilon=.17;
        }
    }
    s.dt=.1;s.iterations=8;s.continuousMemory=false;
    // These witnesses exercise contraction differences even when this test
    // binary was compiled for a target without native FMA instructions.
    volatile double representedThree=3.*s.dt;
    s.time=representedThree;
    check(std::fma(-3.,s.dt,s.time)>0&&phaseTimePlan(s).remainder==0,
        "contracted_grid_residual_must_not_create_partial_step");
    const double rhoFixture=0x1.bd70a3d70a3d7p-1;
    const double previousFixture=0x1.1eb851eb851ecp-2;
    const double relativeFixture=0x1.31f524d1b4449p-2;
    const double memoryExpected=0x1.21388c0e905e8p-2;
    const C memoryActual=phaseMemory({previousFixture,previousFixture},{relativeFixture,relativeFixture},rhoFixture);
    check(memoryActual==C(memoryExpected,memoryExpected)&&
        std::fma(rhoFixture,previousFixture,(1-rhoFixture)*relativeFixture)!=memoryExpected,
        "shared_echo_memory_rounding_contract");
    for(int k=1;k<=7;++k){
        const double boundary=k*s.dt;
        s.time=boundary;auto p=phaseTimePlan(s);
        check(p.fullSteps==k&&p.remainder==0&&p.stepCount()==k,"exact_grid_boundary");
        s.time=std::nextafter(boundary,0.0);p=phaseTimePlan(s);
        check(p.fullSteps==k-1&&p.remainder>0&&p.stepCount()==k,"below_grid_boundary");
        volatile double previousBoundary=double(k-1)*s.dt;
        check(p.remainder==s.time-previousBoundary,"below_boundary_exact_represented_remainder");
        s.time=std::nextafter(boundary,std::numeric_limits<double>::infinity());p=phaseTimePlan(s);
        check(p.fullSteps==k&&p.remainder>0&&p.stepCount()==k+1,"above_grid_boundary");
        volatile double currentBoundary=boundary;
        check(p.remainder==s.time-currentBoundary,"above_boundary_exact_represented_remainder");
    }
    s.time=s.iterations*s.dt;check(phaseTimePlan(s).fullSteps==s.iterations,"inclusive_horizon");
    s.time=std::nextafter(s.time,std::numeric_limits<double>::infinity());
    bool rejected=false;try{(void)phaseTimePlan(s);}catch(const std::invalid_argument&){rejected=true;}
    check(rejected,"beyond_horizon_rejected");
    s.dt=4;s.time=std::numeric_limits<double>::denorm_min();s.rho=0;
    auto tiny=phaseTimePlan(s);check(tiny.fullSteps==0&&tiny.remainder==s.time&&tiny.partialRho==0,"rho_zero_tiny_positive_time");
    check(std::isnan(portrait(seed,1,s,true).logSensitivity),"tiny_time_sensitivity_mask");
    s.dt=.25;s.time=1.001*s.dt;s.rho=.9995;
    const auto partial=phaseTimePlan(s);
    check(partial.partialRho>.9995&&std::abs(partial.partialRho-std::pow(.9995,partial.remainder/s.dt))<1e-15,"fractional_retention_not_legacy_clamped");
    s.rho=.86;s.dt=.2;s.time=.5;s.continuousMemory=false;
    const auto seekA=portrait(seed,1,s);s.time=1.2;(void)portrait(seed,1,s);s.time=.1;(void)portrait(seed,1,s);s.time=.5;
    const auto seekB=portrait(seed,1,s);
    check(seekA.z==seekB.z&&seekA.m==seekB.m,"backward_seek_recomputes_seed");
    RenderRequest request;request.width=46;request.height=29;request.settings.view.model=Model::Phase;
    request.settings.view.useGpu=false;request.settings.view.camera={0,0,1.1};request.settings.phase=s;
    Renderer renderer;renderer.setThreadLimit(2);
    const auto first=renderer.render(request);request.settings.phase.time=.7;
    const auto second=renderer.render(request);Renderer independent;independent.setThreadLimit(2);
    const auto fresh=independent.render(request);
    check(first.pixels!=second.pixels&&second.pixels==fresh.pixels,"cache_time_invalidation");
    request.settings.phase.time=.5;const auto backward=renderer.render(request);
    check(backward.pixels==first.pixels,"cached_backward_seek");
    request.settings.phase.timeEnabled=false;const auto staticFrame=renderer.render(request);
    check(staticFrame.pixels!=first.pixels,"cache_time_mode_invalidation");
    auto state=amp::defaults(26,4);state.qftTimeEnabled=true;state.qftTime=.625;state.qftTimeRate=2.75;state.preset=-1;
    state.qftDrivePhase=.37;state.qftLinearGain=1.45;state.qftQuadraticGain=.62;
    state.qftPoleGain=1.28;state.qftStepRelaxation=.83;state.qftIncrementPhase=-.24;
    state.qftSourceGain=.2;state.qftSourcePhase=.3;state.qftCubicGain=.08;state.qftCubicPhase=-.4;
    state.qftConjugateGain=.15;state.qftConjugatePhase=.6;
    state.qftDomainRotation=.28;state.qftDomainScale=1.35;state.qftDomainAspect=.72;
    state.qftDomainShear=-.33;state.qftRadialPower=1.4;state.qftAngularTwist=1.7;
    const auto path=std::filesystem::temp_directory_path()/
        ("fraktalfaktur_qft26_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".view");
    amp::writeView(path,state);const auto restored=amp::readView(path);
    check(restored.qftTimeEnabled&&restored.qftTime==.625&&restored.qftTimeRate==2.75&&
          restored.qftDrivePhase==.37&&restored.qftLinearGain==1.45&&restored.qftQuadraticGain==.62&&
          restored.qftPoleGain==1.28&&restored.qftStepRelaxation==.83&&restored.qftIncrementPhase==-.24&&
          restored.qftSourceGain==.2&&restored.qftSourcePhase==.3&&restored.qftCubicGain==.08&&
          restored.qftCubicPhase==-.4&&restored.qftConjugateGain==.15&&restored.qftConjugatePhase==.6&&
          restored.qftDomainRotation==.28&&restored.qftDomainScale==1.35&&restored.qftDomainAspect==.72&&
          restored.qftDomainShear==-.33&&restored.qftRadialPower==1.4&&restored.qftAngularTwist==1.7,
          "version26_roundtrip");
    const auto mapped=qftmain::phaseSettings(restored);
    check(mapped.timeEnabled&&mapped.time==.625&&mapped.drivePhase==.37&&mapped.linearGain==1.45&&
          mapped.quadraticGain==.62&&mapped.poleGain==1.28&&mapped.stepRelaxation==.83&&
          mapped.incrementPhase==-.24&&mapped.sourceGain==.2&&mapped.sourcePhase==.3&&
          mapped.cubicGain==.08&&mapped.cubicPhase==-.4&&mapped.conjugateGain==.15&&
          mapped.conjugatePhase==.6&&mapped.domainRotation==.28&&mapped.domainScale==1.35&&
          mapped.domainAspect==.72&&mapped.domainShear==-.33&&mapped.radialPower==1.4&&
          mapped.angularTwist==1.7,"main_state_time_shaping_operator_and_domain_mapping");
    std::ostringstream stream;qftmain::writeView(stream,state);const std::string version29=stream.str();
    auto isColorField=[](const std::string& line){return line.rfind("color_cycles ",0)==0||
        line.rfind("color_shift ",0)==0||line.rfind("color_saturation ",0)==0||
        line.rfind("color_gamma ",0)==0||line.rfind("color_black ",0)==0||
        line.rfind("color_white ",0)==0;};
    auto isShapeField=[](const std::string& line){return line.rfind("drive_phase ",0)==0||
        line.rfind("linear_gain ",0)==0||line.rfind("quadratic_gain ",0)==0||
        line.rfind("pole_gain ",0)==0||line.rfind("step_relaxation ",0)==0||
        line.rfind("increment_phase ",0)==0;};
    auto isOperatorField=[](const std::string& line){return line.rfind("source_gain ",0)==0||
        line.rfind("source_phase ",0)==0||line.rfind("cubic_gain ",0)==0||
        line.rfind("cubic_phase ",0)==0||line.rfind("conjugate_gain ",0)==0||
        line.rfind("conjugate_phase ",0)==0;};
    auto isDomainField=[](const std::string& line){return line.rfind("domain_rotation ",0)==0||
        line.rfind("domain_scale ",0)==0||line.rfind("domain_aspect ",0)==0||
        line.rfind("domain_shear ",0)==0||line.rfind("radial_power ",0)==0||
        line.rfind("angular_twist ",0)==0;};
    std::istringstream v28Lines(version29);std::ostringstream v28;std::string line;
    while(std::getline(v28Lines,line)){
        if(line=="FRAKTALFAKTUR_VIEW 29")line="FRAKTALFAKTUR_VIEW 28";
        if(line=="math_revision 10")line="math_revision 9";
        v28<<line<<'\n';
    }
    {std::ofstream f(path);f<<v28.str();}const auto migrated28=amp::readView(path);
    check(migrated28.generation==state.generation&&migrated28.qftTime==state.qftTime,
          "version28_math_revision_migration");
    std::istringstream v27Lines(v28.str());std::ostringstream v27;
    while(std::getline(v27Lines,line)){
        if(line=="FRAKTALFAKTUR_VIEW 28")line="FRAKTALFAKTUR_VIEW 27";
        if(line=="math_revision 9")line="math_revision 8";
        v27<<line<<'\n';
    }
    {std::ofstream f(path);f<<v27.str();}const auto migrated27=amp::readView(path);
    check(migrated27.generation==state.generation&&migrated27.qftTime==state.qftTime,
          "version27_math_revision_migration");
    std::istringstream v26Lines(v27.str());std::ostringstream v26;
    while(std::getline(v26Lines,line)){
        if(line=="FRAKTALFAKTUR_VIEW 27")line="FRAKTALFAKTUR_VIEW 26";
        if(line=="math_revision 8")line="math_revision 7";
        v26<<line<<'\n';
    }
    {std::ofstream f(path);f<<v26.str();}const auto migrated26=amp::readView(path);
    check(migrated26.generation==state.generation&&migrated26.qftTime==state.qftTime,
          "version26_math_revision_migration");
    std::istringstream v25Lines(v26.str());std::ostringstream v25;
    while(std::getline(v25Lines,line)){
        if(line=="FRAKTALFAKTUR_VIEW 26")line="FRAKTALFAKTUR_VIEW 25";
        if(line=="math_revision 7")line="math_revision 6";
        v25<<line<<'\n';
    }
    {std::ofstream f(path);f<<v25.str();}const auto migrated25=amp::readView(path);
    check(migrated25.generation==state.generation&&migrated25.qftSourceGain==state.qftSourceGain&&
          migrated25.qftDomainRotation==state.qftDomainRotation&&migrated25.qftTime==state.qftTime,
          "version25_math_revision_migration");
    std::istringstream v24Lines(v25.str());std::ostringstream v24;
    while(std::getline(v24Lines,line)){
        if(line=="FRAKTALFAKTUR_VIEW 25")line="FRAKTALFAKTUR_VIEW 24";
        if(line=="math_revision 6")line="math_revision 5";
        v24<<line<<'\n';
    }
    {std::ofstream f(path);f<<v24.str();}const auto migrated24=amp::readView(path);
    check(migrated24.generation==state.generation&&migrated24.qftSourceGain==state.qftSourceGain&&
          migrated24.qftDomainRotation==state.qftDomainRotation&&migrated24.qftTime==state.qftTime,
          "version24_math_revision_migration");
    std::istringstream v23Lines(v24.str());std::ostringstream v23;
    while(std::getline(v23Lines,line)){
        if(isOperatorField(line))continue;
        if(line=="FRAKTALFAKTUR_VIEW 24")line="FRAKTALFAKTUR_VIEW 23";
        if(line=="math_revision 5")line="math_revision 4";
        if(line=="schema_revision 6")line="schema_revision 5";
        v23<<line<<'\n';
    }
    {std::ofstream f(path);f<<v23.str();}const auto migrated23=amp::readView(path);
    check(migrated23.qftSourceGain==0&&migrated23.qftSourcePhase==0&&
          migrated23.qftCubicGain==0&&migrated23.qftCubicPhase==0&&
          migrated23.qftConjugateGain==0&&migrated23.qftConjugatePhase==0&&
          migrated23.qftDomainRotation==state.qftDomainRotation&&
          migrated23.qftDrivePhase==state.qftDrivePhase&&migrated23.qftTime==state.qftTime,
          "version23_neutral_operator_migration");
    std::istringstream v22Lines(v23.str());std::ostringstream v22;
    while(std::getline(v22Lines,line)){
        if(isDomainField(line))continue;
        if(line=="FRAKTALFAKTUR_VIEW 23")line="FRAKTALFAKTUR_VIEW 22";
        if(line=="math_revision 4")line="math_revision 3";
        if(line=="schema_revision 5")line="schema_revision 4";
        v22<<line<<'\n';
    }
    {std::ofstream f(path);f<<v22.str();}const auto migrated22=amp::readView(path);
    check(migrated22.qftDomainRotation==0&&migrated22.qftDomainScale==1&&
          migrated22.qftDomainAspect==1&&migrated22.qftDomainShear==0&&
          migrated22.qftRadialPower==1&&migrated22.qftAngularTwist==0&&
          migrated22.qftSourceGain==0&&migrated22.qftCubicGain==0&&migrated22.qftConjugateGain==0&&
          migrated22.qftDrivePhase==state.qftDrivePhase&&migrated22.qftTime==state.qftTime,
          "version22_neutral_operator_and_domain_migration");
    std::istringstream v21Lines(v22.str());std::ostringstream v21;
    while(std::getline(v21Lines,line)){
        if(isShapeField(line))continue;
        if(line=="FRAKTALFAKTUR_VIEW 22")line="FRAKTALFAKTUR_VIEW 21";
        if(line=="math_revision 3")line="math_revision 2";
        if(line=="schema_revision 4")line="schema_revision 3";
        v21<<line<<'\n';
    }
    {std::ofstream f(path);f<<v21.str();}const auto migrated21=amp::readView(path);
    check(migrated21.qftDrivePhase==0&&migrated21.qftLinearGain==1&&migrated21.qftQuadraticGain==1&&
          migrated21.qftPoleGain==1&&migrated21.qftStepRelaxation==1&&migrated21.qftIncrementPhase==0&&
          migrated21.qftSourceGain==0&&migrated21.qftCubicGain==0&&migrated21.qftConjugateGain==0&&
          migrated21.qftDomainScale==1&&migrated21.qftColorCycles==state.qftColorCycles&&
          migrated21.qftTime==state.qftTime,"version21_neutral_kick_operator_and_domain_migration");
    std::istringstream v20Lines(v21.str());std::ostringstream v20;
    while(std::getline(v20Lines,line)){
        if(isColorField(line))continue;
        if(line=="FRAKTALFAKTUR_VIEW 21")line="FRAKTALFAKTUR_VIEW 20";
        if(line=="schema_revision 3")line="schema_revision 2";
        v20<<line<<'\n';
    }
    {std::ofstream f(path);f<<v20.str();}const auto migrated20=amp::readView(path);
    check(migrated20.qftColorCycles==1&&migrated20.qftColorShift==0&&migrated20.qftColorSaturation==1&&
          migrated20.qftColorGamma==1&&migrated20.qftColorBlack==0&&migrated20.qftColorWhite==1&&
          migrated20.qftLinearGain==1&&migrated20.qftStepRelaxation==1&&
          migrated20.qftSourceGain==0&&migrated20.qftCubicGain==0&&migrated20.qftConjugateGain==0&&
          migrated20.qftDomainScale==1,"version20_neutral_color_kick_operator_and_domain_migration");
    std::istringstream lines(v21.str());std::ostringstream old;line.clear();
    while(std::getline(lines,line)){
        if(line.rfind("time_enabled ",0)==0||line.rfind("elapsed_time ",0)==0||
           line.rfind("time_rate ",0)==0||isColorField(line))continue;
        if(line=="FRAKTALFAKTUR_VIEW 21")line="FRAKTALFAKTUR_VIEW 19";
        if(line=="math_revision 2")line="math_revision 1";
        if(line=="schema_revision 3")line="schema_revision 1";
        old<<line<<'\n';
    }
    {std::ofstream f(path);f<<old.str();}const auto migrated=amp::readView(path);
    check(!migrated.qftTimeEnabled&&migrated.qftTime==0&&migrated.qftTimeRate==1&&
          migrated.qftColorCycles==1&&migrated.qftColorBlack==0&&migrated.qftColorWhite==1&&
          migrated.qftDrivePhase==0&&migrated.qftLinearGain==1&&migrated.qftStepRelaxation==1&&
          migrated.qftSourceGain==0&&migrated.qftCubicGain==0&&migrated.qftConjugateGain==0&&
          migrated.qftDomainScale==1&&migrated.qftRadialPower==1,
          "version19_static_neutral_migration");
    // The five native QFT fields share an actual 120-second elapsed-time
    // cursor, without changing their historical N-kick static portraits.
    check(qftmain::timeHorizon(state)==120.0,"native_two_minute_time_cursor");
    auto endpoint=state;endpoint.qftTime=120.0;endpoint.seed.imag(.25);
    endpoint.iterations=20;check(qftmain::valid(endpoint),"two_minute_timestamp_valid");
    const auto extended=qftmain::phaseSettings(endpoint);
    const auto extendedPlan=qft::phaseTimePlan(extended);
    check(extendedPlan.fullSteps==480&&extendedPlan.remainder==0&&
          extendedPlan.stepCount()==480,"actual_120s_composes_480_quarter_second_kicks");
    auto legacy=extended;legacy.timeHorizonOverride=0;legacy.iterations=480;
    check(qft::phaseTimePlan(legacy).fullSteps==480&&
          qft::portrait(seed,0,extended).z==qft::portrait(seed,0,legacy).z,
          "120s_field_equals_unstretched_480_step_reference");
    auto staticState=endpoint;staticState.qftTimeEnabled=false;
    const auto staticSettings=qftmain::phaseSettings(staticState);
    check(staticSettings.iterations==20&&!staticSettings.timeEnabled,
          "two_minute_cursor_does_not_modify_static_budget");
    const auto twoMinuteGrid=qft_prerender::sampleTimes(qftmain::timeHorizon(endpoint),5);
    check(twoMinuteGrid.front()==0&&twoMinuteGrid.back()==120.0,
          "prerender_grid_includes_120s_endpoint");
    auto invalid=state;invalid.qftTime=qftmain::timeHorizon(invalid)+1;
    check(!qftmain::valid(invalid),"strict_elapsed_domain");
    qftmain::clampTime(invalid);check(invalid.qftTime==qftmain::timeHorizon(invalid)&&qftmain::valid(invalid),"gui_horizon_clamp");
    invalid=state;invalid.qftTimeRate=0;check(!qftmain::valid(invalid),"strict_rate_domain");
    std::error_code ignored;std::filesystem::remove(path,ignored);
    out<<"QFT_TIME_TEST="<<(pass?"PASS":"FAIL")<<" CHECKS="<<count<<'\n';return pass;
}
}
