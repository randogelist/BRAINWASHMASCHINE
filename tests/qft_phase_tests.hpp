#pragma once
#include "../src/qft_phase.hpp"
#include <ostream>

namespace qft {
inline bool runPhaseTests(std::ostream& out) {
    bool passed=true;
    auto require=[&](bool ok,const char* name) {
        out << "QFT_PHASE_TEST=" << name << " RESULT=" << (ok?"PASS":"FAIL") << '\n';
        passed=passed&&ok;
    };
    auto close=[](C a,C b,double tolerance=2e-11) {
        return std::abs(a-b)<=tolerance*std::max({1.0,std::abs(a),std::abs(b)});
    };

    bool lowShell=true,identity=true;
    const std::array<double,4> qs{.08,.3,.5,.91};
    const std::array<C,4> zs{C(.2,.4),C(-.6,.1),C(.03,-.8),C(1.1,.2)};
    for (double q:qs) for (C z:zs) for (double eta:{-.17,0.0,.12}) {
        const C g(.24,-.37),a0(.71,.22);
        const double r=std::sqrt(1-q);
        const C a1=a0*z/r,a2=a1*std::sqrt(q)*z/std::sqrt(1-q*q);
        const C b0=a0-eta*std::conj(g)*a1;
        const C b1=a1+eta*(g*a0-std::conj(g)*a2);
        const KickResult result=kick(z,g,eta,q);
        lowShell=lowShell&&result.valid&&close(result.value,r*b1/b0);
        identity=identity&&close(kick(z,g,0,q).value,z,0);
    }
    require(lowShell,"DECODE_THREE_COEFFICIENTS");
    require(identity,"ZERO_KICK_IDENTITY");
    const double r=std::sqrt(.5);
    require(!kick(C(r,0),C(1,0),1,.5).valid,"PROJECTIVE_POLE_GUARD");

    PhaseSettings neutral;neutral.q=.63;
    const C fixtureZ(.27,-.19),fixtureG(-.31,.22);const double fixtureEta=.047;
    const auto legacyKick=kick(fixtureZ,fixtureG,fixtureEta,neutral.q);
    const auto neutralKick=kick(fixtureZ,fixtureG,fixtureEta,neutral);
    require(neutralKick.valid&&neutralKick.value==legacyKick.value&&
        neutralKick.denominator==legacyKick.denominator,
        "NEUTRAL_SHAPING_EXACT_LEGACY_PARITY");
    PhaseSettings shaped=neutral;shaped.drivePhase=.37;shaped.linearGain=1.45;
    shaped.quadraticGain=.62;shaped.poleGain=1.28;shaped.stepRelaxation=.83;
    shaped.incrementPhase=-.24;
    const auto shapedKick=kick(fixtureZ,fixtureG,fixtureEta,shaped);
    require(shapedKick.valid&&shapedKick.value!=neutralKick.value,"FINITE_KICK_SHAPING_MODIFIES_MAP");
    require(kick(fixtureZ,fixtureG,0,shaped).value==fixtureZ,"SHAPED_ZERO_KICK_IDENTITY");
    auto invalidShape=shaped;invalidShape.linearGain=std::numeric_limits<double>::quiet_NaN();
    require(!validKickShaping(invalidShape)&&!kick(fixtureZ,fixtureG,fixtureEta,invalidShape).valid,
        "INVALID_KICK_SHAPING_REJECTED");
    require(neutralOperatorChannels(neutral),"NEUTRAL_OPERATOR_CHANNELS");
    PhaseSettings channels=neutral;channels.sourceGain=.2;channels.sourcePhase=.3;
    channels.cubicGain=.08;channels.cubicPhase=-.4;
    channels.conjugateGain=.15;channels.conjugatePhase=.6;
    const auto channelKick=kick(fixtureZ,fixtureG,fixtureEta,channels);
    require(validOperatorChannels(channels)&&channelKick.valid&&channelKick.value!=neutralKick.value,
        "FINITE_OPERATOR_CHANNELS_MODIFY_MAP");
    require(kick(fixtureZ,fixtureG,0,channels).value==fixtureZ,
        "OPERATOR_CHANNELS_ZERO_KICK_IDENTITY");
    auto invalidChannels=channels;invalidChannels.cubicGain=.51;
    require(!validOperatorChannels(invalidChannels)&&
        !kick(fixtureZ,fixtureG,fixtureEta,invalidChannels).valid,
        "INVALID_OPERATOR_CHANNELS_REJECTED");
    const C domainSeed(.41,-.26);
    require(neutralDomainShaping(neutral)&&phaseDomainSeed(domainSeed,neutral)==domainSeed,
        "NEUTRAL_DOMAIN_SHAPING_EXACT_SEED_PARITY");
    PhaseSettings domain=neutral;domain.anchor={.07,-.03};domain.domainRotation=.28;
    domain.domainScale=1.35;domain.domainAspect=.72;domain.domainShear=-.33;
    domain.radialPower=1.4;domain.angularTwist=1.7;
    require(validDomainShaping(domain)&&phaseFinite(phaseDomainSeed(domainSeed,domain))&&
        phaseDomainSeed(domainSeed,domain)!=domainSeed,"DOMAIN_SHAPING_MODIFIES_SEED");
    auto invalidDomain=domain;invalidDomain.angularTwist=8.01;
    require(!validDomainShaping(invalidDomain)&&!phaseFinite(phaseDomainSeed(domainSeed,invalidDomain)),
        "INVALID_DOMAIN_SHAPING_REJECTED");

    PhaseSettings s;s.epsilon=.035;s.dt=.05;s.rho=.73;s.escapeRadius=100;s.iterations=9;
    C z(.31,.19),m=z;const C seed=z;
    bool radial=true;
    for (int n=0;n<12;++n) {
        z=phaseStep(z,m,1,s.epsilon*s.dt,s);
        radial=radial&&std::abs(std::imag(z/seed))<1e-12&&std::abs(std::imag(m/seed))<1e-12;
    }
    require(radial,"CENTERED_ECHO_REAL_LINE");
    C zm(.25,-.1),mm(-.12,.35);s.anchor=C(.04,-.07);
    const C expectedMemory=s.rho*mm+(1-s.rho)*(zm-s.anchor);
    const C expectedZ=kick(zm,expectedMemory,s.epsilon*s.dt,s).value;
    const C observedZ=phaseStep(zm,mm,1,s.epsilon*s.dt,s);
    require(close(mm,expectedMemory)&&close(observedZ,expectedZ),"UPDATED_ECHO_MEMORY");

    PhaseSettings plain=s;plain.epsilon=0;plain.anchor=C{};
    PhaseEvolution frozen;frozen.reset(plain,Camera{},24);
    const PhaseSnapshot freeze0=frozen.snapshot();frozen.advance(plain,7);
    const PhaseSnapshot freeze1=frozen.snapshot();
    require(freeze1.steps==0&&freeze1.time==0&&freeze1.history==1
        &&close(freeze0.particles[1][3].m,freeze1.particles[1][3].m,0),"ZERO_EPSILON_FREEZES_TIME_AND_MEMORY");

    PhaseEvolution first,second;
    first.reset(s,Camera{},40);second.reset(s,Camera{},40);
    const PhaseSnapshot initial=first.snapshot();
    first.advance(s,4);for(int i=0;i<4;++i)second.advance(s);
    const PhaseSnapshot a=first.snapshot(),b=second.snapshot();
    bool deterministic=a.steps==4&&b.steps==4&&std::abs(a.time-4*s.dt)<1e-14;
    for(int pane=0;pane<2;++pane)for(std::size_t i=0;i<a.particles[pane].size();++i)
        deterministic=deterministic&&close(a.particles[pane][i].z,b.particles[pane][i].z,0)
            &&close(a.particles[pane][i].m,b.particles[pane][i].m,0);
    require(deterministic,"BATCH_VS_SINGLE_STEP_DETERMINISM");
    C manualZ=initial.particles[1][5].z,manualM=initial.particles[1][5].m;
    for(int i=0;i<4;++i)manualZ=phaseStep(manualZ,manualM,1,s.epsilon*s.dt,s);
    require(close(manualZ,a.particles[1][5].z)&&close(manualM,a.particles[1][5].m),"LIVE_ETA_EQUALS_EPSILON_TIMES_DT");
    require(a.tracked==32&&a.history==5&&a.trails[0].size()==160
        &&close(a.trails[0][0],initial.particles[0][0].z,0)
        &&close(a.trails[0][4],a.particles[0][0].z,0),"CHRONOLOGICAL_TRAIL_LAYOUT");

    PhaseSettings matched=s;matched.matchedStep=true;matched.continuousMemory=true;matched.memoryTime=.8;
    C expected=seed,mem=seed-matched.anchor;
    for(int i=0;i<matched.iterations;++i) expected=phaseStep(expected,mem,1,matched.epsilon*matched.dt,matched);
    const PhaseSample match=portrait(seed,1,matched);
    require(close(match.z,expected)&&close(match.m,mem)
        &&std::abs(phaseRho(matched)-std::exp(-matched.dt/matched.memoryTime))<1e-15,"MATCHED_PORTRAIT_CONTINUOUS_MEMORY");
    matched.matchedStep=false;
    const PhaseSample nominal=portrait(seed,1,matched);
    matched.continuousMemory=false;
    const PhaseSample nominal2=portrait(seed,1,matched);
    require(close(nominal.z,nominal2.z,0)&&close(nominal.m,nominal2.m,0),"HISTORICAL_PORTRAIT_RETAINS_NOMINAL_RHO");

    const PhaseSample uncomputed=portrait(seed,0,s);
    const PhaseSample sensitivity=portrait(seed,0,plain,true);
    require(std::isnan(uncomputed.logSensitivity)&&std::isfinite(sensitivity.logSensitivity)
        &&std::abs(sensitivity.logSensitivity)<1e-8,"IDENTITY_SENSITIVITY_AND_UNCOMPUTED_SENTINEL");
    phase_detail::RealMatrix diagonal{};diagonal[0]=3;diagonal[5]=4;
    require(std::abs(phase_detail::spectralNorm(diagonal,2)-4)<1e-12,"SINGULAR_VALUE_DIAGNOSTIC");
    phase_detail::RealMatrix coupled{};coupled[0]=1;coupled[1]=2;coupled[4]=3;coupled[5]=4;
    const double exactSigma=std::sqrt((30+std::sqrt(884.0))/2);
    require(std::abs(phase_detail::spectralNorm(coupled,2)-exactSigma)<1e-12,"OFF_DIAGONAL_SINGULAR_VALUE");

    PhaseEvolution parallel;parallel.reset(s,Camera{},2050);
    const PhaseSnapshot parallel0=parallel.snapshot();parallel.advance(s,3);
    const PhaseSnapshot parallel1=parallel.snapshot();
    bool parallelCorrect=true;
    for(int mode=0;mode<2;++mode)for(int i:{0,127,128,1024,2049}) {
        C zz=parallel0.particles[mode][i].z,mm2=parallel0.particles[mode][i].m;
        for(int step=0;step<3;++step)zz=phaseStep(zz,mm2,mode,s.epsilon*s.dt,s);
        parallelCorrect=parallelCorrect&&close(zz,parallel1.particles[mode][i].z,0)
            &&close(mm2,parallel1.particles[mode][i].m,0);
    }
    require(parallelCorrect,"PARALLEL_PARTICLE_BOUNDARIES");

    PhaseEvolution respawn;PhaseSettings escaped=s;escaped.escapeRadius=1e-9;
    respawn.reset(escaped,Camera{},12);respawn.advance(escaped);
    const PhaseSnapshot reset=respawn.snapshot();
    bool accounting=reset.reinjections==24&&reset.steps==1;
    for(int pane=0;pane<2;++pane)for(const auto& p:reset.particles[pane])
        accounting=accounting&&p.reinjections==1&&close(p.z,p.seed,0)&&close(p.previous,p.seed,0);
    require(accounting,"REINJECTION_ACCOUNTING");
    require(!phaseFinite(reset.trails[0][1]),"REINJECTION_TRAIL_BREAK");

    PhaseEvolution ring;PhaseSettings slow=s;slow.epsilon=1e-5;
    ring.reset(slow,Camera{},4);ring.advance(slow,140);
    const PhaseSnapshot wrapped=ring.snapshot();
    require(wrapped.history==128&&wrapped.tracked==4&&wrapped.trails[0].size()==512
        &&close(wrapped.trails[0][127],wrapped.particles[0][0].z,0),"BOUNDED_HISTORY_WRAP");
    return passed;
}
} // namespace qft
