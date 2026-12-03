#pragma once
#include "qft_render.hpp"
#include <array>
#include <cmath>
#include <iomanip>
#include <istream>
#include <ostream>
#include <set>
#include <stdexcept>
#include <string>

// WF01/WF02: family 26; math revision 10 adds QFT subcritical-II diagnostics 497..506.
// The previous CP^1/phase-clock dynamics and schema 6 remain unchanged.
// Every evaluation starts z0=pixel, m0=z0-anchor. A time cursor selects a finite
// composition; particle snapshots, trajectories and selected probes have no role.
namespace qftmain {
constexpr int Family=26, FieldCount=65;

// The native control strip exposes five fields at a time.  Keep selection
// inside the current five-field bank so an entry from 447--496 cannot be
// silently redirected to one of the original 442--446 fields.
constexpr int UiBankSize=5;
inline int uiClampGeneration(int generation) {
    return std::clamp(generation,1,FieldCount);
}
inline int uiBankBase(int generation) {
    const int g=uiClampGeneration(generation);
    return ((g-1)/UiBankSize)*UiBankSize;
}
inline int uiGenerationForSlot(int currentGeneration,int slot) {
    const int base=uiBankBase(currentGeneration);
    return std::clamp(base+std::clamp(slot,0,UiBankSize-1)+1,1,FieldCount);
}
inline int uiNextGeneration(int currentGeneration) {
    const int g=uiClampGeneration(currentGeneration),base=uiBankBase(g);
    const int bankCount=std::min(UiBankSize,FieldCount-base);
    return base+((g-base)%bankCount)+1;
}
inline const char* stableId(int generation) {
    static const char* ids[]={"qft_phaseflow","qft_poles","qft_memory","qft_memory_lag","qft_sensitivity",
        "qft_winding","qft_memory_torque","qft_interference","qft_recurrence","qft_action",
        "qft_graviton_shear","qft_tidal_energy","qft_quantum_metric_lock",
        "qft_memory_curvature","qft_polarization_transport",
        "qft_pullback_metric_shear","qft_metric_trace_perturbation",
        "qft_oriented_area_defect","qft_fierz_pauli_density",
        "qft_tt_radiation_projection","qft_helicity_current",
        "qft_covariant_helicity_drift","qft_tt_wave_residual",
        "qft_memory_geometry_slip","qft_bkqr_q_dressing",
        "qft_qg_jacobian_coherence","qft_qg_bloch_polar_defect",
        "qft_qg_fubini_study_speed","qft_qg_pancharatnam_transport",
        "qft_qg_bargmann_curvature","qft_qg_clock_sync_defect",
        "qft_qg_clock_visibility_loss","qft_qg_clock_holonomy",
        "qft_qg_memory_fidelity_defect","qft_qg_bloch_geodesic_acceleration",
        "qft_qg_berry_plaquette","qft_qg_fisher_curvature",
        "qft_qg_spin2_caustic_vortex","qft_qg_projective_monodromy",
        "qft_qg_memory_torsion","qft_qg_nonabelian_curvature",
        "qft_qg_palatini_cubic_chirality","qft_qg_triple_clock_frustration",
        "qft_qg_retarded_spin2_resonance","qft_qg_spectral_scale_excision",
        "qft_sub_local_contraction",
        "qft_sub_uniform_gain_envelope",
        "qft_sub_lyapunov_budget",
        "qft_sub_two_step_cocycle",
        "qft_sub_area_compression",
        "qft_sub_stable_cone",
        "qft_sub_echo_small_gain",
        "qft_sub_resolvent_response",
        "qft_sub_orbit_energy_decay",
        "qft_sub_projective_drift",
        "qft_sub_schur_spectrum","qft_sub_quadratic_lyapunov",
        "qft_sub_optimized_echo","qft_sub_two_step_echo",
        "qft_sub_beltrami_distortion","qft_sub_half_relaxed",
        "qft_sub_two_axis_secant","qft_sub_radial_decay",
        "qft_sub_memory_alignment","qft_sub_half_step_defect"};
    return generation>=1&&generation<=FieldCount?ids[generation-1]:"qft_invalid";
}
inline const char* fieldName(int generation) {
    static const char* names[]={"QFT / finite phaseflow","QFT / pole proximity",
        "QFT / memory magnitude","QFT / memory lag phase","QFT / finite-time sensitivity",
        "QFT / orbital winding","QFT / echo-memory torque","QFT / kick interference",
        "QFT / four-kick recurrence","QFT / finite path action",
        "QFT-GR / spin-2 graviton shear","QFT-GR / tidal energy proxy",
        "QFT-GR / quantum-metric phase lock","QFT-GR / memory-curvature coupling",
        "QFT-GR / polarization transport","QFT-GR / pullback metric shear",
        "QFT-GR / metric trace perturbation","QFT-GR / oriented area defect",
        "QFT-GR / Fierz-Pauli density","QFT-GR / TT radiation projection",
        "QFT-GR / helicity current","QFT-GR / covariant helicity drift",
        "QFT-GR / TT wave residual","QFT-GR / memory-geometry slip",
        "QFT-GR / BKQR q-dressing response",
        "QFT-QG / Jacobian-channel coherence","QFT-QG / Bloch polar defect",
        "QFT-QG / Fubini-Study speed","QFT-QG / Pancharatnam transport",
        "QFT-QG / Bargmann curvature","QFT-QG / GR-QM clock defect",
        "QFT-QG / clock visibility loss","QFT-QG / relative clock holonomy",
        "QFT-QG / memory fidelity defect","QFT-QG / Bloch geodesic acceleration",
        "QFT-QG / Berry plaquette holonomy","QFT-QG / Fisher curvature area",
        "QFT-QG / spin-2 caustic vortex","QFT-QG / projective monodromy",
        "QFT-QG / memory torsion","QFT-QG / non-Abelian commutator",
        "QFT-QG / cubic chirality","QFT-QG / triple-clock frustration",
        "QFT-QG / retarded spin-2 resonance","QFT-QG / spectral scale excision",
        "QFT-SUB / local contraction margin",
        "QFT-SUB / uniform gain envelope",
        "QFT-SUB / finite Lyapunov budget",
        "QFT-SUB / two-step tangent cocycle",
        "QFT-SUB / area compression",
        "QFT-SUB / stable singular direction",
        "QFT-SUB / echo coupled small gain",
        "QFT-SUB / resolvent susceptibility",
        "QFT-SUB / orbit increment decay",
        "QFT-SUB / projective drift gate",
        "QFT-SUB II / Schur spectral disk", "QFT-SUB II / quadratic Lyapunov",
        "QFT-SUB II / optimized Echo bound", "QFT-SUB II / two-step Echo gain",
        "QFT-SUB II / Beltrami distortion", "QFT-SUB II / half-relaxed stability",
        "QFT-SUB II / two-axis secant", "QFT-SUB II / radial decay",
        "QFT-SUB II / memory alignment", "QFT-SUB II / half-step consistency"};
    return generation>=1&&generation<=FieldCount?names[generation-1]:"QFT / invalid field";
}
inline const char* formula() {
    return "r=sqrt(1-q); b=sqrt(q)/sqrt(1-q^2); F_eta(z,g)=(z+eta*r*g-eta*b*conj(g)*z^2)/(1-eta*conj(g)*z/r); "
        "z0=pixel, m0=z0-anchor; left g=z-anchor; right m_next=rho*m+(1-rho)*(z-anchor), g=m_next; "
        "eta=epsilon or epsilon*dt; continuous matched memory rho=exp(-dt/T); N finite steps; |den|^2<1e-18 invalid; "
        "escape |z-anchor|>R; static sensitivity log(sigma_max(D F^N))/N; "
        "time mode: 0<=t<=120 seconds, k=floor(t/dt), h=t-k*dt, k kicks eta=epsilon*dt plus eta=epsilon*h when h>0; "
        "partial echo retention rho^(h/dt), or exp(-h/T); time sensitivity log(sigma_max(D F_t))/t, t=0 gives 0; "
        "tiny positive-time sensitivity unresolved; finite fractional-kick interpolation, not an exact flow; no trajectory overlay; "
        "new diagnostics: H=sum arg(conj(r_k)*r_(k+1)); M=mean Im(conj(m_k)*delta_r)/(.03+|m_k|*|delta_r|); "
        "I=mean conj(r_k)*delta_r/(.03+|r_k|*|delta_r|); "
        "R=mean exp(-5*|r_(k+4)-r_k|/(.05+|r_(k+4)|)); "
        "A=mean log(1+|delta_r|/(.05+|r_k|)); r_k=z_k-anchor; finite accepted steps only; "
        "QFT-GR diagnostics use the direct planar Wirtinger differential of the same kick: "
        "gamma=(dF/dconj(z))/(1+|dF/dz|+|dF/dconj(z)|), a bounded spin-2 shear; "
        "E=mean |gamma|^2; Q=mean gamma*conj(r)^2/(.04+|r|^2); "
        "M=mean gamma*conj(m)^2/(.04+|m|^2); P=mean conj(gamma_prev)*gamma; "
        "extended QFT-GR split: for dF(v)=p*v+s*conj(v), D=1+|p|^2+|s|^2, "
        "H=2*conj(p)*s/D, Theta=(|p|^2+|s|^2-1)/D, A=(|p|^2-|s|^2-1)/D, "
        "FP=|H|^2-Theta^2; TT step projection H*conj(delta z)^2/(.04+|delta z|^2); "
        "helicity current Im(conj(H_prev)*H); radial-frame drift and second difference; "
        "memory slip H*(frame(r)-frame(m))/2; q response H*(prod_{n=0}^7(1+q^n|H|^2)^(-1)-1); "
        "quantum geometry: normalize the Jacobian channels |psi_J>=(p,s)/sqrt(|p|^2+|s|^2), "
        "C_J=2*conj(p)*s/(|p|^2+|s|^2), Z_J=(|p|^2-|s|^2)/(|p|^2+|s|^2); "
        "successive states use Fubini-Study infidelity 1-|<psi_prev|psi>|^2, Pancharatnam links, and the gauge-invariant Bargmann triangle; "
        "clock phases u_G=C_J/|C_J| and u_Q=(delta z/|delta z|)^2 give D=|u_G-u_Q|^2/4, V=|(1+u_G*conj(u_Q))/2|, D+V^2=1; "
        "memory geometry compares bounded CP1 coordinate states of r and m; Bloch acceleration is the second finite difference of C_J; "
        "QG ten: four-state Berry spatial holonomy, tangential Fisher determinant/curvature, rank-one spin2 caustic and optional polygon winding; "
        "temporal projective monodromy, post-update memory area, SU2 commutator, Bargmann cubic chirality, three-clock graph defect; "
        "piecewise-constant forced spin2 oscillator, three-scale real seed excision; all are conditional finite-map diagnostics; "
        "optional shaping: g_theta=exp(i*drive_phase)g; numerator linear/quadratic and pole terms have independent gains; "
        "F_shaped=z+relax*exp(i*increment_phase)*(F_eta-z); neutral {0,1,1,1,1,0} is the historical quotient exactly; "
        "optional operator channels add eta*(S*exp(i*phiS)+C*exp(i*phiC)*z^3+A*exp(i*phiA)*conj(z)) to the quotient numerator; "
        "neutral channel gains {0,0,0} preserve the historical quotient exactly; non-neutral kick/operator shaping uses CPU double; "
        "optional initial-domain shaping rotates/scales/anisotropically shears the pixel label around anchor, then applies radial power and radius-dependent angular twist; "
        "neutral {0,1,1,0,1,0} preserves historical coordinates exactly; non-neutral domain shaping uses CPU double; "
        "subcritical ten: local gain, prefix supremum, logarithmic bound, two-step tangent, area, stable direction, Echo weighted small-gain, local resolvent, orbit increment decay, projective drift; "
        "subcritical II: Schur disk, quadratic Lyapunov P2, Perron-optimal Echo, two-step coupled Echo, Beltrami K<3, half-relaxed map, finite-axis secants, radius decay, memory alignment, half-kick consistency; finite-map gates only; "
        "linearized-gravity and quantum-geometry finite-map diagnostics only; not a physical graviton, Einstein-equation solution, interacting QFT, or QM-GR equivalence";
}
// UI elapsed-time interval is 120 real field-time units. N remains the
// independent legacy static iteration budget; no artificial time stretching.
inline constexpr double TimelineSeconds=120.0;
template<class State> inline double timeHorizon(const State&){return TimelineSeconds;}
template<class State> inline void clampTime(State& s){
    const double horizon=timeHorizon(s);
    s.qftTime=std::isfinite(s.qftTime)&&std::isfinite(horizon)&&horizon>=0?std::clamp(s.qftTime,0.0,horizon):0;
}
template<class State> inline qft::PhaseSettings phaseSettings(const State& s) {
    qft::PhaseSettings p;
    p.anchor=s.c;p.epsilon=s.alpha.real();p.q=s.alpha.imag();
    p.rho=s.seed.real();p.dt=s.seed.imag();p.iterations=s.iterations;
    p.escapeRadius=s.spectralD;p.matchedStep=s.method!=0;
    p.continuousMemory=s.orbitMode!=0;p.memoryTime=s.spectralWeight;
    p.drivePhase=s.qftDrivePhase;p.linearGain=s.qftLinearGain;
    p.quadraticGain=s.qftQuadraticGain;p.poleGain=s.qftPoleGain;
    p.stepRelaxation=s.qftStepRelaxation;p.incrementPhase=s.qftIncrementPhase;
    p.sourceGain=s.qftSourceGain;p.sourcePhase=s.qftSourcePhase;
    p.cubicGain=s.qftCubicGain;p.cubicPhase=s.qftCubicPhase;
    p.conjugateGain=s.qftConjugateGain;p.conjugatePhase=s.qftConjugatePhase;
    p.domainRotation=s.qftDomainRotation;p.domainScale=s.qftDomainScale;
    p.domainAspect=s.qftDomainAspect;p.domainShear=s.qftDomainShear;
    p.radialPower=s.qftRadialPower;p.angularTwist=s.qftAngularTwist;
    p.timeEnabled=s.qftTimeEnabled;p.time=s.qftTime;
    p.timeHorizonOverride=TimelineSeconds;
    return p;
}
template<class State> inline qft::Settings settings(const State& s,int width,int height,bool gpu=true) {
    if(width<2||height<1)throw std::runtime_error("QFT paired field requires width>=2 and height>=1");
    qft::Settings result;
    result.phase=phaseSettings(s);result.view.model=qft::Model::Phase;
    result.view.observable=s.generation-1;result.view.gain=s.bands;
    result.view.colorCycles=s.qftColorCycles;result.view.colorShift=s.qftColorShift;
    result.view.colorSaturation=s.qftColorSaturation;result.view.colorGamma=s.qftColorGamma;
    result.view.colorBlack=s.qftColorBlack;result.view.colorWhite=s.qftColorWhite;
    result.view.useGpu=gpu;result.view.trails=false;
    const auto& c=s.cameras[0];
    result.view.camera={c.x,c.y,c.span*double(height)/(2*(width/2))};
    return result;
}
// Pixel coordinates include subpixel offsets, e.g. x+.5,y+.5. Both panes use
// the same scale. For odd widths the right pane has one additional column.
template<class Camera> inline qft::C world(const Camera& c,double x,double y,int width,int height) {
    if(width<2||height<1)return {};
    const int left=width/2, mode=x>=left?1:0, pane=mode?width-left:left;
    const double local=mode?x-left:x, scale=c.span*double(height)/(2*left);
    // Retain worldAt's arithmetic ordering, including at branch-sensitive labels.
    return {c.x+scale*double(pane)/height*(2*local/pane-1),c.y+scale*(1-2*y/height)};
}
template<class State> inline bool valid(const State& s) {
    auto range=[](double x,double low,double high){return std::isfinite(x)&&x>=low&&x<=high;};
    if(s.family!=Family||s.generation<1||s.generation>FieldCount||s.plane!=0||
       s.method<0||s.method>1||s.orbitMode<0||s.orbitMode>1||s.palette!=0||s.hue!=0||
       s.spectralOrder!=1||s.iterations<1||s.iterations>4096||s.preset< -1||s.preset>3||
       !range(s.c.real(),-1e6,1e6)||!range(s.c.imag(),-1e6,1e6)||
       !range(s.alpha.real(),-2,2)||!range(s.alpha.imag(),.005,.995)||
       !range(s.seed.real(),0,.9995)||!range(s.seed.imag(),1e-6,4)||
       !range(s.spectralD,.1,1e6)||!range(s.bands,.01,100)||
       !range(s.spectralWeight,1e-6,1e6)||!range(s.displayExposure,.25,2)||
       !range(s.qftColorCycles,.25,8)||!range(s.qftColorShift,-qft::Pi,qft::Pi)||
       !range(s.qftColorSaturation,0,2)||!range(s.qftColorGamma,.25,4)||
       !range(s.qftColorBlack,0,.49)||!range(s.qftColorWhite,.51,1)||
       !(s.qftColorBlack<s.qftColorWhite)||
       !range(s.qftDrivePhase,-qft::Pi,qft::Pi)||!range(s.qftLinearGain,0,2)||
       !range(s.qftQuadraticGain,0,2)||!range(s.qftPoleGain,0,2)||
       !range(s.qftStepRelaxation,0,2)||!range(s.qftIncrementPhase,-qft::Pi,qft::Pi)||
       !range(s.qftSourceGain,0,1)||!range(s.qftSourcePhase,-qft::Pi,qft::Pi)||
       !range(s.qftCubicGain,0,.5)||!range(s.qftCubicPhase,-qft::Pi,qft::Pi)||
       !range(s.qftConjugateGain,0,1)||!range(s.qftConjugatePhase,-qft::Pi,qft::Pi)||
       !range(s.qftDomainRotation,-qft::Pi,qft::Pi)||!range(s.qftDomainScale,.25,4)||
       !range(s.qftDomainAspect,.25,4)||!range(s.qftDomainShear,-2,2)||
       !range(s.qftRadialPower,.25,3)||!range(s.qftAngularTwist,-8,8)||
       !range(s.qftTime,0,timeHorizon(s))||!range(s.qftTimeRate,.01,100))return false;
    for(const auto& c:s.cameras)
        if(!range(c.x,-1e12,1e12)||!range(c.y,-1e12,1e12)||!range(c.span,1e-14,1e6))return false;
    return true;
}
template<class State> inline void defaults(State& s,int generation) {
    if(generation<1||generation>FieldCount)throw std::runtime_error("Unregistered QFT field");
    s=State{};s.family=Family;s.generation=generation;s.plane=0;s.method=0;s.orbitMode=0;
    s.c={0,0};s.alpha={.18,.5};s.seed={.86,.25};s.iterations=20;
    s.spectralD=12;s.spectralWeight=1.657;s.spectralOrder=1;
    s.bands=1;s.hue=0;s.palette=0;s.preset=1;
    s.qftColorCycles=1;s.qftColorShift=0;s.qftColorSaturation=1;
    s.qftColorGamma=1;s.qftColorBlack=0;s.qftColorWhite=1;
    s.qftDrivePhase=0;s.qftLinearGain=1;s.qftQuadraticGain=1;s.qftPoleGain=1;
    s.qftStepRelaxation=1;s.qftIncrementPhase=0;
    s.qftSourceGain=0;s.qftSourcePhase=0;s.qftCubicGain=0;s.qftCubicPhase=0;
    s.qftConjugateGain=0;s.qftConjugatePhase=0;
    s.qftDomainRotation=0;s.qftDomainScale=1;s.qftDomainAspect=1;s.qftDomainShear=0;
    s.qftRadialPower=1;s.qftAngularTwist=0;
    for(auto& c:s.cameras)c={0,0,5.2};
    // New angular/correlation observables require a broken radial symmetry.
    // Existing five presets remain byte-identical to the historical defaults.
    if(generation>=6){
        s.c={.38,-.24};s.alpha={.18,.58};s.seed={.93,.25};
        s.iterations=36;s.spectralD=16;
        for(auto& c:s.cameras)c={.15,-.1,4.8};
        if(generation==9){s.alpha.real(.12);s.iterations=56;}
    }
    if(generation>=11&&generation<=15){
        s.c={.31,-.24};s.alpha={.11,.61};s.seed={.94,.25};
        s.iterations=40;s.spectralD=18;s.spectralWeight=1.45;
        for(auto& c:s.cameras)c={.12,-.08,4.8};
        static const double gains[]={3.2,2.1,4.2,4.2,7.0};
        s.bands=gains[generation-11];
    }
    if(generation>=16&&generation<=25){
        s.c={.35,-.22};s.alpha={.16,.55};s.seed={.92,.25};
        s.iterations=34;s.spectralD=20;s.spectralWeight=1.7;
        for(auto& c:s.cameras)c={.10,-.06,5.0};
        static const double gains[]={3.8,2.6,2.8,2.4,5.2,8.0,8.0,11.0,8.0,5.0};
        s.bands=gains[generation-16];
    }
    if(generation>=26&&generation<=35){
        s.c={.29,-.21};s.alpha={.15,.62};s.seed={.945,.22};
        s.iterations=42;s.spectralD=22;s.spectralWeight=1.8;
        for(auto& c:s.cameras)c={.08,-.06,4.9};
        static const double gains[]={4.8,2.8,5.2,8.0,12.0,4.5,6.5,9.0,5.8,11.0};
        s.bands=gains[generation-26];
    }
    if(generation>=36&&generation<=45){
        s.c={.31,-.19};s.alpha={.17,.59};s.seed={.935,.22};
        s.iterations=38;s.spectralD=22;s.spectralWeight=1.75;
        for(auto& c:s.cameras)c={.09,-.06,4.9};
        static const double gains[]={7.5,3.5,6.0,10.0,8.0,8.5,7.0,9.0,5.0,7.5};
        s.bands=gains[generation-36];
    }
    if(generation>=46&&generation<=55){
        s.c={.31,-.19};s.alpha={.17,.59};s.seed={.935,.22};
        s.iterations=38;s.spectralD=22;s.spectralWeight=1.75;
        for(auto& c:s.cameras)c={.09,-.06,4.9};
        static const double gains[]={4.,2.5,3.2,5.,4.,7.,5.5,5.,8.,7.};
        s.bands=gains[generation-46];
    }
    if(generation>=56&&generation<=65){
        s.c={.31,-.19};s.alpha={.17,.59};s.seed={.935,.22};
        s.iterations=38;s.spectralD=22;s.spectralWeight=1.75;
        for(auto& c:s.cameras)c={.09,-.06,4.9};
        static const double gains[]={5.5,6.5,6.,7.5,4.5,6.,7.,5.8,7.,8.};
        s.bands=gains[generation-56];
    }
}
template<class State> inline void preset(State& s,int index) {
    const int generation=s.generation;const double exposure=s.displayExposure;
    const double cycles=s.qftColorCycles,shift=s.qftColorShift,saturation=s.qftColorSaturation;
    const double gamma=s.qftColorGamma,black=s.qftColorBlack,white=s.qftColorWhite;
    const double drivePhase=s.qftDrivePhase,linearGain=s.qftLinearGain;
    const double quadraticGain=s.qftQuadraticGain,poleGain=s.qftPoleGain;
    const double stepRelaxation=s.qftStepRelaxation,incrementPhase=s.qftIncrementPhase;
    const double sourceGain=s.qftSourceGain,sourcePhase=s.qftSourcePhase;
    const double cubicGain=s.qftCubicGain,cubicPhase=s.qftCubicPhase;
    const double conjugateGain=s.qftConjugateGain,conjugatePhase=s.qftConjugatePhase;
    const double domainRotation=s.qftDomainRotation,domainScale=s.qftDomainScale;
    const double domainAspect=s.qftDomainAspect,domainShear=s.qftDomainShear;
    const double radialPower=s.qftRadialPower,angularTwist=s.qftAngularTwist;
    defaults(s,generation);s.preset=std::clamp(index,0,3);s.displayExposure=exposure;
    s.qftColorCycles=cycles;s.qftColorShift=shift;s.qftColorSaturation=saturation;
    s.qftColorGamma=gamma;s.qftColorBlack=black;s.qftColorWhite=white;
    s.qftDrivePhase=drivePhase;s.qftLinearGain=linearGain;
    s.qftQuadraticGain=quadraticGain;s.qftPoleGain=poleGain;
    s.qftStepRelaxation=stepRelaxation;s.qftIncrementPhase=incrementPhase;
    s.qftSourceGain=sourceGain;s.qftSourcePhase=sourcePhase;
    s.qftCubicGain=cubicGain;s.qftCubicPhase=cubicPhase;
    s.qftConjugateGain=conjugateGain;s.qftConjugatePhase=conjugatePhase;
    s.qftDomainRotation=domainRotation;s.qftDomainScale=domainScale;
    s.qftDomainAspect=domainAspect;s.qftDomainShear=domainShear;
    s.qftRadialPower=radialPower;s.qftAngularTwist=angularTwist;
    if(s.preset==0)s.alpha.real(0);
    if(s.preset==2){s.alpha.real(.12);s.seed.real(.972);s.iterations=42;}
    if(s.preset==3){s.c={.45,-.2};s.alpha.real(.16);}
}
template<class State> inline std::uint32_t pixel(const State& s,int x,int y,int width,int height,int samples=1) {
    if(x==width/2)return 0xff8c9baau; // Same neutral divider as the GPU renderer.
    const auto cfg=settings(s,width,height,false);
    samples=std::max(1,samples);
    std::uint64_t rr=0,gg=0,bb=0;
    for(int sy=0;sy<samples;++sy)for(int sx=0;sx<samples;++sx){
        const qft::C z=qftmain::world(s.cameras[0],x+(sx+.5)/samples,y+(sy+.5)/samples,width,height);
        const auto p=qft::render_detail::phaseAt(z,x>=width/2?1:0,cfg);
        rr+=(p>>16)&255;gg+=(p>>8)&255;bb+=p&255;
    }
    const std::uint64_t n=std::uint64_t(samples)*samples;
    const auto averaged=0xff000000u|(std::uint32_t((rr+n/2)/n)<<16)|
        (std::uint32_t((gg+n/2)/n)<<8)|std::uint32_t((bb+n/2)/n);
    return qft::render_detail::gradePhasePixel(averaged,cfg.view);
}
// Version 26 registers ten derived QFT quantum-geometry observables without a schema change.
// Version 25 registers ten derived QFT-GR observables without a schema change.
// Version 24 adds six neutral-default finite operator-channel controls. Version 23
// adds initial-domain shaping; version 22 adds finite-kick shaping; version 21 adds
// display grading; version 20 adds time mode;
// version 19 migrates to static. Playback state is
// deliberately absent and UI loading always pauses. Versions 1..18 retain
// their existing serializers.
template<class State> inline void writeView(std::ostream& f,const State& s) {
    if(!valid(s))throw std::runtime_error("Invalid QFT field state");
    f<<std::setprecision(17)<<"FRAKTALFAKTUR_VIEW 29\nmodel qft_phaseflow\nstable_id "<<stableId(s.generation)
     <<"\nmath_revision 10\nschema_revision 6\ngeneration "<<s.generation
     <<"\nanchor "<<s.c.real()<<' '<<s.c.imag()<<"\nepsilon "<<s.alpha.real()<<"\nq "<<s.alpha.imag()
     <<"\nrho "<<s.seed.real()<<"\ndt "<<s.seed.imag()<<"\niterations "<<s.iterations
     <<"\nescape_radius "<<s.spectralD<<"\ngain "<<s.bands<<"\nmatched_step "<<s.method
     <<"\ncontinuous_memory "<<s.orbitMode<<"\nmemory_time "<<s.spectralWeight
     <<"\ndisplay_exposure "<<s.displayExposure<<"\npreset "<<s.preset
     <<"\ntime_enabled "<<int(s.qftTimeEnabled)<<"\nelapsed_time "<<s.qftTime<<"\ntime_rate "<<s.qftTimeRate
     <<"\ncolor_cycles "<<s.qftColorCycles<<"\ncolor_shift "<<s.qftColorShift
     <<"\ncolor_saturation "<<s.qftColorSaturation<<"\ncolor_gamma "<<s.qftColorGamma
     <<"\ncolor_black "<<s.qftColorBlack<<"\ncolor_white "<<s.qftColorWhite
     <<"\ndrive_phase "<<s.qftDrivePhase<<"\nlinear_gain "<<s.qftLinearGain
     <<"\nquadratic_gain "<<s.qftQuadraticGain<<"\npole_gain "<<s.qftPoleGain
     <<"\nstep_relaxation "<<s.qftStepRelaxation<<"\nincrement_phase "<<s.qftIncrementPhase
     <<"\nsource_gain "<<s.qftSourceGain<<"\nsource_phase "<<s.qftSourcePhase
     <<"\ncubic_gain "<<s.qftCubicGain<<"\ncubic_phase "<<s.qftCubicPhase
     <<"\nconjugate_gain "<<s.qftConjugateGain<<"\nconjugate_phase "<<s.qftConjugatePhase
     <<"\ndomain_rotation "<<s.qftDomainRotation<<"\ndomain_scale "<<s.qftDomainScale
     <<"\ndomain_aspect "<<s.qftDomainAspect<<"\ndomain_shear "<<s.qftDomainShear
     <<"\nradial_power "<<s.qftRadialPower<<"\nangular_twist "<<s.qftAngularTwist<<'\n';
    for(int i=0;i<3;++i)f<<"camera"<<i<<' '<<s.cameras[i].x<<' '<<s.cameras[i].y<<' '<<s.cameras[i].span<<'\n';
    if(!f)throw std::runtime_error("QFT view write failed");
}
template<class State> inline State readView(std::istream& f,int version=29) {
    State s;defaults(s,1);std::set<std::string> fields;
    std::string key,model,id;int math=0,schema=0;
    while(f>>key){
        if(!fields.insert(key).second)throw std::runtime_error("Duplicate QFT view field");
        if(key=="model")f>>model;
        else if(key=="stable_id")f>>id;
        else if(key=="math_revision")f>>math;
        else if(key=="schema_revision")f>>schema;
        else if(key=="generation")f>>s.generation;
        else if(key=="anchor"){double a=0,b=0;f>>a>>b;s.c={a,b};}
        else if(key=="epsilon"){double v=0;f>>v;s.alpha.real(v);}
        else if(key=="q"){double v=0;f>>v;s.alpha.imag(v);}
        else if(key=="rho"){double v=0;f>>v;s.seed.real(v);}
        else if(key=="dt"){double v=0;f>>v;s.seed.imag(v);}
        else if(key=="iterations")f>>s.iterations;
        else if(key=="escape_radius")f>>s.spectralD;
        else if(key=="gain")f>>s.bands;
        else if(key=="matched_step")f>>s.method;
        else if(key=="continuous_memory")f>>s.orbitMode;
        else if(key=="memory_time")f>>s.spectralWeight;
        else if(key=="display_exposure")f>>s.displayExposure;
        else if(key=="preset")f>>s.preset;
        else if(key=="time_enabled"&&version>=20){int v=-1;f>>v;if(v<0||v>1)throw std::runtime_error("Invalid QFT time mode");s.qftTimeEnabled=v!=0;}
        else if(key=="elapsed_time"&&version>=20)f>>s.qftTime;
        else if(key=="time_rate"&&version>=20)f>>s.qftTimeRate;
        else if(key=="color_cycles"&&version>=21)f>>s.qftColorCycles;
        else if(key=="color_shift"&&version>=21)f>>s.qftColorShift;
        else if(key=="color_saturation"&&version>=21)f>>s.qftColorSaturation;
        else if(key=="color_gamma"&&version>=21)f>>s.qftColorGamma;
        else if(key=="color_black"&&version>=21)f>>s.qftColorBlack;
        else if(key=="color_white"&&version>=21)f>>s.qftColorWhite;
        else if(key=="drive_phase"&&version>=22)f>>s.qftDrivePhase;
        else if(key=="linear_gain"&&version>=22)f>>s.qftLinearGain;
        else if(key=="quadratic_gain"&&version>=22)f>>s.qftQuadraticGain;
        else if(key=="pole_gain"&&version>=22)f>>s.qftPoleGain;
        else if(key=="step_relaxation"&&version>=22)f>>s.qftStepRelaxation;
        else if(key=="increment_phase"&&version>=22)f>>s.qftIncrementPhase;
        else if(key=="source_gain"&&version>=24)f>>s.qftSourceGain;
        else if(key=="source_phase"&&version>=24)f>>s.qftSourcePhase;
        else if(key=="cubic_gain"&&version>=24)f>>s.qftCubicGain;
        else if(key=="cubic_phase"&&version>=24)f>>s.qftCubicPhase;
        else if(key=="conjugate_gain"&&version>=24)f>>s.qftConjugateGain;
        else if(key=="conjugate_phase"&&version>=24)f>>s.qftConjugatePhase;
        else if(key=="domain_rotation"&&version>=23)f>>s.qftDomainRotation;
        else if(key=="domain_scale"&&version>=23)f>>s.qftDomainScale;
        else if(key=="domain_aspect"&&version>=23)f>>s.qftDomainAspect;
        else if(key=="domain_shear"&&version>=23)f>>s.qftDomainShear;
        else if(key=="radial_power"&&version>=23)f>>s.qftRadialPower;
        else if(key=="angular_twist"&&version>=23)f>>s.qftAngularTwist;
        else if(key=="camera0"||key=="camera1"||key=="camera2"){
            auto& c=s.cameras[key.back()-'0'];f>>c.x>>c.y>>c.span;
        }else throw std::runtime_error("Unknown QFT view field");
        if(!f)throw std::runtime_error("Malformed QFT view field");
    }
    const int mathRevision=version==19?1:version<=21?2:version==22?3:version==23?4:version==24?5:version==25?6:version==26?7:version==27?8:version==28?9:10;
    const int schemaRevision=version==19?1:version==20?2:version==21?3:version==22?4:version==23?5:6;
    const std::size_t expected=version==19?21:version==20?24:version==21?30:version==22?36:version==23?42:48;
    if((version!=19&&version!=20&&version!=21&&version!=22&&version!=23&&version!=24&&version!=25&&version!=26&&version!=27&&version!=28&&version!=29)||fields.size()!=expected||
       model!="qft_phaseflow"||math!=mathRevision||schema!=schemaRevision||
       id!=stableId(s.generation)||!valid(s)||
       ((version<=27&&s.generation>45)||(version==28&&s.generation>55)))
       throw std::runtime_error("Invalid QFT version-19..29 view");
    return s;
}
} // namespace qftmain
