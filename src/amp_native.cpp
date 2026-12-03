// WORKFLOW[WF00] Worker entry: ../workflow/worker_entry.hpp; gate: workflow_check.cmd.
// Runner adjustments v0.2.0: scoped changes and validation are recorded in workflow/.
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include "amp_gpu.hpp"
#include "catalogue.hpp"
#include "self_tests.hpp"
#include "fresh_classic_tests.hpp"
#include "lab_tests.hpp"
#include "gpu_tests.hpp"
#include "focus_presets.hpp"
#include "focus_tests.hpp"
#include "cpu_optimisation_tests.hpp"
#include "render_worker_tests.hpp"
#include "performance_gpu_tests.hpp"
#include "shader_cache_tests.hpp"
#include "performance_benchmark.hpp"
#include "nse_gpu_benchmark.hpp"
#include "nse_b_gpu_shader_tests.hpp"
#include "engine_probe.hpp"
#include "engine_controls_tests.hpp"
#include "native_control_updates.hpp"
#include "native_control_updates_tests.hpp"
#include "stable_curvature_tests.hpp"
#include "stable_curvature_gpu_tests.hpp"
#include "background_gpu.hpp"
#include "rh_branch_extension_tests.hpp"
#include "rh_branch_gpu_tests.hpp"
#include "new_structure_tests.hpp"
#include "new_structure_gpu_tests.hpp"
#include "frk_extra_tests.hpp"
#include "eighty_tests.hpp"
#include "qqrh_hilbert_tests.hpp"
#include "qqrh_hilbert_gpu_tests.hpp"
#include "performance_config.hpp"
#include "performance_config_tests.hpp"
#include "render_profile.hpp"
#include "../tests/render_profile_tests.hpp"
#include "output_quality.hpp"
#include "output_quality_tests.hpp"
#include "audio_bridge.h"
#include "audio_signal_tests.h"
#include "audio_circle.hpp"
#include "audio_circle_tests.hpp"
#include "audio_circle_cache.hpp"
#include "audio_circle_cache_tests.hpp"
#include "slider_circle.hpp"
#include "slider_circle_tests.hpp"
#include "audio_frame_cache.hpp"
#include "qft_prerender.hpp"
#include "gpu_cache_plan.hpp"
#include "gpu_cache_plan_tests.hpp"
#include "gpu_frame_presenter.hpp"
#include "prerender_batch.hpp"
#include "prerender_batch_tests.hpp"
#include "audio_frame_cache_tests.hpp"
#include "visual_sonification.hpp"
#include "visual_sonification_tests.hpp"
#include "qft_native.hpp"
#include "../tests/qft_weyl_tests.hpp"
#include "../tests/qft_phase_tests.hpp"
#include "../tests/qft_five_tests.hpp"
#include "../tests/qft_gravity_tests.hpp"
#include "../tests/qft_gravity_ten_tests.hpp"
#include "../tests/qft_quantum_geometry_tests.hpp"
#include "../tests/qft_geometry_new_ten_tests.hpp"
#include "../tests/qft_subcritical_ten_tests.hpp"
#include "../tests/qft_subcritical_next_tests.hpp"
#include "../tests/qft_gpu_tests.hpp"
#include "../tests/qft_field_tests.hpp"
#include "../tests/qft_main_tests.hpp"
#include "../tests/qft_time_tests.hpp"
#include "../tests/qft_prerender_tests.hpp"
#include <algorithm>
#include <chrono>
#include <commdlg.h>
#include <condition_variable>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <shellapi.h>
#include <windowsx.h>

using namespace amp;
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;
static constexpr UINT FRAME = WM_APP + 1, NOTICE = WM_APP + 2, RENDER_DONE = WM_APP + 3,
    GPU_READY = WM_APP + 4, NSE_B_GPU_READY = WM_APP + 5;
static constexpr UINT_PTR INTERACTION_TIMER = 0x5248;
static constexpr UINT_PTR AUDIO_TIMER = 0x4155;
static constexpr UINT_PTR BATCH_TIMER = 0x4250;
static constexpr UINT_PTR QFT_TIME_TIMER = 0x5146;
static const wchar_t *title = L"FRAKTALFAKTUR / Native Catalogue 506 / QFT Phaseflow";
static std::string num(double x, int precision = 4) {
    std::ostringstream o;
    o << std::setprecision(precision) << std::fixed << x;
    return o.str();
}
static std::string complexText(C z) {
    return num(z.real()) + (z.imag() < 0 ? " - " : " + ") + num(std::abs(z.imag())) + "i";
}
static const char *masterTitle(int generation) {
    return rhfresh::registry()[std::clamp(generation,1,rhfresh::CandidateCount)-1].name;
}
static void masterModelMetadata(std::ostream &f,const rhmaster::Model *model,C c) {
    if(!model) {f << "RH fresh candidate model: unavailable\n";return;}
    f << "Model: " << masterTitle(model->generation)
      << "\nModel status: " << model->statusText
      << "\nTheta Taylor truncation N: " << model->N
      << "\nNormalized radius R: " << model->x
      << "\nPhysical angular radius r: " << 200*model->x
      << "\nLevel: " << model->level
      << "\nRadius scale b: " << model->b
      << "\nShift h: " << model->h
      << "\nFeedback lambda: " << model->lambda
      << "\nFeedback lambda.real: " << model->lambda.real()
      << "\nFeedback lambda.imag: " << model->lambda.imag()
      << "\nTheta carrier degree: " << model->degree
      << "\nSelected c: " << c
      << "\nCarrier and feedback: " << rhmaster::formula(model->generation)
      << "\nCoordinate: y=b*z+h; T(y)=Theta_N(200y)/Theta(0)."
      << "\nClassic reference update: z <- z^2+c-lambda*F/(b*dF/dy)"
      << "\nMagnitude cutoff |z|>16 is a display cutoff, not a proved escape radius."
      << "\nThe map uses a finite Theta Taylor approximation and rational feedback.\n"
      << "The c portrait follows the single fixed seed z0=0 for each c at the selected lambda.\n"
      << "The lambda portrait follows the single fixed seed z0=0 for each complex lambda at the selected c.\n"
      << "Lambda=1 is a coordinate reference, not an assumed transition.\n"
      << "Detected finite periods are numerical recurrence observations, not certified cycles.\n"
      << "Finite iteration limits and numerical limits are separate unresolved outcomes.\n"
      << "Neither Julia membership, connectedness nor an RH certificate is inferred.\n";
    const auto &e=model->experiment;
    f << "Lab map: " << e.map << " / " << rhmaster::mapName(e.map)
      << "\nLab chart: " << e.chart << " / " << rhmaster::chartName(e.chart)
      << "\nLab coloring: " << e.coloring << " / " << rhmaster::colouringName(e.coloring)
      << "\nLab host power: " << e.power
      << "\nLab feedback gain: " << e.gain
      << "\nLab relaxation: " << e.relaxation
      << "\nLab memory: " << e.memory
      << "\nLab twist (radians; maps 9 / 11): " << e.twist
      << "\nLab conjugate blend (maps 10 / 11): " << e.blend
      << "\nLab trap radius: " << e.trapRadius
      << "\nLab trap angle: " << e.trapAngle
      << "\nLab exposure: " << e.exposure
      << "\nLab color frequency: " << e.frequency
      << "\nCharts transform Julia pixels only; c and lambda parameter planes retain their original coordinates.\n";
}
static std::string masterOrbitSummary(const rhmaster::Result &result) {
    std::string summary=rhmaster::statusName(result.status);
    if(result.detectedPeriod>0)
        summary+=" / finite-tail near-period "+std::to_string(result.detectedPeriod)+
            " ("+std::to_string(result.periodRepeats)+" repeats; residual="+num(result.periodResidual,10)+")";
    return summary;
}
static void directQqrhModelMetadata(std::ostream &f,const qqrhdirect::Model *model,C c) {
    if(!model) {f << "Direct QQRH model: unavailable\n";return;}
    f << "Model: " << qqrhTitle(model->generation) << " / direct"
      << "\nModel status: " << model->statusText
      << "\nModel description: " << model->description
      << "\nCarrier polynomial degree (not full rational-map degree): " << model->degree
      << "\nActual carrier and direct update: " << qqrhDirectFormula(model->generation)
      << "\nTheta Taylor truncation N: " << model->N
      << "\nAngular x: " << model->x << (model->generation==1 || model->generation==6 ? " (unused by curvature)" : "")
      << "\nRadius scale b: " << model->b << "\nShift h: " << model->h
      << "\nFixed complex eta: " << model->eta
      << "\nFixed eta.real: " << model->eta.real() << "\nFixed eta.imag: " << model->eta.imag()
      << "\nMoving-boundary slope m: " << model->slope << (model->generation==5 ? "" : " (unused by this channel)")
      << "\nSelected c: " << c
      << "\nThe c portrait follows z0=0 at each pixel c; the Julia view follows pixel z0 at selected c."
      << "\nMagnitude |z|>16 is a display cutoff, not a proved escape radius."
      << "\nDetected finite periods are numerical recurrence observations, not certified stable cycles."
      << "\nFinite iteration limits and numerical limits are distinct unresolved outcomes."
      << "\nReal-variable positivity certificates do not certify these complex orbits, Julia membership or RH.\n";
    if(model->generation==6)
        f << "Scale kappa: " << model->scale
          << "\nScale-ratio curvature: K_k(y)=k*C_H(k*y)-C_H(y), C_H(y)=-d_y[y*H'(y)/H(y)], H(y)=T(-y)."
          << "\nDirect update: Q=c+eta*[K_k(b*z+h)-K_k(h)]."
          << "\nKappa=1 gives exactly Q=c; kappa=2 is the dyadic case.\n";
}
static const char *legacyMetricTitle(int metric) {
    if(metric==5)return "lyap / finite separation";
    if(metric==7)return "twin / finite separation";
    return bkqrlambda::metricName(metric);
}
static void legacyLambdaMetadata(std::ostream &f,const State &s) {
    const auto settings=bkqrSettings(s);
    if(s.family==23) {
        f << "Model: BKQR lambda wrapper connected to " << qqrhTitle(s.generation)
          << "\nActual carrier and host formula: " << qqrhFormula(s.generation)
          << "\nInner host strength eta: " << s.alpha
          << "\nInner eta.real: " << s.alpha.real() << "\nInner eta.imag: " << s.alpha.imag()
          << "\nOuter lambda: pixel coordinate, independent of eta"
          << "\nTheta Taylor truncation N: " << (8<<s.method)
          << "\nAngular x: " << s.seed.real() << (s.generation==1 ? " (unused by curvature host)" : "")
          << "\nRadius scale b: " << s.seed.imag() << "\nShift h: " << s.spectralD
          << "\nMoving-boundary slope m: " << s.qqrhSlope << (s.generation==5 ? "" : " (unused by this channel)")
          << "\nHost convention: " << (s.generation<=2 ? "Q_j=c+eta*(response_j(b*z+h)-response_j(h)); eta=0 gives the constant host c."
                                                       : "Q_j=z^2+c+eta*Phi_j(z); eta=0 gives the quadratic host z^2+c.")
          << "\nAt outer lambda=0 the update is Q_j. Forced SUB at lambda=1 is identity; GREEDY freezes only on its selected SUB branch for finite Q_j."
          << "\nReal-variable positivity certificates do not certify the complex host orbits or the sampled lambda portrait."
          << "\nThese truncated numerical hosts and ensemble diagnostics do not establish RH.\n";
    } else if(s.family==22) {
        f << "Model: BKQR lambda wrapper connected to " << masterTitle(s.generation)
          << "\nHost Q_j(z): z^2+c+eta*response_j(z)"
          << "\nInner host strength eta: " << s.alpha
          << "\nInner eta.real: " << s.alpha.real() << "\nInner eta.imag: " << s.alpha.imag()
          << "\nOuter lambda: pixel coordinate, independent of eta"
          << "\nTheta Taylor truncation N: " << (8<<s.method)
          << "\nAngular x: " << (s.generation==3 ? -1. : s.seed.real())
          << "\nRadius scale b: " << s.seed.imag() << "\nShift h: " << s.spectralD
          << "\nResponse: -F/(b*dF/dy), y=b*z+h; removable factors cancelled polynomially."
          << "\nBoundary carrier: B_N(y)=A_N(y,-1)."
          << "\nCarrier F: " << (s.generation==1 ? "A_N(y,x)/y" : s.generation==2 ? "(A_N(y,x)-B_N(y))/(y^2*(x+1))" : "B_N(y)/y, B_N(y)=A_N(y,-1)")
          << "\nAt outer lambda=0 the update is Q_j. Forced SUB at lambda=1 is the identity (including its continuous pole extension)."
          << "\nGREEDY at lambda=1 freezes only where Q_j is finite and the SUB branch is chosen; it is not universal collapse."
          << "\nThese finite RH-host approximations and wrapper diagnostics are not RH certificates.\n";
    } else {
        f << "Model: original BKQR lambda map\n"
          << "Host: " << bkqrlambda::hostName(settings.host) << "\nHost power: " << settings.power << '\n';
    }
    f << "Branch policy: " << bkqrlambda::branchName(settings.branch)
      << "\nLambda coordinates: " << bkqrlambda::couplingName(settings.coupling)
      << "\nHost parameter c: " << settings.c
      << "\nStep budget: " << settings.iterations
      << "\nSampling quality: " << settings.quality
      << "\nPrecision preset: " << bkqrlambda::precisionName(settings.precision)
      << " (grid/seed budget; CPU double arithmetic)"
      << "\nRequested grid side: " << bkqrlambda::gridSize(settings)
      << "\nInitial seeds per grid point: " << bkqrlambda::seedCount(settings)
      << "\nMetric: " << bkqrlambda::metricName(settings.metric)
      << "\nUpdate: z_next=z+(1+sigma*H(lambda))*(Q(z)-z)."
      << "\nCoordinate H(lambda): " << (settings.coupling==0 ? "lambda" : settings.coupling==1 ? "4*lambda/(1+lambda)^2" : "2*lambda/(1+lambda)")
      << "\nBranch sigma: " << (settings.branch==0 ? "-1 if Re(Q(z)*conj(Q(z)-z))>0; otherwise +1" : settings.branch==1 ? "-1" : "+1")
      << "\nCoordinate display: centered square; equal x/y scales; lambda plane only."
      << "\nCandidate is a gradient of sampled statistics, not a certified phase boundary."
      << "\nLyap and twin use the same finite, unrenormalized shadow-separation metric, not a rigorous Lyapunov exponent."
      << "\nEscape retains the legacy finite/numerical stop test; survival is the normalized executed-step count."
      << "\nFinite ensemble statistics, step budgets, and numerical limits do not certify infinite-time behavior.\n";
}
static const char *riemannTitle(int generation) {
    static const char *names[]={"", "RH / finite moment witness nodes", "RH / cubic pullback basins",
        "RH / reciprocal cubic sheets", "RH / orthogonal pencil", "RH / mirrored moment kernel",
        "RH / Jacobi closure", "RH / Joukowski pencil"};
    return names[std::clamp(generation,1,7)];
}
static void riemannModelMetadata(std::ostream &f,const riemann::Model *model) {
    if(!model) {f << "RH model: unavailable\n";return;}
    const auto previous=f.precision();
    f << std::setprecision(std::numeric_limits<long double>::max_digits10)
      << "Model: " << model->description << "\nModel status: " << model->statusText
      << "\nCoefficient provenance: " << model->coefficientOrigin
      << "\nPolynomial degree: " << model->degree << "\nMaximum relative moment residual: " << model->maxMomentResidual << '\n';
    auto values=[&](const char *name,const auto &list) {
        f << name << ':';
        for(const auto &v:list) f << ' ' << v;
        f << '\n';
    };
    values("Frozen source moments",model->moments);
    values("Witness nodes q",model->nodes);
    values("Moment weights",model->weights);
    values("Ordinary weights",model->ordinaryWeights);
    if(model->generation>=4) {
        f << "Standardization mean mu: " << model->standardizedMean
          << "\nStandardization scale sigma: " << model->standardizedScale
          << "\nStandardized skew b=E[t^3]: " << model->standardizedSkew
          << "\nStandardized H h=E[t^4]-b^2-1: " << model->standardizedH
          << "\nCoordinate: " << (model->generation==7 ? "Joukowski variable z, t=(z+1/z)/2, t=(q-mu)/sigma"
                                                       : "z=(q-mu)/sigma")
          << "\nPolynomial inputs: five fixed moments c0..c4; independent of the witness anchor.\n";
        if(model->generation==6)
            f << "Jacobi closure: terminal diagonal is set to zero; it is an explicit finite closure choice.\n";
        if(model->generation==7)
            f << "The cleared Joukowski expression is a degree-eight polynomial, including at z=0.\n";
    }
    f << "Residual=max_n |sum_j W_j q_j^(n+1)-c_n|/|c_n| for the stored finite moments.\n"
      << "See RIEMANN_WITNESS_MATHEMATICS.txt for source and construction details.\n"
      << "Coefficients are constructed numerically from the bundled finite RH-branch moment data.\n"
      << "The finite witness and its basin geometry do not establish the infinite RH binding.\n";
    f.precision(previous);
}
static void quotientModelMetadata(std::ostream &f,const momentquotient::Model *model,C c) {
    if(!model) {f << "RH quotient model: unavailable\n";return;}
    f << "Model: " << model->description << "\nModel status: " << model->statusText
      << "\nIteration: f_c(z)=lambda*(z-b-1/z)+c"
      << "\nb=E[t^3]: " << model->b << "\nh=E[t^4]-b^2-1: " << model->h
      << "\nlambda=1/sqrt(h): " << model->lambda
      << "\nInfinity multiplier (local coordinate 1/z): " << model->infinityMultiplier
      << "\nCritical points: +i, -i\nPole: 0 -> infinity\nInfinity: fixed"
      << "\nSelected c: " << c << "\nEscape radius for selected c: " << model->escapeRadius(c) << '\n';
    f << "BEGIN FIXED MOMENT SOURCE (not the iterated map)\n";
    riemannModelMetadata(f,model->source.get());
    f << "END FIXED MOMENT SOURCE\n";
}
static void tripleModelMetadata(std::ostream &f,const momenttriple::Model *model,C c) {
    if(!model) {f << "RH triple model: unavailable\n";return;}
    f << "Model: " << model->description << "\nModel status: " << model->statusText
      << "\nIteration: " << momenttriple::formula(model->generation)
      << "\nb=E[t^3]: " << model->b << "\nh=E[t^4]-b^2-1: " << model->h
      << "\nA=1+h+b^2/3: " << model->A << "\na=1+b^2/4: " << model->a
      << "\neta=sqrt(h): " << model->eta
      << "\nDegree (absolute for anti-map): " << model->degree
      << "\nPower at infinity: " << model->infinityPower
      << "\nSelected c: " << c << "\nEscape radius for selected c: " << model->escapeRadius(c)
      << "\nStep unit: " << (model->generation==2 ? "one full return / two alternating quadratic updates" : "one map update")
      << "\nFinite critical points, ordered for atlas bits:\n";
    const auto starts=model->criticalPoints(c);
    for(size_t k=0;k<starts.size();++k)f << k << ": " << starts[k] << '\n';
    f << "Infinity: fixed and superattracting; always in its own basin.\n";
    if(model->generation==3)f << "Pole: 0 -> infinity.\n";
    if(model->generation==1)f << "Antiholomorphic update; Julia set understood via its holomorphic second iterate.\n";
    f << "BEGIN FIXED MOMENT SOURCE (not the iterated map)\n";
    riemannModelMetadata(f,model->source.get());
    f << "END FIXED MOMENT SOURCE\n";
}
static const char *projectTitle(int generation) {
    static const char *names[]={"", "GRH / completed-pair polynomial model", "PI / actual-digit discrepancy basins",
        "NSE / diffusing spectral-energy basins", "COLLATZ / entire two-step dynamics", "P_c(d,q) / critical-dimension basins"};
    return names[std::clamp(generation,1,5)];
}
static std::string periodText(int p) { return p ? std::to_string(p) : "unresolved"; }
static std::string stamp() {
    SYSTEMTIME t;
    GetLocalTime(&t);
    char s[64];
    std::snprintf(s, sizeof s, "%04u%02u%02u_%02u%02u%02u_%03u", t.wYear, t.wMonth, t.wDay, t.wHour,
                  t.wMinute, t.wSecond, t.wMilliseconds);
    return s;
}
// Family 26 keeps the original native State/view contract with explicit roles.
// Each pixel initializes an independent finite map; no particle state is stored.
static qft::PhaseSettings qftUiSettings(const State& s) {
    return qftmain::phaseSettings(s);
}
static const char* qftUiTitle(int generation) {
    static const char* const names[]={"Finite portrait","Pole proximity","Memory magnitude","Memory phase lag","Finite-time sensitivity","Orbital winding",
        "Echo-memory torque","Kick interference","Four-kick recurrence","Finite path action",
        "Spin-2 graviton shear","Tidal energy proxy","Quantum-metric phase lock",
        "Memory-curvature coupling","Polarization transport","Pullback metric shear",
        "Metric trace perturbation","Oriented area defect","Fierz-Pauli density",
        "TT radiation projection","Helicity current","Covariant helicity drift",
        "TT wave residual","Memory-geometry slip","BKQR q-dressing response",
        "Jacobian-channel coherence","Bloch polar defect","Fubini-Study speed",
        "Pancharatnam transport","Bargmann curvature","GR-QM clock defect",
        "Clock visibility loss","Relative clock holonomy","Memory fidelity defect",
        "Bloch geodesic acceleration", "Berry plaquette", "Fisher curvature",
        "Spin-2 caustic vortex", "Projective monodromy", "Memory torsion",
        "SU(2) commutator", "Cubic chirality", "Triple-clock frustration",
        "Retarded spin-2 resonance", "Spectral scale excision",
        "Local contraction", "Uniform gain envelope", "Finite Lyapunov budget", "Two-step tangent cocycle", "Area compression", "Stable singular direction", "Echo coupled small gain", "Resolvent susceptibility", "Orbit increment decay", "Projective drift gate", "Schur spectral disk", "Quadratic Lyapunov", "Optimized Echo bound", "Two-step Echo gain", "Beltrami distortion", "Half-relaxed stability", "Two-axis secant", "Radial decay", "Memory alignment", "Half-step consistency"};
    static_assert(sizeof(names)/sizeof(names[0])==qftmain::FieldCount,
        "QFT native UI titles must cover every catalogue generation");
    return names[std::clamp(generation,1,qftmain::FieldCount)-1];
}
static void metadata(const fs::path &p, const State &s, int w, int h, int samples,
                     const std::string &backend, const quantum::Stats *stats = nullptr,
                     const spherical::Stats *sphereStats = nullptr,
                     const spin::Stats *spinStats = nullptr,
                     const projects::Model *projectModel = nullptr,
                     const riemann::Model *riemannModel = nullptr,
                     const momentcubic::Model *cubicModel = nullptr,
                     const momentquotient::Model *quotientModel = nullptr,
                     const momenttriple::Model *tripleModel = nullptr,
                     const rhmaster::Model *masterModel = nullptr,
                     const qqrhdirect::Model *qqrhDirectModel = nullptr) {
    if(s.family==26) {
        const auto q=qftUiSettings(s);const auto& cam=s.cameras[0];
        std::ofstream f(fs::path(p.wstring()+L".txt"));
        f<<std::setprecision(17)<<"FRAKTALFAKTUR / native finite QFT phaseflow field\n"
         <<"Family: 26\nStable ID: "<<qftmain::stableId(s.generation)<<"\nMath revision: 7\nSchema revision: 6\nGeneration: "<<s.generation<<"\nObservable: "<<qftUiTitle(s.generation)
         <<"\nBackend: "<<backend<<"\nImage: "<<w<<" x "<<h<<"\nSample grid: "<<samples<<" x "<<samples
         <<"\nLeft: adaptive g=z-z0\nRight: echo m_next=rho*m+(1-rho)*(z-z0), g=m_next\n"
         <<"F_eta(z,g)=[z+eta*sqrt(1-q)*g-eta*sqrt(q)/sqrt(1-q*q)*conj(g)*z*z]/[1-eta*conj(g)*z/sqrt(1-q)]\n"
         <<"Initial coordinate: pixel label; optional domain shaping is applied around the anchor\n"
         <<"Initial z: transformed coordinate\nInitial m: transformed coordinate-z0\nAnchor: "<<q.anchor
         <<"\nepsilon: "<<q.epsilon<<"\nq: "<<q.q<<"\nN: "<<q.iterations<<"\nrho: "<<q.rho
         <<"\ndt: "<<q.dt<<"\nEscape radius: "<<q.escapeRadius<<"\nMemory time T: "<<q.memoryTime
         <<"\nScaled-step mode: "<<q.matchedStep<<"\nContinuous-memory mode: "<<q.continuousMemory
         <<"\nTime enabled: "<<s.qftTimeEnabled<<"\nElapsed field time: "<<s.qftTime
         <<"\nTime cursor range: 0..120 seconds (elapsed field time)"
         <<"\nStatic iteration interval N*dt: "<<q.iterations*q.dt
         <<"\nPlayback rate (field units/s): "<<s.qftTimeRate
         <<"\nTime law: t=k*dt+h; k full kicks eta=epsilon*dt, optional final eta=epsilon*h.\n"
         <<"Time memory: rho^(h/dt) or exp(-h/T); each frame restarts z=pixel,m=pixel-anchor.\n"
         <<"\nDisplay gain: "<<s.bands<<"\nImage exposure: "<<s.displayExposure
         <<"\nHue cycles: "<<s.qftColorCycles<<"\nHue rotation radians: "<<s.qftColorShift
         <<"\nSaturation scale: "<<s.qftColorSaturation<<"\nValue gamma: "<<s.qftColorGamma
         <<"\nBlack point: "<<s.qftColorBlack<<"\nWhite point: "<<s.qftColorWhite
         <<"\nDrive phase: "<<s.qftDrivePhase<<"\nLinear kick gain: "<<s.qftLinearGain
         <<"\nQuadratic kick gain: "<<s.qftQuadraticGain<<"\nPole coupling gain: "<<s.qftPoleGain
         <<"\nStep relaxation: "<<s.qftStepRelaxation<<"\nIncrement phase: "<<s.qftIncrementPhase
         <<"\nSource channel gain: "<<s.qftSourceGain<<"\nSource channel phase: "<<s.qftSourcePhase
         <<"\nCubic channel gain: "<<s.qftCubicGain<<"\nCubic channel phase: "<<s.qftCubicPhase
         <<"\nConjugate channel gain: "<<s.qftConjugateGain<<"\nConjugate channel phase: "<<s.qftConjugatePhase
         <<"\nDomain rotation radians: "<<s.qftDomainRotation<<"\nDomain scale: "<<s.qftDomainScale
         <<"\nDomain aspect: "<<s.qftDomainAspect<<"\nDomain shear: "<<s.qftDomainShear
         <<"\nRadial power: "<<s.qftRadialPower<<"\nAngular twist: "<<s.qftAngularTwist
         <<"\nKick shaping: g_theta=exp(i*drive_phase)g; F=z+relax*exp(i*increment_phase)*(quotient-z)."
         <<"\nOperator channels: numerator += eta*(S*exp(i*phiS)+C*exp(i*phiC)*z^3+A*exp(i*phiA)*conj(z))."
         <<"\nDomain shaping: rotate/scale/aspect/shear around anchor, then radial power and angular twist."
         <<"\nDisplay-grading status: post-render only; finite map and time law unchanged"
         <<"\nCamera centre: "<<cam.x<<' '<<cam.y<<"\nPer-panel horizontal span: "<<cam.span
         <<"\nParticles: absent\nTrajectories: absent\nFinite-budget numerical field; no asymptotic claim.\n";
        if(s.generation>=11)
            f<<"QFT-GR status: spin-2 Wirtinger/Jacobian diagnostics inspired by linearized gravity; "
               "not an Einstein-equation solution, quantum-gravity theory, or physical graviton prediction.\n";
        if(!f)throw std::runtime_error("Cannot write QFT phaseflow metadata");
        writeView(p.wstring()+L".view",s);return;
    }
    if(s.family==25) {
        std::ofstream f(fs::path(p.wstring()+L".txt"));
        f << std::setprecision(17) << "Image exposure: " << s.displayExposure << "\n";
        if(!f)throw std::runtime_error("Cannot write new fractal metadata");
        const auto &camera=s.cameras[s.plane];
        const auto &entry=frk_extra::extra_catalogue[std::clamp(s.generation,1,frk_extra::driver_count)-1];
        f << std::setprecision(17) << "FRAKTALFAKTUR RH Lab GPU 1.8.6 / integrated additions\n"
          << "Driver: " << entry.driver_id << " / " << entry.label << '\n'
          << formula(s) << "\nPlane: " << (s.generation==296 ? "complex lambda / selected c / fixed seed" : s.generation>=221 && s.generation<221+frk_extra::gauge_count ? "direct finite gauge-model field" : s.generation==153 ? (s.plane==0 ? "complex tau / one critical orbit" : "initial state / real tau") : s.generation==157 ? "complex c / fixed seed z0=0" : s.generation==161 ? "complex z / selected initial w" : s.generation==162 ? (s.plane==0 ? "complex c / critical orbit +c" : "initial state / selected c") : s.generation==98 ? "parameter p / seed z0=selected c" : s.generation==71 ? "parameter w / fixed seed z0=0" : s.generation==85 ? "spectral parameter E" : s.generation==51 ? "parameter w / fixed seed z0=0" : s.generation==65 ? "spectral parameter E" : s.generation==34 ? "parameter w / one critical orbit" : (s.generation==41 || s.generation==44) ? "spectral parameter E" : s.plane==0 ? "parameter c" : "initial state z")
          << "\nCamera: " << camera.x << ' ' << camera.y << ' ' << camera.span
          << "\nSelected c: " << s.c << "\nReal lambda/parameter: " << s.alpha.real() << (s.generation>=221 && s.generation<221+frk_extra::gauge_count ? std::string("\nDepth N: ")+std::to_string(int(s.alpha.imag()))+(frk_extra::gauge_uses_lambda(s.generation-221)?std::string("\nRaw log10(B): ")+std::to_string(s.alpha.real()):std::string{}) : s.generation>=173 && s.generation<=220 && frk_extra::a48_uses_aux(s.generation-173) ? std::string("\n") + frk_extra::a48_aux_name(s.generation-173) + ": " + std::to_string(s.alpha.imag()) : s.generation==172 ? "\nHeat time: " + std::to_string(s.alpha.imag()) : s.generation==168 ? "\nInterpolation degree: " + std::to_string(int(s.alpha.imag())) : std::string{})
          << "\nSize: " << w << 'x' << h << "\nSamples per axis: " << samples
          << "\nIterations: " << s.iterations << "\nPalette: " << s.palette
          << "\nBackend: " << backend
          << "\nNonescape and finite-time root convergence are numerical observations; no theorem is certified.\n";
        f << "Hue shift: " << s.hue << "\nColor contrast: " << s.bands << '\n';
        if(s.generation>=229 && s.generation<229+frk_extra::nse_b_ten_count)
            f << "Fourier decay t: " << s.alpha.imag() << "\nParameter-plane seed: " << (s.generation>=237 ? "0.6 + 0.2 i" : "0") << '\n';
        if(s.generation>=239 && s.generation<239+frk_extra::nse_b_next_count)
            f << nse_b_next::specs[s.generation-239].aux_name << ": " << s.alpha.imag() << '\n';
        if(s.generation>=249 && s.generation<249+frk_extra::torus_cross_count)
            f << "Second kick delta: " << s.seed.real() << '\n' << torus_cross_ten::specs[s.generation-249].aux_name << ": " << s.alpha.imag() << '\n';
        if(s.generation>=279 && s.generation<279+frk_extra::broad_count) {
            const auto& spec=frk_extra::broad_spec(s.generation-279);
            const bool clown=s.generation>=309 && s.generation<309+clown_thirty::count;
            if((!clown && !(s.generation>=344 && s.generation<344+cf2_thirty::count) && !(s.generation>=374 && s.generation<374+cf3_fifty::count)) || spec.uses_aux)f << spec.aux_name << ": " << s.alpha.imag() << '\n';
        }
        if(s.generation>=339 && s.generation<339+a_dagger_five::count) {
            f << "Selected gamma: " << s.c << "\nLambda scan: " << s.alpha.real()
              << "\nParameter-plane seed: 0.37 + 0.19 i\n"
              << "Companion state resets per pixel/frame; CPU double evaluation.\n";
        }
        if(s.generation>=259 && s.generation<259+frk_extra::id20_count) {
            const int i=s.generation-259;
            f << (i<4?"Resonance detuning: ":"Kick gamma: ") << s.alpha.real() << '\n'
              << (i<10?"Detail log2 gain: ":"Second kick delta: ") << s.seed.real() << '\n'
              << frk_extra::id20_spec(i).aux_name << ": " << s.alpha.imag() << '\n';
            if(i<4) {
                const auto prepared=id20_a::prepare(i,s.alpha.real(),s.seed.real(),s.alpha.imag());
                if(prepared.valid)f << "Effective kick gamma: " << prepared.gamma << '\n';
            }
        }
        if(s.generation>=173 && s.generation<=220 && frk_extra::a48_uses_cutoff(s.generation-173))
            f << "Numerical cutoff radius: " << amp::a48_cutoff(s.spectralD) << '\n';
        if((s.generation>=221 && s.generation<=223) || s.generation==226) {
            double a=2.,b=3.;
            if(gauge_new::branch_amplitudes(s.c,a,b)) f << "Branch amplitudes a, b: " << a << ", " << b << '\n';
            else f << "Branch amplitudes: invalid encoded values\n";
            if(s.generation<=223)f << "Optical phase offsets: " << s.seed << '\n';
        }
        if(s.generation>=9 && s.generation<=14) f << "Finite Hardy model: N=12 (13 components)\nScaled radius R: "
          << s.alpha.real() << "\nPhysical Theta radius r=200R: " << 200.*s.alpha.real()
          << "\nData: original theta_coefficients.hpp, floating-point b_n=200^n*a_n/a_0\n"
          << "Model: normalized v_n=b_n*R^n; c_k=<B^k*v,v>. No full-function tail bound.\n";
        if(!f)throw std::runtime_error("New fractal metadata write failed");
        writeView(p.wstring()+L".view",s);return;
    }
    if(s.family==24) {
        std::ofstream f(fs::path(p.wstring()+L".txt"));
        f << std::setprecision(17) << "Image exposure: " << s.displayExposure << "\n";
        if(!f)throw std::runtime_error("Cannot write direct QQRH metadata");
        const auto &v=s.cameras[s.plane];
        f << std::setprecision(17) << "FRAKTALFAKTUR Native Catalogue 0.24.0\n"
          << qqrhTitle(s.generation) << " / direct\n" << qqrhDirectFormula(s.generation)
          << "\nPlane: " << (s.plane==0 ? "parameter c / fixed seed z0=0 / fixed complex eta" : "initial state z / selected c / fixed complex eta")
          << "\nCamera: " << v.x << ' ' << v.y << ' ' << v.span
          << "\nSize: " << w << 'x' << h << "\nSamples per axis: " << samples
          << "\nIteration budget: " << s.iterations << "\nBackend: " << backend
          << "\nPalette: " << s.palette << "\nHue/bands: " << s.hue << ' ' << s.bands << '\n';
        directQqrhModelMetadata(f,qqrhDirectModel,s.c);
        if(!f)throw std::runtime_error("Direct QQRH metadata write failed");
        writeView(p.wstring()+L".view",s);return;
    }
    if(s.family==21 || s.family==22 || s.family==23) {
        std::ofstream f(fs::path(p.wstring()+L".txt"));
        f << std::setprecision(17) << "Image exposure: " << s.displayExposure << "\n";
        if(!f) throw std::runtime_error("Cannot write BKQR lambda-map metadata");
        const auto &v=s.cameras[2];
        f << std::setprecision(17) << "FRAKTALFAKTUR Native Catalogue 0.24.0\n"
          << formula(s) << "\nPlane: " << (s.family==23 ? "BKQR outer complex lambda / QQ-RH host" : s.family==22 ? "BKQR outer complex lambda / RH host" : "original BKQR complex lambda map")
          << "\nCamera centre/span: " << v.x << ' ' << v.y << ' ' << v.span
          << "\nLambda real bounds: " << v.x-v.span/2 << ' ' << v.x+v.span/2
          << "\nLambda imaginary bounds: " << v.y-v.span/2 << ' ' << v.y+v.span/2
          << "\nCanvas size: " << w << 'x' << h << "\nSquare display side: " << std::min(w,h)
          << "\nCanvas projection: nearest finite-grid sample; a larger canvas does not add grid samples."
          << "\nBackend: " << backend << '\n';
        legacyLambdaMetadata(f,s);
        if(!f) throw std::runtime_error("BKQR lambda-map metadata write failed");
        writeView(p.wstring()+L".view",s);return;
    }
    if(s.family==20) {
        std::ofstream f(fs::path(p.wstring()+L".txt"));
        f << std::setprecision(17) << "Image exposure: " << s.displayExposure << "\n";
        if(!f) throw std::runtime_error("Cannot write RH fresh candidate metadata");
        const auto &v=s.cameras[s.plane];
        f << std::setprecision(17) << "FRAKTALFAKTUR RH Lab GPU 1.8.0\n"
          << masterTitle(s.generation) << '\n' << formula(s)
          << "\nPlane: " << (s.plane==0 ? "parameter c / fixed seed z0=0 / selected complex lambda" :
                               s.plane==2 ? "complex lambda / fixed seed z0=0 / selected c" : "initial state z / selected c and complex lambda")
          << "\nCamera: " << v.x << ' ' << v.y << ' ' << v.span
          << "\nSize: " << w << 'x' << h << "\nSamples per axis: " << samples
          << "\nIteration budget: " << s.iterations << "\nBackend: " << backend
          << "\nPalette: " << s.palette << "\nHue/bands: " << s.hue << ' ' << s.bands << '\n';
        masterModelMetadata(f,masterModel,s.c);
        if(!f)throw std::runtime_error("RH fresh candidate metadata write failed");
        writeView(p.wstring()+L".view",s);return;
    }
    if(s.family==19) {
        std::ofstream f(fs::path(p.wstring()+L".txt"));
        f << std::setprecision(17) << "Image exposure: " << s.displayExposure << "\n";
        if(!f) throw std::runtime_error("Cannot write RH three-way metadata");
        const auto &v=s.cameras[s.plane];
        f << std::setprecision(17) << "FRAKTALFAKTUR Native Catalogue 0.24.0\n"
          << momenttriple::title(s.generation) << '\n' << formula(s)
          << "\nPlane: " << (s.plane==0 ? "parameter c / all finite critical orbits" : "initial state z / infinity-basin diagnostics")
          << "\nCamera: " << v.x << ' ' << v.y << ' ' << v.span
          << "\nSize: " << w << 'x' << h << "\nSamples per axis: " << samples
          << "\nIteration budget: " << s.iterations << "\nBackend: " << backend
          << "\nPalette: " << s.palette << "\nHue/bands: " << s.hue << ' ' << s.bands << '\n';
        tripleModelMetadata(f,tripleModel,s.c);
        f << "Each atlas pixel uses its own c, critical starts and escape radius.\n"
          << "Palette 0 hue encodes the escaped-critical subset; dark means none observed escaping.\n"
          << "Finite nonescape is unresolved; no exact Julia membership or connectedness is certified.\n";
        if(!f)throw std::runtime_error("RH three-way metadata write failed");
        writeView(p.wstring()+L".view",s);return;
    }
    if(s.family==18) {
        std::ofstream f(fs::path(p.wstring()+L".txt"));
        f << std::setprecision(17) << "Image exposure: " << s.displayExposure << "\n";
        if(!f) throw std::runtime_error("Cannot write RH quotient metadata");
        const auto &v=s.cameras[s.plane];
        f << std::setprecision(17) << "FRAKTALFAKTUR Native Catalogue 0.24.0\n"
          << "RH / Jacobi quotient Julia atlas\n" << formula(s)
          << "\nPlane: " << (s.plane==0 ? "parameter c / critical escape atlas" : "initial state z / infinity basin")
          << "\nCamera: " << v.x << ' ' << v.y << ' ' << v.span
          << "\nSize: " << w << 'x' << h << "\nSamples per axis: " << samples
          << "\nIteration budget: " << s.iterations << "\nBackend: " << backend
          << "\nPalette: " << s.palette << "\nHue/bands: " << s.hue << ' ' << s.bands << '\n';
        quotientModelMetadata(f,quotientModel,s.c);
        f << "The atlas follows both critical points; each pixel has its own c and escape radius.\n"
          << "Homogeneous coordinates include pole 0 and the fixed point at infinity.\n"
          << "The coloured escape region approximates the infinity basin; finite nonescape remains unresolved.\n"
          << "No rational connectedness conclusion follows from this finite classification.\n";
        if(!f) throw std::runtime_error("RH quotient metadata write failed");
        writeView(p.wstring()+L".view",s);
        return;
    }
    if(s.family==17) {
        std::ofstream f(fs::path(p.wstring()+L".txt"));
        f << std::setprecision(17) << "Image exposure: " << s.displayExposure << "\n";
        if(!f) throw std::runtime_error("Cannot write RH cubic metadata");
        const auto &v=s.cameras[s.plane];
        f << std::setprecision(17) << "FRAKTALFAKTUR Native Catalogue 0.24.0\n"
          << "RH / Jacobi cubic Julia atlas\n" << formula(s)
          << "\nPlane: " << (s.plane==0 ? "parameter c / both critical orbits" : "initial state z / selected c")
          << "\nSelected c: " << s.c << "\nCamera: " << v.x << ' ' << v.y << ' ' << v.span
          << "\nSize: " << w << 'x' << h << "\nSamples per axis: " << samples
          << "\nIteration budget: " << s.iterations << "\nBackend: " << backend
          << "\nPalette: " << s.palette << "\nHue/bands: " << s.hue << ' ' << s.bands << '\n';
        if(cubicModel) {
            f << "Model: " << cubicModel->description << "\nModel status: " << cubicModel->statusText
              << "\nA=1+h+b^2/3: " << cubicModel->A
              << "\nCritical points: +/- " << cubicModel->critical
              << "\nEscape radius for selected c: " << cubicModel->escapeRadius(s.c) << '\n';
            f << "BEGIN FIXED MOMENT SOURCE (not the iterated map)\n";
            riemannModelMetadata(f,cubicModel->source.get());
            f << "END FIXED MOMENT SOURCE\n";
        }
        f << "Iteration: z <- z^3-A*z+c; no Newton or Halley correction.\n"
          << "The atlas uses both critical points; each pixel has its own c and escape radius.\n"
          << "Escape is a finite floating-point radius test. A budget-limited orbit is unresolved.\n"
          << "No connectedness or infinite-orbit conclusion is certified by nonescape.\n";
        if(!f) throw std::runtime_error("RH cubic metadata write failed");
        writeView(p.wstring()+L".view",s);
        return;
    }
    if(s.family==16) {
        std::ofstream f(fs::path(p.wstring()+L".txt"));
        f << std::setprecision(17) << "Image exposure: " << s.displayExposure << "\n";
        if(!f) throw std::runtime_error("Cannot write RH witness metadata");
        const auto &v=s.cameras[0];
        f << std::setprecision(17) << "FRAKTALFAKTUR Native Catalogue 0.24.0\n"
          << riemannTitle(s.generation) << '\n' << formula(s)
          << "\nGeneration: " << s.generation << "\nMoment order: H" << s.riemann.order
          << (s.generation>=4 ? "\nH2 anchor (witness diagnostics only): " : "\nH2 prescribed anchor: ") << s.riemann.anchor
          << "\nMethod: " << (s.method ? "Halley" : "Newton") << "\nComplex relaxation: " << s.alpha
          << "\nPlane: complex initial state z\nCamera: " << v.x << ' ' << v.y << ' ' << v.span
          << "\nSize: " << w << 'x' << h << "\nSamples per axis: " << samples
          << "\nIteration budget: " << s.iterations << "\nBackend: " << backend
          << "\nPalette: " << s.palette << "\nHue/bands: " << s.hue << ' ' << s.bands << '\n';
        riemannModelMetadata(f,riemannModel);
        f << "Finite numerical root basins; iteration limits and evaluation cutoffs remain unresolved.\n";
        if(!f) throw std::runtime_error("RH witness metadata write failed");
        writeView(p.wstring()+L".view",s);
        return;
    }
    if (s.family == 15) {
        std::ofstream f(fs::path(p.wstring()+L".txt"));
        f << std::setprecision(17) << "Image exposure: " << s.displayExposure << "\n";
        if (!f) throw std::runtime_error("Cannot write project-fractal metadata");
        const auto &t=s.project;
        const auto &v=s.cameras[0];
        f << std::setprecision(17) << "FRAKTALFAKTUR Native Catalogue 0.24.0\n"
          << projectTitle(s.generation) << '\n' << formula(s)
          << "\nProject index: " << s.generation << "\nPlane: complex initial state z"
          << "\nCamera: " << v.x << ' ' << v.y << ' ' << v.span
          << "\nSize: " << w << 'x' << h << "\nSamples per axis: " << samples
          << "\nIteration budget: " << s.iterations << "\nBackend: " << backend
          << "\nPalette: " << s.palette << "\nHue/bands: " << s.hue << ' ' << s.bands << '\n';
        if(projectModel) f << "Model: " << projectModel->description << "\nModel status: " << projectModel->statusText
            << "\nPolynomial degree: " << projectModel->degree << "\nPi digit certificate: "
            << (s.generation==2 ? (projectModel->piCertified ? "PASS" : "FAIL") : "not applicable") << '\n';
        if (s.generation==1)
            f << "GRH polynomial degree: " << t.grhDegree << "\nGRH coefficient scale: " << t.grhRadius
              << "\nOffset a: " << s.c << "\nMultiplier b: " << s.alpha
              << "\nFinite polynomial approximation of the completed character pair; dynamics are those of the approximation.\n";
        else if (s.generation==2)
            f << "Pi terms: " << t.piTerms << "\nPi pair offset: " << t.piOffset
              << "\nFixed drift anchor N0=1024; n=N0+pair_offset+t. Coefficients are beta_(2n)-beta_(2n+1)-N0*c(n).\n";
        else if (s.generation==3)
            f << "NSE mode count: " << t.nseModes << "\nNSE nu*t: " << t.nseTime
              << "\nNSE energy slope: " << t.nseSlope
              << "\nExact periodic shear sector; the picture is the Newton iteration of its finite spectral-energy polynomial.\n";
        else if (s.generation==4)
            f << "Entire extension F(z)=z+1/4-(z/2+1/4)cos(pi*z); each displayed step is F(F(z)).\n";
        else
            f << "PCD q=2 probability p: " << t.pcdProbability
              << "\nComplex sigma=2*d-1; Newton basins of the GP-4 quintic.\n";
        f << "Finite numerical classification; iteration limits, poles and magnitude cutoffs are not escape proofs.\n"
          << "The visual dynamics do not certify GRH, pi non-normality, NSE regularity, Collatz, or a physical percolation threshold.\n";
        if (!f) throw std::runtime_error("Project-fractal metadata write failed");
        writeView(p.wstring()+L".view",s);
        return;
    }
    if (s.family == 14) {
        std::ofstream f(fs::path(p.wstring() + L".txt"));
        f << std::setprecision(17) << "Image exposure: " << s.displayExposure << "\n";
        if (!f) throw std::runtime_error("Cannot write spin dynamics metadata");
        const auto &q=s.quantum;
        const auto &t=s.spin;
        const bool atlas=s.generation==3 && s.plane==0;
        f << std::setprecision(17) << "FRAKTALFAKTUR Native Catalogue 0.24.0\n"
          << "Dissipative kicked top / finite numerical diagnostics\n" << formula(s)
          << "\nGeneration: " << s.generation << "\nTwist k: " << t.twist
          << "\nTilt beta: " << t.tilt << "\nDamping tau: " << t.damping
          << "\nView: " << s.plane
          << (s.generation==3 ? " (0=parameter atlas,1=selected sphere,2=selected equal-area atlas)"
                              : " (0=sphere,1=equal-area atlas,2=front/back hemispheres)")
          << "\nAtlas k range: " << t.kMin << ' ' << t.kMax
          << "\nAtlas tau range: " << t.tauMin << ' ' << t.tauMax
          << "\nGrid power: " << t.gridPower << "\nRequested burn-in: " << (uint64_t(1)<<t.burnPower)
          << "\nLyapunov averaging window: " << (uint64_t(1)<<t.windowPower)
          << "\nInitial-condition seed: " << q.randomSeed
          << "\nCamera yaw/pitch/zoom: " << q.yaw << ' ' << q.pitch << ' ' << q.zoom
          << "\nExposure: " << q.exposure << "\nPalette/hue: " << s.palette << ' ' << s.hue
          << "\nGuides: " << s.method << "\nSize: " << w << 'x' << h << "\nBackend: " << backend
          << "\nRequested base samples: " << (uint64_t(1)<<q.samplePower)
          << "\nHQ: " << (atlas ? "denser parameter grid; see realized grid statistics" : "quality > 1: up to 4x retained points, capped at 2^23") << '\n';
        f << "Export sample factor per axis: " << samples << '\n';
        if (spinStats) {
            f << "Actual discarded burn-in: " << spinStats->burnIn
              << "\nActual averaging window: " << spinStats->window
              << "\nMean finite-time Lyapunov estimate: " << spinStats->meanLyapunov
              << "\nMean log area rate: " << spinStats->meanAreaRate
              << "\nFinite-time Lyapunov range: " << spinStats->minLyapunov << ' ' << spinStats->maxLyapunov << '\n';
            if (spinStats->parameterAtlas)
                f << "Grid width/height: " << spinStats->gridWidth << ' ' << spinStats->gridHeight
                  << "\nParameter cells: " << spinStats->cells
                  << "\nInitial states per cell: " << spinStats->startsPerCell
                  << "\nReported means aggregate parameter cells; there is no single cloud mean.\n";
            else
                f << "Retained samples: " << spinStats->samples << "\nIndependent starts: " << spinStats->chains
                  << "\nMean state: " << spinStats->mean.x << ' ' << spinStats->mean.y << ' ' << spinStats->mean.z
                  << "\nMean state norm: " << spinStats->meanNorm
                  << "\nReported growth values are rolling last-window estimates attached to retained points.\n";
        }
        f << (atlas ? "Parameter atlas uses the same one seeded initial state in every cell; coexisting basins can be missed.\n"
                    : "The cloud is a finite occupation sample after burn-in.\n")
          << "The seed changes initial conditions only; every subsequent map step is deterministic.\n"
          << "Positive finite-time growth is not a proof of chaos or fractal dimension.\n";
        if (!f) throw std::runtime_error("Spin metadata write failed");
        writeView(p.wstring()+L".view",s);
        return;
    }
    if (s.family == 13) {
        std::ofstream f(fs::path(p.wstring() + L".txt"));
        f << std::setprecision(17) << "Image exposure: " << s.displayExposure << "\n";
        if (!f) throw std::runtime_error("Cannot write spherical fractal metadata");
        const auto &q=s.quantum;
        f << std::setprecision(17) << "FRAKTALFAKTUR Native Catalogue 0.24.0\n"
          << "Spherical fractals / finite numerical sample\n" << formula(s)
          << "\nGeneration: " << s.generation
          << "\nSampling: " << (s.generation==3 ? "uniform inverse branches of the degree-six rational map"
                                                      : "uniform reduced reflection words; immediate repeat excluded")
          << "\nMeasure: " << (s.generation==3 ? "empirical inverse-iteration measure" : "empirical group-word visitation measure")
          << "\nSchottky gap (generation 2 only): " << s.sphere.gap
          << "\nLambda log10 magnitude/phase (generation 3 only): " << s.sphere.lambdaLog << ' ' << s.sphere.lambdaPhase
          << "\nConformal display boost: " << s.sphere.boost
          << "\nCamera yaw/pitch/zoom: " << q.yaw << ' ' << q.pitch << ' ' << q.zoom
          << "\nExposure: " << q.exposure << "\nPalette/hue: " << s.palette << ' ' << s.hue
          << "\nView: " << s.plane << " (0=sphere,1=equal-area atlas,2=front/back hemispheres)"
          << "\nGuides: " << s.method << "\nReplay seed: " << q.randomSeed
          << "\nRequested base samples: " << (uint64_t(1)<<q.samplePower)
          << "\nSize: " << w << 'x' << h << "\nBackend: " << backend
          << "\nNominal sampling multiplier: " << (samples>1?4:1) << " (capped at 2^23)\n";
        if (sphereStats) {
            f << "Retained samples: " << sphereStats->samples
              << "\nIndependent chains: " << sphereStats->chains
              << "\nDiscarded burn-in per chain: " << sphereStats->burnIn
              << "\nUnboosted sample mean: " << sphereStats->mean.x << ' ' << sphereStats->mean.y << ' ' << sphereStats->mean.z
              << "\nUnboosted sample mean norm: " << sphereStats->meanNorm << '\n';
            const int branches=s.generation==3 ? 6 : 4;
            for (int i=0;i<branches;++i) f << "Retained branch " << i+1 << ": " << sphereStats->branchCounts[i] << '\n';
        }
        f << "Conformal boost changes the displayed coordinates, not the sampled dynamics.\n"
          << "These densities are not Born probabilities or uniform surface-area samples.\n"
          << "Finite sampling does not certify stationarity, dimension or parameter-specific topology.\n";
        if (!f) throw std::runtime_error("Spherical metadata write failed");
        writeView(p.wstring()+L".view",s);
        return;
    }
    if (s.family == 12) {
        std::ofstream f(fs::path(p.wstring() + L".txt"));
        f << std::setprecision(17) << "Image exposure: " << s.displayExposure << "\n";
        if (!f) throw std::runtime_error("Cannot write measurement metadata");
        const auto &q = s.quantum;
        f << std::setprecision(17) << "FRAKTALFAKTUR Native Catalogue 0.24.0\n"
          << "Quantum measurement histories / finite numerical sample\n" << formula(s)
          << "\nGeometry: " << quantum::geometryName(q.geometry)
          << "\nStrength: " << q.strength << "\nKick radians: " << q.kick
          << "\nKick axis azimuth/elevation: " << q.axisAzimuth << ' ' << q.axisElevation
          << "\nCamera yaw/pitch/zoom: " << q.yaw << ' ' << q.pitch << ' ' << q.zoom
          << "\nExposure: " << q.exposure << "\nPalette/hue: " << s.palette << ' ' << s.hue
          << "\nView: " << s.plane << " (0=sphere,1=equal-area atlas,2=mean/history)"
          << "\nGuides: " << s.method << "\nReplay seed: " << q.randomSeed
          << "\nRequested base samples: " << (uint64_t(1) << q.samplePower)
          << "\nSize: " << w << 'x' << h << "\nBackend: " << backend
          << "\nNominal sampling multiplier: " << (samples>1?4:1) << " (capped at 2^23)\n";
        if (stats) f << "Retained samples: " << stats->samples << "\nIndependent chains: " << stats->chains
          << "\nDiscarded burn-in per chain: " << stats->burnIn
          << "\nRetained-history mean: " << stats->mean.x << ' ' << stats->mean.y << ' ' << stats->mean.z
          << "\nRetained-history mean norm: " << stats->meanNorm << '\n';
        f << "Exact ensemble factor per step: " << quantum::meanFactor(q.strength)
          << "\nThe mean chart uses an ensemble starting north; retained density samples follow burn-in.\n"
          << "Finite sampling does not certify stationarity, dimension or uniqueness of a limiting measure.\n";
        if (!f) throw std::runtime_error("Measurement metadata write failed");
        writeView(p.wstring()+L".view",s);
        return;
    }
    auto v = s.cameras[s.plane];
    std::ofstream f(fs::path(p.wstring() + L".txt"));
        f << std::setprecision(17) << "Image exposure: " << s.displayExposure << "\n";
    if (!f)
        throw std::runtime_error("Cannot write render metadata");
    f << std::setprecision(17) << "FRAKTALFAKTUR Native Catalogue 0.24.0\n"
      << formula(s) << "\nFamily: " << familyName(s.family) << "\nGeneration: " << s.generation
      << "\nMethod: " << (s.family == 11 ? "Direct spectral jet iteration" : s.family == 9 ? "Three-panel direct diagnostic" : s.family == 10 ? (s.method ? "Halley + phase feedback" : "Newton + phase feedback") : s.family ? (s.method ? "Halley" : "Newton") : "Direct") << "\n";
    if (s.family == 9)
        f << "Plane: shared x=log2(a), y=logit(r)\nSize: " << w << " x " << h;
    else
        f << "Plane: " << s.plane << (s.family == 11 ? " (0=x-start, 1=c, 2=eta)\nSize: " : " (0=z-start, 1=c, 2=alpha)\nSize: ") << w << " x " << h;
    f << "\nSamples per axis: " << samples << "\nIterations: " << s.iterations << "\nBackend: " << backend
      << "\nc: " << s.c << "\nalpha: " << s.alpha << "\nCamera: " << v.x << ' ' << v.y << ' ' << v.span
      << "\n";
    if (s.family == 11)
        f << "Spectral spacing d: " << s.spectralD << "\nOuter atoms: " << .5-s.spectralD << ' ' << .5+s.spectralD
          << "\neta: " << s.alpha << "\nParameter seed: " << s.seed << "\n";
    if (s.family == 11 && s.generation == 2)
        f << "Middle atom: " << .5+.35*s.spectralD << "\nMiddle weight: " << s.spectralWeight
          << "\nJet order: " << s.spectralOrder << "\nWeights: " << (1-s.spectralWeight)/2 << ' '
          << s.spectralWeight << ' ' << (1-s.spectralWeight)/2 << "\n";
    f << "Finite numerical diagnostics, not a proof of period or fractality.\n"
      << (s.family == 11 ? "Direct rational dynamics; parameter plots track the selected seed. Nonescaped pixels remain unclassified.\n"
          : s.family == 9 ? "Literal observable visualization; floating-point evaluation is not a GRH certificate.\n"
          : s.family == 10 ? "Exploratory phase-feedback dynamics; the added feedback is not a GRH equivalence.\n"
          : s.family ? "Numerical root iteration; cutoffs do not prove divergence.\n"
                     : "Homogeneous sphere iteration; no escape-radius test.\n");
    if (!f)
        throw std::runtime_error("Metadata write failed");
    writeView(p.wstring() + L".view", s);
}
struct Frame {
    uint64_t generation = 0;
    uint64_t stateRevision = 0;
    int w = 0, h = 0, targetW = 0, targetH = 0, stride = 1;
    double ms = 0, inputMs = -1;
    rhgpu::RenderMetrics gpuMetrics;
    Clock::time_point inputAt{};
    std::vector<uint32_t> pixels;
    visual_sonification::Signature sonicSignature;
    std::string backend;
    State state;
    quantum::Stats quantumStats;
    spherical::Stats sphereStats;
    spin::Stats spinStats;
    std::shared_ptr<const projects::Model> projectModel;
    std::shared_ptr<const riemann::Model> riemannModel;
    std::shared_ptr<const momentcubic::Model> cubicModel;
    std::shared_ptr<const momentquotient::Model> quotientModel;
    std::shared_ptr<const momenttriple::Model> tripleModel;
    std::shared_ptr<const rhmaster::Model> masterModel;
    std::shared_ptr<const qqrhdirect::Model> qqrhDirectModel;
};
struct Job {
    uint64_t generation = 0;
    uint64_t stateRevision = 0;
    render_profile::Mode renderMode = render_profile::Mode::Responsive;
    int w = 0, h = 0, samples = 1;
    State state;
    fs::path output;
    Clock::time_point inputAt{};
    bool previewOnly = false, singlePass = false, qftTimePreview = false;
    bool forceCpu = false; // A timeline pins CPU after its first CPU frame/fallback.
};
struct BatchTask { std::size_t index=0; Job job; };
struct BatchResult { std::size_t index=0; std::unique_ptr<Frame> frame; std::string error; };
struct AudioCacheVisual {
    Scene diagnostic;
    std::vector<Q> trailA, trailB;
};
struct Box {
    int x, y, w, h;
    bool has(int px, int py) const { return px >= x && py >= y && px < x + w && py < y + h; }
    RECT rect() const { return {x, y, x + w, y + h}; }
};
struct Slider {
    int id;
    Box box;
    double lo, hi;
};
struct Options {
    bool cpu = false, test = false, gpuTest = false, compare = false, list = false, benchmark = false;
    bool maxRender = false, qftWorkspace = false;
    bool engineProbe = false, nseGpuBenchmark = false;
    engine_probe::Options probeOptions;
    rhgpu::EngineTuning gpuTuning;
    std::string interaction = "coarse";
    std::string previewDevice = "auto";
    std::string rhBackend = "auto";
    std::string renderer;
    // This was previously injected by run.cmd; keeping it here lets a saved
    // performance configuration override it while preserving launcher defaults.
    std::string refine = "fast";
    unsigned threads = 0;
    int width = 960, height = 540;
    fs::path render, view, uiSmoke, plotFive;
    Options() { gpuTuning.schedule=rhgpu::Schedule::Legacy; }
};
static unsigned rhCpuThreads(const Options& options) {
    return options.threads?options.threads:
        std::min(32u,std::max(1u,system_resources::logicalProcessors()));
}
static render_profile::Mode configuredRenderMode(const Options& options) {
    return options.maxRender ? render_profile::Mode::Max : render_profile::Mode::Responsive;
}
static unsigned configuredRendererThreads(const Options& options) {
    return render_profile::cpuLimits(configuredRenderMode(options),options.threads,
        system_resources::logicalProcessors(),false).acceleratedFallback;
}
static bool rhPreferCpu(const Options& options,const State& state) {
    // Both favourite curvature views favoured CPU32 at every measured size.
    // Keep experimental GPU algebra opt-in until its target-machine results.
    return state.family==20 && (options.rhBackend=="cpu" ||
        (options.rhBackend=="auto" && state.generation==1));
}

class App {
    HWND window = nullptr;
    HFONT font = nullptr, smallFont = nullptr, titleFont = nullptr;
    float dpiScale = 1;
    int width = 1260, height = 946, canvasH = 601;
    bool help = false, dragging = false, orbitVisible = false, backValid = false, full = false;
    // Playback owns only a timestamp. Every worker job reconstructs the field
    // independently; no particle or trajectory state crosses frame boundaries.
    bool qftPlaying = false;
    // UI page only: 0=dynamics, 1=finite-kick shaping, 2=visual grading.
    int qftControlPage = 0;
    double qftPlayAnchorTime = 0;
    Clock::time_point qftPlayAnchorWall{};
    bool labControls = true;
    int focusBank = 1;
    int active = -1, dragX = 0, dragY = 0;
    Camera dragCamera;
    spin::Settings dragSpin;
    Box dragSpinPlot{0,0,1,1};
    State state, back;
    std::vector<catalogue::Entry> entries;
    std::vector<State> entryStates;
    bool inCatalogue = true, catalogueNotice = false, qualityMenu = false;
    // UI-owned selection; workers consume only the immutable Job snapshot.
    render_profile::Mode renderMode = render_profile::Mode::Responsive;
    bool qualitySuppressDouble = false;
    bool audioPanel = false, audioOn = false, audioRenderOutstanding = false;
    // Independently optional output: no modification to audio capture or render jobs.
    bool visualSoundEnabled=false;
    float visualSoundVolume=1.f; // UI-only 0..1; unchanged by renderer switches
    bool visualSoundVolumeDragging=false;
    bool visualSoundFxOpen=false;
    int visualSoundFxDragging=-1;
    // 0=output, 1=visual input, 2=dynamics, 3=stereo,
    // 4=24 voices, 5=144 subcells, 6=stereo post-FX, 7=sharp audio cuts.
    int visualSoundFxPage=0;
    // RGB change / brightness change / chromatic change / contour change.
    // Defaults leave v0.3.10 input mapping exactly unchanged.
    std::array<float,4> visualSoundInput{{.5f,0.f,0.f,0.f}};
    // Absolute gate, nonlinear contrast, rising-activity attack, pitch kick.
    // Defaults preserve the exact existing response.
    std::array<float,4> visualSoundDynamics{{.5f,.5f,0.f,0.f}};
    // Local motion hotspots / stereo separation / vertical pitch / attacks.
    // Enabled at modest defaults; all-zero restores v0.3.12 audio exactly.
    std::array<float,4> visualSoundSpatial{{.3f,.5f,.4f,.35f}};
    // Optional 24-cell microlocal layer. Zero Cell Voices restores v0.3.13.
    std::array<float,4> visualSoundMicro{{.65f,.40f,.45f,.55f}};
    // Refinement adds 144 independent 3x3 local detectors but preserves
    // exactly the previous 24-voice output path and worker ownership.
    // All zeros reproduce the v0.3.14 note stream.
    std::array<float,4> visualSoundPrecision{{.65f,.60f,.55f,.55f}};
    // Bounded ping-pong echo, stereo chorus, saturation, rhythmic amplitude.
    // All zero: exactly the previous v0.3.15 acoustic output.
    std::array<float,4> visualSoundEffects{{0.f,0.f,0.f,0.f}};
    // Sharp gate/snap/crush/hold, independent of image extraction and caches.
    // Zero controls preserve the v0.3.16 audio stream exactly.
    std::array<float,4> visualSoundCuts{{0.f,0.f,0.f,0.f}};
    // Sensitivity / pitch / harmonic texture / sustain, all normalized 0..1.
    std::array<float,4> visualSoundFx{{.5f,.5f,.5f,.75f}};
    visual_sonification::Output visualSoundOutput;
    visual_sonification::Tracker visualSoundTracker;
    const Frame* visualSoundLastFrame=nullptr;
    std::uint64_t visualSoundLastRevision=0;
    // A diagnostic sample must remain audible even if a new image is painted.
    Clock::time_point visualSoundSampleUntil{};
    int audioTarget = -1, audioFamily = -1, audioGeneration = -1, audioPlane = -1;
    bool audioLabControls = false;
    int audioDrag = -1;
    float audioControls[8] = {1,1,1,.2f,.15f,.25f,0,1};
    float audioCutoffs[2] = {60.f,120.f}, audioSmoothing = .12f;
    AudioBridgeSnapshot audioState{};
    bool audioCirclePage=false, circleApplying=false;
    // Slider mode is separate from the physical selected-c circle. Pair
    // setters are batched so no half-updated state can be rendered.
    bool circleSliderMode=false, sliderCircleBatch=false, circleSliderFlipX=false,circleSliderSwap=false;
    int circleSliderX=-1,circleSliderY=-1;
    int sliderFamily=-1,sliderGeneration=-1,sliderPlane=-1;
    bool sliderLabControls=false;
    double sliderAppliedX=0.,sliderAppliedY=0.;
    double sliderXLo=0.,sliderXHi=0.,sliderYLo=0.,sliderYHi=0.;
    double sliderCircleRadius=.0625; // Fraction of each selected slider span.
    audio_circle::Config circleConfig{};
    audio_circle::Motion circle;
    int circleFamily=-1,circleGeneration=-1,circlePlane=-1;
    C circleApplied{};
    AudioFrameCache<Frame> audioCache;
    // WF05: independent QFT timeline; reuse bounded storage, not audio/circle state.
    // Only the UI owns this cache. Each timestamp is an immutable ordinary Job.
    AudioFrameCache<Frame> qftCache;
    State qftCacheBase;
    std::vector<double> qftCacheTimes;
    int qftCacheWidth=0, qftCacheHeight=0;
    bool qftCacheBuilding=false, qftCacheForceCpu=false;
    bool qftPlayWhenReady=false;
    bool qftCacheBackendSet=false, qftCacheBackendGpu=false;
    std::size_t qftCacheNext=0, qftCacheDisplayed=std::size_t(-1);
    std::uint64_t qftCacheExpectedGeneration=0, qftCacheExpectedRevision=0;
    gpu_frame::Presenter gpuFrameCache;
    bool audioCacheGpu=false;
    bool gpuCanvasVisible=false;
    bool gpuPaintCapture=false;
    int gpuCanvasClip=-1;
    std::vector<AudioCacheVisual> audioCacheVisuals;
    bool audioCacheBuilding=false, audioCacheInternal=false, audioCacheCircle=false;
    bool audioCacheBackendSet=false, audioCacheBackendGpu=false;
    std::size_t audioCacheNext=0, audioCacheDisplayed=std::size_t(-1);
    prerender_batch::Pool<BatchTask,BatchResult> batchPool;
    bool audioCacheBatch=false,batchCapture=false;
    render_profile::Mode batchRenderMode = render_profile::Mode::Responsive;
    std::size_t batchSubmitted=0,batchCompleted=0,batchCapacity=0;
    std::uint64_t audioCacheExpectedGeneration=0, audioCacheExpectedRevision=0;
    double audioCacheLo=0, audioCacheHi=0;
    State audioCacheBase;
    Clock::time_point audioLastSubmit{};
    double audioLastValue = std::numeric_limits<double>::quiet_NaN();
    double audioLastActual = std::numeric_limits<double>::quiet_NaN();
    output_quality::Settings outputQuality;
    int qualityFocus = 0;
    int selectedEntry = 0, activeEntry = 0, catalogueScroll = 0;
    Scene diagnostic;
    C picked{0, 0};
    C hilbertPicked{1, 0};
    bool hilbertInspectorVisible=true;
    std::string message = "Drag to pan. Wheel to zoom. Right-click to trace an orbit.";
    // The UI may display a frame owned by the audio cache. The worker still
    // transfers unique ownership through FRAME; published pixels are immutable.
    std::shared_ptr<Frame> frame;
    HDC paintDC = nullptr;
    HBITMAP paintBitmap = nullptr;
    HGDIOBJ paintPrevious = nullptr;
    int paintWidth = 0, paintHeight = 0;
    // UI-owned scheduling fields. Jobs copy their timing and quality before
    // entering the worker, which never reads the live interaction state.
    bool previewInFlight = false, deferredPreview = false, deferredColourOnly = true;
    bool settlePending = false, settleColourOnly = true, wheelInput = false;
    uint64_t previewGeneration = 0;
    // A deferred drag can change state without cancelling its in-flight
    // preview. Track that separately from the worker cancellation generation.
    uint64_t stateRevision = 0;
    Clock::time_point latestInputAt{}, lastSubmittedAt{}, settleDue{};
    std::optional<State> fullOrbitState;
    int fullOrbitWidth = 0, fullOrbitHeight = 0;
    std::mutex mutex;
    std::condition_variable cv;
    Job current, exportJob;
    bool pending = false, hqPending = false, closing = false, hqBusy = false;
    std::atomic<uint64_t> generation{0}, exportGeneration{0};
    std::thread worker;
    Options options;
    fs::path root;
    WINDOWPLACEMENT placement{};
    DWORD oldStyle = 0;
    std::string backend = "Starting Direct3D 11...";
    std::vector<Q> trailA, trailB;
    int sc(int n) const { return int(std::round(n * dpiScale)); }
    int cy(int n) const { return canvasH + sc(n); }
    bool currentFrame() const {
        return frame && frame->generation == generation.load() && frame->stateRevision == stateRevision;
    }
    static bool sameRendererIdentity(const State& a,const State& b) {
        return a.family==b.family && a.generation==b.generation;
    }
    bool spectralGen2() const { return state.family == 11 && state.generation == 2; }
    bool quantumMode() const { return state.family == 12; }
    bool qftFieldMode() const { return state.family == 26; }
    bool sphereMode() const { return state.family == 13; }
    bool cubicMode() const { return state.family == 17; }
    bool quotientMode() const { return state.family == 18; }
    bool tripleMode() const { return state.family == 19; }
    bool masterMode() const { return state.family == 20; }
    bool extraMode() const { return state.family == 25; }
    bool hilbertMode() const { return extraMode() && state.generation>=9 && state.generation<=14; }
    bool newTenMode() const { return extraMode() && state.generation>=15 && state.generation<=24; }
    bool structuralMode() const { return extraMode() && state.generation>=25 && state.generation<=30; }
    bool twentyMode() const { return extraMode() && state.generation>=31 && state.generation<=50; }
    bool fortyMode() const { return extraMode() && state.generation>=51 && state.generation<=70; }
    bool sixtyMode() const { return extraMode() && state.generation>=71 && state.generation<=90; }
    bool eightyMode() const { return extraMode() && state.generation>=91 && state.generation<=110; }
    bool nseNewMode() const { return extraMode() && state.generation>=111 && state.generation<=125; }
    bool feffAMode() const { return extraMode() && state.generation>=126 && state.generation<=141; }
    bool jetExtraMode() const { return extraMode() && state.generation>=142 && state.generation<=152; }
    bool aTenMode() const { return extraMode() && state.generation>=153 && state.generation<=162; }
    bool borelTenMode() const { return extraMode() && state.generation>=163 && state.generation<=172; }
    bool a48Mode() const { return extraMode() && state.generation>=173 && state.generation<=220; }
    bool gaugeMode() const { return extraMode() && state.generation>=221 && state.generation<221+frk_extra::gauge_count; }
    bool nseBTenMode() const { return extraMode() && state.generation>=229 && state.generation<229+frk_extra::nse_b_ten_count; }
    bool nseBNextMode() const { return extraMode() && state.generation>=239 && state.generation<239+frk_extra::nse_b_next_count; }
    bool torusCrossMode() const { return extraMode() && state.generation>=249 && state.generation<249+frk_extra::torus_cross_count; }
    bool identity20Mode() const { return extraMode() && state.generation>=259 && state.generation<259+frk_extra::id20_count; }
    bool broadMode() const { return extraMode() && state.generation>=279 && state.generation<279+frk_extra::broad_count; }
    bool clownMode() const { return extraMode() && state.generation>=309 && state.generation<309+clown_thirty::count; }
    bool aDaggerFiveMode() const { return extraMode() && state.generation>=339 && state.generation<339+a_dagger_five::count; }
    bool cf2Mode() const { return extraMode() && state.generation>=344 && state.generation<344+cf2_thirty::count; }
    bool cf3Mode() const { return extraMode() && state.generation>=374 && state.generation<374+cf3_fifty::count; }
    bool gaugeAmplitudeMode() const { return gaugeMode() && (state.generation<=223 || state.generation==226); }
    bool gaugePhaseMode() const { return gaugeMode() && state.generation<=223; }
    bool hilbertField() const { return extraMode() && frk_extra::is_field_driver(state.generation+17); }
    bool directQqrhMode() const { return state.family == 24; }
    bool connectedRhLambdaMode() const { return state.family == 22; }
    bool connectedQqrhLambdaMode() const { return state.family == 23; }
    bool connectedLambdaMode() const { return connectedRhLambdaMode() || connectedQqrhLambdaMode(); }
    bool legacyLambdaMode() const { return state.family == 21 || connectedLambdaMode(); }
    bool directAtlasMode() const { return cubicMode() || quotientMode() || tripleMode() || masterMode() || directQqrhMode() || extraMode(); }
    bool riemannMode() const { return state.family == 16; }
    bool projectMode() const { return state.family == 15; }
    bool spinMode() const { return state.family == 14; }
    bool spinAtlas() const { return spinMode() && state.generation == 3 && state.plane == 0; }
    bool sampleMode() const { return quantumMode() || sphereMode() || spinMode(); }
    int panelExtra() const { return qftFieldMode()?130:spectralGen2() || sampleMode() || connectedLambdaMode() || directQqrhMode() || masterMode() ? 45 : 0; }
    Box legacyLambdaBox() const {
        const int side=std::max(1,std::min(width,canvasH));
        return {(width-side)/2,(canvasH-side)/2,side,side};
    }
    C legacyLambdaWorld(int x,int y) const {
        const auto b=legacyLambdaBox();
        return world(state.cameras[2],x-b.x,y-b.y,b.w,b.h);
    }
    Box row(int i, int count, int y, int h = 27) const {
        int gap = sc(5), margin = sc(10), w = (width - 2 * margin - (count - 1) * gap) / count;
        return {margin + i * (w + gap), cy(y), w, sc(h)};
    }
    // WORKFLOW[WF04]: entry contract: ../workflow/worker_entry.hpp.
    // A descriptor/transaction framework is not wired here; shared UI edits remain
    // necessary. Keep enabled/value/label/setValue/wheel and view validation aligned.
    // Preserve primary slots and gestures; slider bounds are not the full valid domain.
    std::vector<Slider> sliders() const {
        int m = sc(12), g = sc(10), w = (width - 2 * m - 2 * g) / 3;
        std::vector<Slider> result{{0, {m, cy(146), w, sc(38)}, -4, 4},
                                      {1, {m + w + g, cy(146), w, sc(38)}, -3, 3},
                                      {2, {m + 2 * (w + g), cy(146), w, sc(38)}, 32, 1024},
                                      {3, {m, cy(191), w, sc(38)}, -1, 3},
                                      {4, {m + w + g, cy(191), w, sc(38)}, -2, 2},
                                      {5, {m + 2 * (w + g), cy(191), w, sc(38)}, 0, 1},
                                      {6, {m, cy(236), w, sc(38)}, -4, 8},
                                      {7, {m + w + g, cy(236), w, sc(38)}, -4, 4},
                                      {8, {m + 2 * (w + g), cy(236), w, sc(38)}, .2, 3}};
        if(qftFieldMode()) {
            if(qftControlPage==0){
                result[0].lo=result[1].lo=-2.5;result[0].hi=result[1].hi=2.5;
                result[2].lo=1;result[2].hi=256;
                result[3].lo=-1.25;result[3].hi=1.25;
                result[4].lo=.05;result[4].hi=.95;
                result[5].lo=0;result[5].hi=.995;
                result[6].lo=2;result[6].hi=128;
                result[7].lo=.01;result[7].hi=1;
                result[8].lo=.15;result[8].hi=8;
                result.push_back({9,{m,cy(281),w,sc(38)},.05,40});
            }else if(qftControlPage==1){
                result.clear();
                result.push_back({18,{m,cy(146),w,sc(38)},-pi,pi});
                result.push_back({19,{m+w+g,cy(146),w,sc(38)},0,2});
                result.push_back({20,{m+2*(w+g),cy(146),w,sc(38)},0,2});
                result.push_back({21,{m,cy(191),w,sc(38)},0,2});
                result.push_back({22,{m+w+g,cy(191),w,sc(38)},0,2});
                result.push_back({23,{m+2*(w+g),cy(191),w,sc(38)},-pi,pi});
            }else if(qftControlPage==2){
                result.clear();
                result.push_back({30,{m,cy(146),w,sc(38)},0,1});
                result.push_back({31,{m+w+g,cy(146),w,sc(38)},-pi,pi});
                result.push_back({32,{m+2*(w+g),cy(146),w,sc(38)},0,.5});
                result.push_back({33,{m,cy(191),w,sc(38)},-pi,pi});
                result.push_back({34,{m+w+g,cy(191),w,sc(38)},0,1});
                result.push_back({35,{m+2*(w+g),cy(191),w,sc(38)},-pi,pi});
            }else if(qftControlPage==3){
                result.clear();
                result.push_back({24,{m,cy(146),w,sc(38)},-pi,pi});
                result.push_back({25,{m+w+g,cy(146),w,sc(38)},.25,4});
                result.push_back({26,{m+2*(w+g),cy(146),w,sc(38)},.25,4});
                result.push_back({27,{m,cy(191),w,sc(38)},-2,2});
                result.push_back({28,{m+w+g,cy(191),w,sc(38)},.25,3});
                result.push_back({29,{m+2*(w+g),cy(191),w,sc(38)},-8,8});
            }else{
                result.clear();
                result.push_back({12,{m,cy(146),w,sc(38)},.25,8});
                result.push_back({13,{m+w+g,cy(146),w,sc(38)},-pi,pi});
                result.push_back({14,{m+2*(w+g),cy(146),w,sc(38)},0,2});
                result.push_back({15,{m,cy(191),w,sc(38)},.25,4});
                result.push_back({16,{m+w+g,cy(191),w,sc(38)},0,.49});
                result.push_back({17,{m+2*(w+g),cy(191),w,sc(38)},.51,1});
            }
            result.push_back({10,{m,cy(362),2*w+g,sc(38)},0,qftmain::timeHorizon(state)});
            result.push_back({11,{m+2*(w+g),cy(362),w,sc(38)},.05,10});
        }
        if (state.family == 3) {
            result[0].lo = result[1].lo = -.95;
            result[0].hi = result[1].hi = .95;
        }
        if (state.family == 6 || state.family == 8) {
            result[6].lo = -8; result[6].hi = 12;
            result[7].lo = -80; result[7].hi = 80;
        }
        if (state.family == 11) {
            result[0].lo = result[1].lo = -2; result[0].hi = result[1].hi = 2;
            result[3].lo = result[4].lo = -1; result[3].hi = result[4].hi = 1;
            result[6].lo = 0; result[6].hi = .49;
            result[7].lo = -2; result[7].hi = 2;
        }
        if (spectralGen2()) {
            result.push_back({9, {m, cy(281), w, sc(38)}, .01, .98});
            result.push_back({10, {m+w+g, cy(281), w, sc(38)}, 1, 3});
            result.push_back({11, {m+2*(w+g), cy(281), w, sc(38)}, -2, 2});
        }
        if (quantumMode()) {
            result[0].lo=0; result[0].hi=1;
            result[1].lo=-pi; result[1].hi=pi;
            result[2].lo=14; result[2].hi=23;
            result[3].lo=-pi; result[3].hi=pi;
            result[4].lo=-pi/2; result[4].hi=pi/2;
            result[6].lo=-pi; result[6].hi=pi;
            result[7].lo=-pi/2; result[7].hi=pi/2;
            result[8].lo=.25; result[8].hi=4;
            result.push_back({9,{m,cy(281),w,sc(38)},.4,8});
            result.push_back({10,{m+w+g,cy(281),w,sc(38)},0,3});
            result.push_back({11,{m+2*(w+g),cy(281),w,sc(38)},0,4294967295.0});
        }
        if (spinMode()) {
            result[0].lo=0; result[0].hi=20;
            result[1].lo=0; result[1].hi=pi;
            result[2].lo=spinAtlas() ? 5 : 14; result[2].hi=spinAtlas() ? 8 : 23;
            result[3].lo=0; result[3].hi=2;
            result[4].lo=6; result[4].hi=13;
            result[6].lo=-pi; result[6].hi=pi;
            result[7].lo=-pi/2; result[7].hi=pi/2;
            result[8].lo=.25; result[8].hi=4;
            result.push_back({9,{m,cy(281),w,sc(38)},.4,8});
            result.push_back({10,{m+w+g,cy(281),w,sc(38)},5,11});
            result.push_back({11,{m+2*(w+g),cy(281),w,sc(38)},0,4294967295.0});
        }
        if (sphereMode()) {
            result[0].lo=0; result[0].hi=.38;
            result[1].lo=-8; result[1].hi=0;
            result[2].lo=14; result[2].hi=23;
            result[3].lo=-pi; result[3].hi=pi;
            result[4].lo=-.85; result[4].hi=.85;
            result[5].lo=-pi; result[5].hi=pi;
            result[6].lo=-pi/2; result[6].hi=pi/2;
            result[7].lo=.25; result[7].hi=4;
            result[8].lo=.4; result[8].hi=8;
            result.push_back({9,{m,cy(281),w,sc(38)},0,1});
            result.push_back({10,{m+w+g,cy(281),w,sc(38)},0,1});
            result.push_back({11,{m+2*(w+g),cy(281),w,sc(38)},0,4294967295.0});
        }
        if(extraMode()) {
            result[0].lo=result[1].lo=-2.;result[0].hi=result[1].hi=2.;
            if(eightyMode() && state.generation==97) { result[0].lo=0.; result[0].hi=4.; }
            result[3].lo=-2.;result[3].hi=2.;
            if(nseNewMode() && (state.generation==111 || state.generation==112 || state.generation==116)) result[3].lo=0.;
            if(nseNewMode() && state.generation==116) result[3].hi=.02;
            if(nseNewMode() && state.generation==122) {result[3].lo=-8.;result[3].hi=0.;}
            if(feffAMode() && (state.generation==126 || state.generation==127)) {result[3].lo=2.;result[3].hi=12.;}
            if(jetExtraMode() && state.generation==144) {result[3].lo=-2.;result[3].hi=0.;}
            if(borelTenMode() && state.generation==168) {result[4].lo=2.;result[4].hi=8.;}
            if(borelTenMode() && state.generation==172) {result[4].lo=0.;result[4].hi=2.;}
            if(nseBTenMode()) {result[4].lo=nse_b_ten::specs[state.generation-229].aux_lo;result[4].hi=nse_b_ten::specs[state.generation-229].aux_hi;}
            if(nseBNextMode()) {result[4].lo=nse_b_next::specs[state.generation-239].aux_lo;result[4].hi=nse_b_next::specs[state.generation-239].aux_hi;}
            if(torusCrossMode()) {result[4].lo=torus_cross_ten::specs[state.generation-249].aux_lo;result[4].hi=torus_cross_ten::specs[state.generation-249].aux_hi;result[5].lo=-2.;result[5].hi=2.;}
            if(identity20Mode()) {const auto& s=frk_extra::id20_spec(state.generation-259);result[3].lo=-3.;result[3].hi=3.;result[4].lo=s.aux_lo;result[4].hi=s.aux_hi;result[5].lo=-2.;result[5].hi=2.;}
            if(broadMode()) {const int i=state.generation-279;const auto& s=frk_extra::broad_spec(i);result[4].lo=s.aux_lo;result[4].hi=s.aux_hi;result[3].lo=frk_extra::broad_strength_lo(i);result[3].hi=frk_extra::broad_strength_hi(i);}
            if(a48Mode() && frk_extra::a48_uses_aux(state.generation-173)) {
                result[4].lo=frk_extra::a48_aux_lo(state.generation-173);
                result[4].hi=frk_extra::a48_aux_hi(state.generation-173);
            }
            result[7].lo=0.;result[7].hi=1.;result[8].lo=.2;result[8].hi=3.;
            if(a48Mode()) {result[6].lo=16.;result[6].hi=64.*std::exp2(8.*(.49-.25));}
            if(gaugeAmplitudeMode()) {result[0].lo=result[1].lo=.1;result[0].hi=result[1].hi=4.;}
            if(gaugePhaseMode()) {result[5].lo=result[6].lo=-pi;result[5].hi=result[6].hi=pi;}
            if(gaugeMode()) {
                result[0].box={m,cy(146),w,sc(38)};
                result[1].box={m+w+g,cy(146),w,sc(38)};
                result[4].box={m+2*(w+g),cy(146),w,sc(38)};
                result[5].box={m,cy(191),w,sc(38)};
                result[6].box={m+w+g,cy(191),w,sc(38)};
                result[3].box={m+2*(w+g),cy(191),w,sc(38)};
                result[7].box={m,cy(236),w,sc(38)};
                result[8].box={m+w+g,cy(236),w,sc(38)};
                result[2].box={m+2*(w+g),cy(236),w,sc(38)};
                result[4].lo=frk_extra::gauge_aux_lo(state.generation-221);
                result[4].hi=frk_extra::gauge_aux_hi(state.generation-221);
            }
            if(hilbertMode()) {result[3].lo=.1;result[3].hi=1.25;}
        }
        if(directAtlasMode() && !extraMode()) {
            result[0].lo=result[1].lo=-2;result[0].hi=result[1].hi=2;
        }
        if(masterMode() || directQqrhMode()) {
            result[3].lo=result[4].lo=-8;result[3].hi=result[4].hi=8;
            result[5].lo=-1;result[5].hi=1;
            result[6].lo=.025;result[6].hi=.49;
            result[7].lo=.16;result[7].hi=2.4;
            result[8].lo=3;result[8].hi=5;
        }
        if(masterMode()) {
            result[5].lo=.05;result[5].hi=3.;
            result.push_back({9,{m,cy(281),w,sc(38)},-12.,12.});
            if(labControls) {
                static const double lows[]={2,0,32,.05,0,.01,-pi,.1,.2};
                static const double highs[]={6,2,1024,1.95,.95,3,pi,3,8};
                for(int i=0;i<9;++i) {result[i].lo=lows[i];result[i].hi=highs[i];}
                result.push_back({10,{m+w+g,cy(281),w,sc(38)},-pi,pi});
                result.push_back({11,{m+2*(w+g),cy(281),w,sc(38)},0,1});
            }
        }
        if(directQqrhMode())result.push_back({9,{m,cy(281),w,sc(38)},state.generation==6 ? .25 : 0.,state.generation==6 ? 4. : 64.});
        if(connectedLambdaMode()) {
            result[0].lo=result[1].lo=-2;result[0].hi=result[1].hi=2;
            result[2].lo=32;result[2].hi=4096;
            result[3].lo=result[4].lo=-8;result[3].hi=result[4].hi=8;
            result[5].lo=-1;result[5].hi=1;
            result[6].lo=.025;result[6].hi=.49;
            result[7].lo=.16;result[7].hi=2.4;
            result[8].lo=3;result[8].hi=5;
            result.push_back({9,{m,cy(281),w,sc(38)},0,2});
            result.push_back({10,{m+w+g,cy(281),w,sc(38)},0,4});
            if(connectedQqrhLambdaMode())result.push_back({11,{m+2*(w+g),cy(281),w,sc(38)},0,64});
        } else if(legacyLambdaMode()) {
            result[0].lo=result[1].lo=-2;result[0].hi=result[1].hi=2;
            result[2].lo=32;result[2].hi=4096;
            result[3].lo=2;result[3].hi=8;
            result[4].lo=0;result[4].hi=4;
            result[5].lo=result[6].lo=result[7].lo=result[8].lo=0;
            result[5].hi=result[6].hi=result[7].hi=2;result[8].hi=4;
        }
        if(riemannMode()) {
            result[0].lo=1;result[0].hi=2;
            result[1].lo=-6;result[1].hi=-3;
            result[3].lo=result[4].lo=-2;result[3].hi=result[4].hi=2;
        }
        if (projectMode()) {
            if(state.generation==1) {
                result[3].lo=result[4].lo=-16; result[3].hi=result[4].hi=16;
                result[6].lo=12; result[6].hi=48;
                result[7].lo=2; result[7].hi=24;
            } else if(state.generation==2) {
                result[0].lo=16; result[0].hi=256;
                result[1].lo=0; result[1].hi=1024-state.project.piTerms;
            } else if(state.generation==3) {
                result[0].lo=4; result[0].hi=7;
                result[1].lo=0; result[1].hi=.01;
                result[3].lo=0; result[3].hi=3;
            } else if(state.generation==5) {
                result[0].lo=.02; result[0].hi=.9;
            }
        }
        // A distinct ID avoids the mode-specific sliders occupying 9..11.
        result.push_back({100,{m,cy(281+panelExtra()),width-2*m,sc(38)},.25,2.});
        return result;
    }
    bool enabled(int id) const {
        if(id==100)return true;
        if(qftFieldMode()) {
            if(id>=12&&id<=35)return true;
            if(id==5)return !((state.qftTimeEnabled||state.method!=0)&&state.orbitMode!=0);
            if(id==7)return state.qftTimeEnabled||state.method!=0;
            if(id==9)return (state.qftTimeEnabled||state.method!=0)&&state.orbitMode!=0;
            if(id==10)return state.qftTimeEnabled;
            if(id==11)return true;
            return id>=0&&id<=8;
        }
        if(extraMode()) {
            const int driver=state.generation+17;
            if(id==7 || id==8)return state.generation>=15;
            if(gaugeMode()) {
                if(id==0 || id==1)return gaugeAmplitudeMode();
                if(id==5 || id==6)return gaugePhaseMode();
                if(id==3)return frk_extra::gauge_uses_lambda(state.generation-221);
                return id==4;
            }
            if(hilbertField())return id==3;
            if(id==2)return !(nseNewMode() && state.generation>=124) && !(feffAMode() && state.generation==132);
            if(nseBTenMode()) {
                if(id==0 || id==1)return state.plane==1;
                return id==3 || id==4;
            }
            if(nseBNextMode()) {
                const auto& spec=nse_b_next::specs[state.generation-239];
                if(id==0 || id==1)return spec.uses_c && state.plane==1;
                if(id==3)return spec.uses_lambda;
                if(id==4)return spec.uses_aux;
                return false;
            }
            if(torusCrossMode()) return id==2 || id==3 || id==4 || id==5 || id==7 || id==8;
            if(identity20Mode()) return id==2 || id==3 || id==4 || id==5 || id==7 || id==8;
            if(broadMode()) {const auto& s=frk_extra::broad_spec(state.generation-279);if(id==0 || id==1)return s.uses_c && state.plane==1;if(id==3)return s.uses_lambda;if(id==4)return s.uses_aux;return false;}
            if(a48Mode()) {
                const int i=driver-190;
                if(id==6)return frk_extra::a48_uses_cutoff(i);
                if(id==0 || id==1)return frk_extra::a48_uses_c(i) && state.plane==1;
                if(id==3)return frk_extra::a48_uses_lambda(i) && !(frk_extra::a48_dual(i) && !frk_extra::a48_uses_c(i) && state.plane==0);
                if(id==4)return frk_extra::a48_uses_aux(i) && !(frk_extra::a48_dual(i) && !frk_extra::a48_uses_c(i) && !frk_extra::a48_uses_lambda(i) && state.plane==0);
                return false;
            }
            if(borelTenMode()) {
                const int i=driver-180;
                if(id==0 || id==1)return borel_ten::uses_c(i) && state.plane==1;
                if(id==3)return borel_ten::uses_lambda(i);
                if(id==4)return i==5 || i==9;
                return false;
            }
            if(aTenMode()) {
                const int i=driver-170;
                if(id==0 || id==1)return a_ten::uses_c(i) && !(i==9 && state.plane==0);
                if(id==3)return a_ten::uses_lambda(i) && state.plane==1;
                return false;
            }
            if(jetExtraMode()) {
                const int i=driver-159;
                if(id==0 || id==1)return frk_extra::jet_extra_uses_c(i);
                if(id==3)return frk_extra::jet_extra_uses_lambda(i);
                return false;
            }
            if(feffAMode()) {
                const int i=driver-143;
                if(id==0)return frk_extra::feff_a_uses_c(i);
                if(id==1)return state.generation==135 && frk_extra::feff_a_uses_c(i);
                if(id==3)return frk_extra::feff_a_uses_lambda(i);
                return false;
            }
            if(nseNewMode()) {
                const int i=driver-128;
                if(id==0 || id==1)return frk_extra::nse_uses_c(i);
                if(id==3)return frk_extra::nse_uses_lambda(i);
                return false;
            }
            if(eightyMode()) {
                const int i=driver-108;
                if(id==0 || id==1)return frk_extra::eighty_uses_c(i);
                if(id==3)return frk_extra::eighty_uses_lambda(i);
                return false;
            }
            if(sixtyMode()) {
                const int i=driver-88;
                if(id==0 || id==1)return frk_extra::sixty_uses_c(i);
                if(id==3)return frk_extra::sixty_uses_lambda(i);
                return false;
            }
            if(fortyMode()) {
                const int i=driver-68;
                if(id==0 || id==1)return frk_extra::forty_uses_c(i);
                if(id==3)return frk_extra::forty_uses_lambda(i);
                return false;
            }
            if(twentyMode()) {
                const int i=driver-48;
                if(id==0 || id==1)return frk_extra::twenty_uses_c(i);
                if(id==3)return frk_extra::twenty_uses_lambda(i);
                return false;
            }
            if(structuralMode()) {
                const int i=driver-42;
                if(id==0 || id==1)return i!=5;
                if(id==3)return i==1 || i==2 || i==4;
                return false;
            }
            if(newTenMode()) {
                if(id==3) return !new_ten::is_newton(driver-32);
                if(id==0 || id==1) return !new_ten::is_newton(driver-32);
                return false;
            }
            if(id==3)return driver!=18 && driver!=21 && driver!=24;
            if(id==0 || id==1)return !frk_extra::seed_at_pixel(driver);
            return false;
        }
        if(directQqrhMode())return id>=0 && id<=9 && (id!=5 || (state.generation!=1 && state.generation!=6)) && (id!=9 || state.generation==5 || state.generation==6);
        if(connectedQqrhLambdaMode())return id>=0 && id<=11 && (id!=5 || state.generation!=1) && (id!=11 || state.generation==5);
        if(connectedRhLambdaMode())return id>=0 && id<=10 && (id!=5 || state.generation!=3);
        if(legacyLambdaMode()) return id>=0 && id<=8;
        if(masterMode()) return id>=0 && id<=(labControls ? 11 : 9) &&
            (labControls || state.plane!=2 || (id!=3 && id!=4));
        if(directAtlasMode()) return id==0 || id==1 || id==2 || id==5 || id==8;
        if(riemannMode()) return (state.generation<=3 && (id==0 || (id==1 && state.riemann.order==2))) ||
            id==2 || id==3 || id==4 || id==5 || id==8;
        if(projectMode()) {
            if(id==2 || id==5 || id==8) return true;
            if(state.generation==1) return id==0 || id==1 || id==3 || id==4 || id==6 || id==7;
            if(state.generation==2) return id==0 || id==1;
            if(state.generation==3) return id==0 || id==1 || id==3;
            return state.generation==5 && id==0;
        }
        if (spinMode()) {
            if (id==5 && !spinAtlas() && state.palette!=0) return false;
            return !spinAtlas() || (id!=6 && id!=7 && id!=9);
        }
        if (sphereMode()) {
            if (id==0) return state.generation==2;
            if (id==1 || id==3) return state.generation==3;
            return id!=10;
        }
        if (quantumMode()) return true;
        if (state.family == 9) return id == 5 || id == 8;
        if (state.family == 11) {
            if (id == 6) return true;
            if (id == 7 || id == 11) return state.plane != 0;
        }
        return !((state.plane == 1 && (id == 0 || id == 1)) || (state.plane == 2 && (id == 3 || id == 4)) ||
                 ((state.plane == 0 || (!state.family && state.orbitMode != 3)) && (id == 6 || id == 7)));
    }
    // WORKFLOW[WF04]: value() exposes UI coordinates, not always stored coordinates.
    // Preserve paired transforms (gauge amplitudes, cutoff, logarithmic controls)
    // when sharing metadata; parameter meaning must not be inferred from c/alpha/seed.
    double value(int id) const {
        if(id==100)return state.displayExposure;
        if(qftFieldMode()) {
            switch(id) {
                case 0:return state.c.real();case 1:return state.c.imag();case 2:return state.iterations;
                case 3:return state.alpha.real();case 4:return state.alpha.imag();case 5:return state.seed.real();
                case 6:return state.spectralD;case 7:return state.seed.imag();case 8:return state.bands;case 9:return state.spectralWeight;
                case 10:return state.qftTime;case 11:return state.qftTimeRate;
                case 12:return state.qftColorCycles;case 13:return state.qftColorShift;
                case 14:return state.qftColorSaturation;case 15:return state.qftColorGamma;
                case 16:return state.qftColorBlack;case 17:return state.qftColorWhite;
                case 18:return state.qftDrivePhase;case 19:return state.qftLinearGain;
                case 20:return state.qftQuadraticGain;case 21:return state.qftPoleGain;
                case 22:return state.qftStepRelaxation;case 23:return state.qftIncrementPhase;
                case 24:return state.qftDomainRotation;case 25:return state.qftDomainScale;
                case 26:return state.qftDomainAspect;case 27:return state.qftDomainShear;
                case 28:return state.qftRadialPower;case 29:return state.qftAngularTwist;
                case 30:return state.qftSourceGain;case 31:return state.qftSourcePhase;
                case 32:return state.qftCubicGain;case 33:return state.qftCubicPhase;
                case 34:return state.qftConjugateGain;case 35:return state.qftConjugatePhase;
                default:return 0;
            }
        }
        if(extraMode()) {
            if(gaugeAmplitudeMode() && (id==0 || id==1)) {
                double a=2.,b=3.; gauge_new::branch_amplitudes(state.c,a,b); return id==0 ? a : b;
            }
            if(gaugePhaseMode() && id==5)return state.seed.real();
            if(torusCrossMode() && id==5)return state.seed.real();
            if(identity20Mode() && id==5)return state.seed.real();
            if(gaugePhaseMode() && id==6)return state.seed.imag();
            if(a48Mode() && id==6)return amp::a48_cutoff(state.spectralD);
            if(id==7)return state.hue;
            if(id==8)return state.bands;
            if(id==0)return state.c.real();
            if(id==1)return state.c.imag();
            if(id==2)return state.iterations;
            if(id==3)return state.alpha.real();
            if(id==4 && (nseBTenMode() || nseBNextMode() || torusCrossMode() || identity20Mode() || broadMode() || gaugeMode() || a48Mode() || (borelTenMode() && (state.generation==168 || state.generation==172))))return state.alpha.imag();
            return 0;
        }
        if(directQqrhMode()) {
            switch(id) {
                case 0:return state.c.real();case 1:return state.c.imag();case 2:return state.iterations;
                case 3:return state.alpha.real();case 4:return state.alpha.imag();case 5:return state.seed.real();
                case 6:return state.spectralD;case 7:return state.seed.imag();case 8:return state.method+3;
                case 9:return state.generation==6 ? state.qqrhScale : state.qqrhSlope;default:return 0;
            }
        }
        if(connectedLambdaMode()) {
            switch(id) {
                case 0:return state.c.real();case 1:return state.c.imag();case 2:return state.iterations;
                case 3:return state.alpha.real();case 4:return state.alpha.imag();
                case 5:return connectedRhLambdaMode() && state.generation==3 ? -1. : state.seed.real();
                case 6:return state.spectralD;case 7:return state.seed.imag();case 8:return state.method+3;
                case 9:return state.bkqrQuality;case 10:return state.bkqrPrecision;
                case 11:return state.qqrhSlope;default:return 0;
            }
        }
        if(legacyLambdaMode()) {
            switch(id) {
                case 0:return state.c.real();case 1:return state.c.imag();case 2:return state.iterations;
                case 3:return state.alpha.real();case 4:return state.method;case 5:return state.orbitMode;
                case 6:return state.spectralOrder-1;case 7:return state.seed.real();case 8:return state.seed.imag();
                default:return 0;
            }
        }
        if(masterMode()) {
            if(labControls && id<9) {
                const auto &e=state.rhExperiment;
                switch(id) {
                    case 0:return e.power;case 1:return e.gain;case 2:return state.iterations;
                    case 3:return e.relaxation;case 4:return e.memory;case 5:return e.trapRadius;
                    case 6:return e.trapAngle;case 7:return e.exposure;case 8:return e.frequency;
                }
            }
            if(labControls && id==10)return state.rhExperiment.twist;
            if(labControls && id==11)return state.rhExperiment.blend;
            switch(id) {
                case 0:return state.c.real();case 1:return state.c.imag();case 2:return state.iterations;
                case 3:return state.alpha.real();case 4:return state.alpha.imag();
                case 5:return state.seed.real();
                case 6:return state.spectralD;case 7:return state.seed.imag();case 8:return state.spectralOrder+2;
                case 9:return std::isfinite(state.rhLevel) ? state.rhLevel : rhfresh::defaultSettings(state.generation-1).level;
                default:return 0;
            }
        }
        if(directAtlasMode()) {
            switch(id) {
                case 0:return state.c.real();case 1:return state.c.imag();case 2:return state.iterations;
                case 5:return state.hue;case 8:return state.bands;default:return 0;
            }
        }
        if(riemannMode()) {
            switch(id) {
                case 0:return state.riemann.order;case 1:return std::log10(state.riemann.anchor);
                case 2:return state.iterations;case 3:return state.alpha.real();case 4:return state.alpha.imag();
                case 5:return state.hue;case 8:return state.bands;default:return 0;
            }
        }
        if(projectMode()) {
            const auto &t=state.project;
            if(id==2) return state.iterations;
            if(id==5) return state.hue;
            if(id==8) return state.bands;
            if(state.generation==1) {
                if(id==0) return state.c.real(); if(id==1) return state.c.imag();
                if(id==3) return state.alpha.real(); if(id==4) return state.alpha.imag();
                if(id==6) return t.grhDegree; if(id==7) return t.grhRadius;
            }
            if(state.generation==2) return id==0 ? t.piTerms : id==1 ? t.piOffset : 0;
            if(state.generation==3) return id==0 ? t.nseModes : id==1 ? t.nseTime : id==3 ? t.nseSlope : 0;
            if(state.generation==5 && id==0) return t.pcdProbability;
            return 0;
        }
        if (spinMode()) {
            const auto &q=state.quantum;
            const auto &t=state.spin;
            switch(id) {
                case 0:return t.twist; case 1:return t.tilt;
                case 2:return spinAtlas() ? t.gridPower : q.samplePower;
                case 3:return t.damping; case 4:return t.burnPower; case 5:return state.hue;
                case 6:return q.yaw; case 7:return q.pitch; case 8:return q.exposure;
                case 9:return q.zoom; case 10:return t.windowPower; case 11:return q.randomSeed;
            }
        }
        if (sphereMode()) {
            const auto &q=state.quantum;
            switch(id) {
                case 0:return state.sphere.gap; case 1:return state.sphere.lambdaLog;
                case 2:return q.samplePower; case 3:return state.sphere.lambdaPhase;
                case 4:return state.sphere.boost; case 5:return q.yaw; case 6:return q.pitch;
                case 7:return q.exposure; case 8:return q.zoom; case 9:return state.hue;
                case 10:return 0; case 11:return q.randomSeed;
            }
        }
        if (quantumMode()) {
            const auto &q=state.quantum;
            switch(id) {
                case 0:return q.strength; case 1:return q.kick; case 2:return q.samplePower;
                case 3:return q.axisAzimuth; case 4:return q.axisElevation; case 5:return state.hue;
                case 6:return q.yaw; case 7:return q.pitch; case 8:return q.exposure;
                case 9:return q.zoom; case 10:return q.geometry; case 11:return q.randomSeed;
            }
        }
        switch (id) {
        case 0:
            return state.c.real();
        case 1:
            return state.c.imag();
        case 2:
            return state.iterations;
        case 3:
            return state.alpha.real();
        case 4:
            return state.alpha.imag();
        case 5:
            return state.hue;
        case 6:
            return state.family == 11 ? state.spectralD : state.seed.real();
        case 7:
            return state.family == 11 ? state.seed.real() : state.seed.imag();
        case 9:
            return state.spectralWeight;
        case 10:
            return state.spectralOrder;
        case 11:
            return state.seed.imag();
        default:
            return state.bands;
        }
    }
    std::string label(int id) const {
        if(id==100)return "Image exposure = "+num(value(id),3);
        if(qftFieldMode()) {
            static const char* names[]={"Anchor Re(z0)","Anchor Im(z0)","Finite budget N","Operator epsilon","q representation",
                "Echo retention rho","Escape radius R","Kick interval dt","Field gain","Memory time T","Time cursor t (s)","Rate (field units/s)",
                "Hue cycles","Hue rotation (rad)","Saturation","Value gamma","Black point","White point",
                "Drive phase (rad)","Linear kick gain","Quadratic kick gain","Pole coupling gain","Step relaxation","Increment phase (rad)",
                "Domain rotation (rad)","Domain scale","Domain aspect","Domain shear","Radial power","Angular twist",
                "Source gain","Source phase (rad)","Cubic gain","Cubic phase (rad)","Conjugate gain","Conjugate phase (rad)"};
            if(id<0||id>35)return "";
            std::string result=std::string(names[id])+" = "+(id==2?std::to_string(state.iterations):num(value(id),4));
            if(!enabled(id))result+=" / inactive";
            return result;
        }
        if(directQqrhMode()) {
            if(id==5 && (state.generation==1 || state.generation==6))return "Angular x: unused by curvature";
            if(id==8)return "Theta Taylor degree = "+std::to_string(8<<state.method)+" [K]";
            if(id==9)return state.generation==6 ? "Scale kappa = "+num(state.qqrhScale,3) : state.generation==5 ? "Moving-boundary slope m = "+num(state.qqrhSlope,3) : "Slope m: moving-boundary channel only";
            static const char *names[]={"Selected c.real","Selected c.imag","Iteration budget","Fixed eta.real","Fixed eta.imag",
                "Angular x","Shift h","Radius scale b"};
            return std::string(names[id])+" = "+(id==2 ? std::to_string(state.iterations) : num(value(id),4));
        }
        if(connectedLambdaMode()) {
            if(id==5 && connectedQqrhLambdaMode() && state.generation==1)return "Angular x: unused by curvature";
            if(id==5 && connectedRhLambdaMode() && state.generation==3)return "Boundary x = -1 (fixed for Sub_2)";
            if(id==8)return "Theta Taylor degree = "+std::to_string(8<<state.method)+" [K]";
            if(id==9)return "Sampling quality = "+std::to_string(state.bkqrQuality);
            if(id==10)return std::string("Precision preset = ")+bkqrlambda::precisionName(state.bkqrPrecision);
            if(id==11)return state.generation==5 ? "Moving-boundary slope m = "+num(state.qqrhSlope,3) : "Slope m: moving-boundary channel only";
            static const char *names[]={"RH host c.real","RH host c.imag","Step budget","Inner eta.real","Inner eta.imag",
                "Angular x","Shift h","Radius scale b"};
            return std::string(names[id])+" = "+(id==2 ? std::to_string(state.iterations) : num(value(id),4));
        }
        if(legacyLambdaMode()) {
            if(id==4) return std::string("Host [F] = ")+bkqrlambda::hostName(state.method);
            if(id==5) return std::string("Branch [B] = ")+bkqrlambda::branchName(state.orbitMode);
            if(id==6) return std::string("Coordinates [C] = ")+bkqrlambda::couplingName(state.spectralOrder-1);
            if(id==7) return "Sampling quality = "+std::to_string(int(state.seed.real()));
            if(id==8) return std::string("Precision preset = ")+bkqrlambda::precisionName(int(state.seed.imag()));
            static const char *names[]={"Host c.real","Host c.imag","Step budget","Host power"};
            return std::string(names[id])+" = "+(id>=2 ? std::to_string(int(value(id))) : num(value(id),4));
        }
        if(masterMode()) {
            if(labControls) {
                static const char *names[]={"Host power","Feedback gain","Iteration budget","Relaxation","Memory",
                    "Trap radius","Trap angle (radians)","Exposure","Color frequency","Level",
                    "Twist (maps 9 / 11)","Blend (maps 10 / 11)"};
                return std::string(names[id])+" = "+((id==0 || id==2) ? std::to_string(int(value(id))) : num(value(id),4));
            }
            if(id==8) return "Theta Taylor degree = "+std::to_string(8<<(state.spectralOrder-1))+" [K]";
            if(state.plane==2 && id==3) return "lambda.real = pixel horizontal axis";
            if(state.plane==2 && id==4) return "lambda.imag = pixel vertical axis";
            static const char *names[]={"Selected c.real","Selected c.imag","Iteration budget","Feedback lambda.real",
                "Feedback lambda.imag","Normalized radius R","Shift h","Radius scale b","Taylor degree","Level"};
            return std::string(names[id])+" = "+(id==2 ? std::to_string(state.iterations) : num(value(id),4));
        }
        if(extraMode()) {
            if(gaugeAmplitudeMode() && (id==0 || id==1))return std::string(id==0 ? "Branch amplitude a = " : "Branch amplitude b = ")+num(value(id),3);
            if(gaugePhaseMode() && (id==5 || id==6))return std::string(id==5 ? "Phase offset A (rad) = " : "Phase offset B (rad) = ")+num(value(id),3);
            if(a48Mode() && id==6)return "Numerical cutoff radius = "+num(value(id),2);
            if(id==7)return "Hue shift = "+num(value(id),3);
            if(id==8)return "Color contrast = "+num(value(id),3);
            if(nseBTenMode() && id==3)return "Shear coupling = "+num(state.alpha.real(),4);
            if(nseBTenMode() && id==4)return "Fourier decay t = "+num(state.alpha.imag(),4);
            if(nseBNextMode() && id==3)return std::string(state.generation==248 ? "Kick gamma = " : "Map coupling = ")+num(state.alpha.real(),4);
            if(nseBNextMode() && id==4)return std::string(nse_b_next::specs[state.generation-239].aux_name)+" = "+num(state.alpha.imag(),4);
            if(torusCrossMode() && id==3)return "Kick gamma = "+num(state.alpha.real(),4);
            if(torusCrossMode() && id==4)return std::string(torus_cross_ten::specs[state.generation-249].aux_name)+" = "+num(state.alpha.imag(),4);
            if(torusCrossMode() && id==5)return "Kick delta = "+num(state.seed.real(),4);
            if(identity20Mode() && id==3) {
                if(state.generation<263) {
                    const auto& p=diagnostic.extraParams.id20_a_prepared;
                    return "Detune = "+num(state.alpha.real(),4)+(p.valid ? " / gamma = "+num(p.gamma,4) : " / gamma unavailable");
                }
                return "Kick gamma = "+num(state.alpha.real(),4);
            }
            if(identity20Mode() && id==4)return std::string(frk_extra::id20_spec(state.generation-259).aux_name)+" = "+num(state.alpha.imag(),4);
            if(identity20Mode() && id==5)return std::string(state.generation<269 ? "Detail log2 gain = " : "Kick delta = ")+num(state.seed.real(),4);
            if(((broadMode() && state.generation>=299 && state.generation<=308) || aDaggerFiveMode()) && id==0)return "gamma.real = "+num(state.c.real(),4);
            if(((broadMode() && state.generation>=299 && state.generation<=308) || aDaggerFiveMode()) && id==1)return "gamma.imag = "+num(state.c.imag(),4);
            if(broadMode() && id==3)return std::string(frk_extra::broad_strength_name(state.generation-279))+" = "+num(state.alpha.real(),4);
            if(broadMode() && id==4) {const auto& s=frk_extra::broad_spec(state.generation-279);return std::string(s.uses_aux?s.aux_name:"Unused")+" = "+(s.aux_integer ? std::to_string(int(std::round(state.alpha.imag()))) : num(state.alpha.imag(),4));}
            if(gaugeMode() && id==3)return "Raw scale log10(B) = "+num(state.alpha.real(),3);
            if(gaugeMode() && id==4)return std::string(frk_extra::gauge_aux_name(state.generation-221))+" = "+std::to_string(int(state.alpha.imag()));
            if(a48Mode() && id==3 && frk_extra::a48_uses_lambda(state.generation-173))return "Map parameter = "+num(state.alpha.real(),4);
            if(a48Mode() && id==4 && frk_extra::a48_uses_aux(state.generation-173))return std::string(frk_extra::a48_aux_name(state.generation-173))+" = "+num(state.alpha.imag(),4);
            if(borelTenMode() && state.generation==168 && id==3)return "Interpolation lambda = "+num(state.alpha.real(),4);
            if(borelTenMode() && state.generation==168 && id==4)return "Interpolation degree d = "+std::to_string(int(state.alpha.imag()));
            if(borelTenMode() && state.generation==171 && id==3)return "Memory delta = "+num(state.alpha.real(),4);
            if(borelTenMode() && state.generation==172 && id==3)return "Fourier lambda = "+num(state.alpha.real(),4);
            if(borelTenMode() && state.generation==172 && id==4)return "Heat time t = "+num(state.alpha.imag(),4);
            if(aTenMode() && state.generation==153 && id==3)return "Gradient step tau = "+num(state.alpha.real(),4);
            if(aTenMode() && state.generation==161 && id==0)return "Initial w.real = "+num(state.c.real(),4);
            if(aTenMode() && state.generation==161 && id==1)return "Initial w.imag = "+num(state.c.imag(),4);
            if(aTenMode() && state.generation==162 && id==0)return "Symbol parameter c.real = "+num(state.c.real(),4);
            if(aTenMode() && state.generation==162 && id==1)return "Symbol parameter c.imag = "+num(state.c.imag(),4);
            if(jetExtraMode() && state.generation==144 && id==3)return "Stream level sigma = "+num(state.alpha.real(),4);
            if(jetExtraMode() && state.generation==145 && id==0)return "Newton seed.real = "+num(state.c.real(),4);
            if(jetExtraMode() && state.generation==145 && id==1)return "Newton seed.imag = "+num(state.c.imag(),4);
            if(jetExtraMode() && (state.generation==148 || state.generation==149) && id==3)return "Sheet correction lambda = "+num(state.alpha.real(),4);
            if(jetExtraMode() && (state.generation==150 || state.generation==152) && id==3)return "Transfer coupling scale = "+num(state.alpha.real(),4);
            if(feffAMode() && state.generation==132 && id==2)return "Direct stream field / no iterations";
            if(feffAMode() && (state.generation==126 || state.generation==127) && id==3)return "Derivative order n = "+std::to_string(int(std::round(state.alpha.real())));
            if(feffAMode() && state.generation==130 && id==3)return "Fibonacci coupling scale = "+num(state.alpha.real(),4);
            if(feffAMode() && state.generation==131 && id==0)return "Kick tau = "+num(state.c.real(),4);
            if(feffAMode() && state.generation==131 && id==3)return "Kick kappa = "+num(state.alpha.real(),4);
            if(feffAMode() && state.generation==132 && id==0)return "Field amplitude = "+num(state.c.real(),4);
            if(nseNewMode() && state.generation>=124 && id==2)return "3D depth 12 / 64 samples per ray";
            if(id==3 && hilbertMode())return "Scaled radius R = "+num(state.alpha.real(),4)+" (r=200R)";
            if(hilbertField() && id==2)return "Direct Hilbert field / no iterations";
            if(id==0 && eightyMode() && state.generation==98)return "Seed z0.real = "+num(state.c.real(),4);
            if(id==1 && eightyMode() && state.generation==98)return "Seed z0.imag = "+num(state.c.imag(),4);
            if(nseNewMode() && id==0 && enabled(id))return std::string(state.generation==122 ? "Axial z.real = " : "Offset c.real = ")+num(state.c.real(),4);
            if(nseNewMode() && id==1 && enabled(id))return std::string(state.generation==122 ? "Axial z.imag = " : "Offset c.imag = ")+num(state.c.imag(),4);
            if(nseNewMode() && id==3 && enabled(id)) {
                const char* label=(state.generation==111 || state.generation==116)?"beta*t = ":state.generation==112?"t (beta=1) = ":(state.generation==121 || state.generation==125)?"model kappa = ":state.generation==122?"log(tau) = ":state.generation==124?"view tilt (radians) = ":"parameter = ";
                return std::string(label)+num(state.alpha.real(),4);
            }
            if(id==0)return enabled(id)?((structuralMode() && state.generation==25) || (twentyMode() && (state.generation==41 || state.generation==44))?"Potential V.real = ":"Selected c.real = ")+num(state.c.real(),4):"c not used by this map";
            if(id==1)return enabled(id)?((structuralMode() && state.generation==25) || (twentyMode() && (state.generation==41 || state.generation==44))?"Potential V.imag = ":"Selected c.imag = ")+num(state.c.imag(),4):"c not used by this map";
            if(id==2)return "Iteration budget = "+std::to_string(state.iterations);
            if(id==3)return enabled(id)?"Real deformation lambda = "+num(state.alpha.real(),4):"No deformation for this map";
            return "Original standalone controls / not used by this candidate";
        }
        if(tripleMode()) {
            if(id==3)return state.generation==1 ? "Conjugate cubic iteration" : state.generation==2 ? "Two alternating quadratic phases" : "Quadratic + moment pole";
            if(id==4)return "Coefficients fixed by RH moments";
            if(id==6)return "Atlas: all finite critical orbits";
            if(id==7)return "Finite nonescape: unresolved";
            static const char *names[]={"Selected c.real","Selected c.imag","Iteration budget","","","Palette shift","","","Band frequency"};
            if(id==2&&state.generation==2)return "Return cycles = "+std::to_string(state.iterations);
            return std::string(names[id])+" = "+(id==2 ? std::to_string(state.iterations) : num(value(id),4));
        }
        if(quotientMode()) {
            if(id==3) return "Direct rational: lambda*(z-b-1/z)+c";
            if(id==4) return "lambda and b fixed by RH moments";
            if(id==6) return "Critical +/-i; pole 0 -> infinity";
            if(id==7) return "Finite nonescape: unresolved";
            static const char *names[]={"Selected c.real", "Selected c.imag", "Iteration budget", "", "",
                "Palette shift", "", "", "Band frequency"};
            return std::string(names[id])+" = "+(id==2 ? std::to_string(state.iterations) : num(value(id),4));
        }
        if(cubicMode()) {
            if(id==3) return "Direct cubic: z^3 - A*z + c";
            if(id==4) return "A fixed by five RH moments";
            if(id==6) return "Atlas follows both critical points";
            if(id==7) return "Nonescape within budget: unresolved";
            static const char *names[]={"Selected c.real", "Selected c.imag", "Iteration budget", "", "",
                "Palette shift", "", "", "Band frequency"};
            return std::string(names[id])+" = "+(id==2 ? std::to_string(state.iterations) : num(value(id),4));
        }
        if(riemannMode()) {
            if(state.generation>=4 && id==0) return "H2 / five fixed moments";
            if(state.generation>=4 && id==1) return "Anchor: witness diagnostics only";
            if(state.generation>=4 && id==6) return state.generation==7 ? "Coordinate: Joukowski sheets" : "Coordinate: z=(q-mu)/sigma";
            if(state.generation>=4 && id==7) return "Fixed moment polynomial / image metadata";
            if(id==0) return "Finite moment order = H"+std::to_string(state.riemann.order)+
                (state.riemann.order==1 ? " / 2 nodes" : " / 3 nodes");
            if(id==1) return state.riemann.order==2 ? "log10 anchor = "+num(value(id),4) : "Anchor: H2 only";
            if(id==6) return state.generation==1 ? "Coordinate: q / q_max" : "Cubic: (27/4) z (1-z)^2";
            if(id==7) return "Witness data saved with each image";
            static const char *names[]={"Order", "Anchor", "Iteration budget", "Relaxation.real", "Relaxation.imag",
                "Palette shift", "Coordinate", "Witness", "Band frequency"};
            return std::string(names[id])+" = "+(id==2 ? std::to_string(state.iterations) : num(value(id),4));
        }
        if(projectMode()) {
            if(!enabled(id)) return "Fixed by this project map";
            std::array<std::string,9> names={"Offset a.real", "Offset a.imag", "Iteration budget", "Multiplier b.real",
                "Multiplier b.imag", "Palette shift", "GRH approximation degree", "GRH coefficient scale", "Band frequency"};
            if(state.generation==2) {names[0]="Actual pi digit pairs";names[1]="Pair offset from 1024";}
            if(state.generation==3) {names[0]="NSE mode count";names[1]="Diffusion time nu*t";names[3]="Energy slope";}
            if(state.generation==5) names[0]="q=2 probability p";
            const bool integral=id==2 || (state.generation==1 && id==6) || (state.generation==2 && id<2) || (state.generation==3 && id==0);
            return names[id]+" = "+(integral ? std::to_string(int(value(id))) : num(value(id),state.generation==3 && id==1 ? 6 : 4));
        }
        if (spinMode()) {
            static const char *names[]={"Twist k", "Tilt beta", "Sample budget", "Damping tau", "Burn-in",
                "Palette shift", "View yaw", "View pitch", "Exposure", "View zoom", "Lyapunov window", "Initial seed"};
            if (id==0 || id==3) return std::string(spinAtlas() ? "Selected " : "")+names[id]+" = "+num(value(id),4);
            if (id==2) return std::string(spinAtlas() ? "Grid width" : "Sample budget")+" = 2^"+
                std::to_string(int(value(id)))+" / "+std::to_string(uint64_t(1)<<int(value(id)));
            if (id==4 || id==10) return std::string(names[id])+" = 2^"+std::to_string(int(value(id)))+
                " / "+std::to_string(uint64_t(1)<<int(value(id)));
            if (id==11) return std::string(names[id])+" = "+std::to_string(state.quantum.randomSeed);
            if (!enabled(id)) return std::string(names[id])+(id==5 ? ": fixed signed colours" : ": sphere views");
            return std::string(names[id])+" = "+num(value(id),3);
        }
        if (sphereMode()) {
            static const char *names[]={"Circle separation", "log10 |lambda|", "Sample budget",
                "Lambda phase (radians)", "Conformal display boost", "View yaw", "View pitch",
                "Density exposure", "View zoom", "Palette shift", "Construction", "Replay seed"};
            if (id==10) return state.generation==3 ? "Construction: 6 inverse branches" : "Construction: tetrahedral circles";
            if (!enabled(id)) return std::string(names[id])+(id==0 ? ": Schottky only" : ": McMullen only");
            if (id==2) return std::string(names[id])+" = 2^"+std::to_string(state.quantum.samplePower)+
                " / "+std::to_string(uint64_t(1)<<state.quantum.samplePower);
            if (id==11) return std::string(names[id])+" = "+std::to_string(state.quantum.randomSeed);
            return std::string(names[id])+" = "+num(value(id),3);
        }
        if (quantumMode()) {
            static const char *names[]={"Measurement strength", "Unitary kick (radians)", "Sample budget",
                "Kick axis azimuth", "Kick axis elevation", "Palette shift", "View yaw", "View pitch",
                "Density exposure", "View zoom", "Measurement geometry", "Replay seed"};
            if (id==2) return std::string(names[id])+" = 2^"+std::to_string(state.quantum.samplePower)+
                " / "+std::to_string(uint64_t(1)<<state.quantum.samplePower);
            if (id==10) return std::string(names[id])+" = "+quantum::geometryName(state.quantum.geometry);
            if (id==11) return std::string(names[id])+" = "+std::to_string(state.quantum.randomSeed);
            return std::string(names[id])+" = "+num(value(id),3);
        }
        std::array<std::string, 12> names = {"Offset c.real",   "Offset c.imag",   "Iteration budget",
                                            "Multiplier.real", "Multiplier.imag", "Palette shift",
                                            "Seed.real",       "Seed.imag",       "Band frequency",
                                            "Middle atom weight", "Jet order s", "Parameter seed.imag"};
        if (state.family == 1) {
            names[0] = "Branch a.real";
            names[1] = "Branch a.imag";
            names[3] = "Branch b.real";
            names[4] = "Branch b.imag";
        }
        if (state.family == 4) {
            names[0] = "Feedback.real";
            names[1] = "Feedback.imag";
            names[3] = "Relaxation.real";
            names[4] = "Relaxation.imag";
        }
        if (state.family == 3) {
            names[0] = "Embedding q.real";
            names[1] = "Embedding q.imag";
            names[3] = "Relaxation.real";
            names[4] = "Relaxation.imag";
        }
        if (state.family == 2 || state.family >= 5) {
            names[0] = "Target.real";
            names[1] = "Target.imag";
            names[3] = "Relaxation.real";
            names[4] = "Relaxation.imag";
        }
        if (state.family == 7 || state.family == 8) {
            names[0] = "Normalized target.real";
            names[1] = "Normalized target.imag";
        }
        if (state.family == 9) {
            names[0] = "Fixed by observable"; names[1] = "Fixed by observable";
            names[2] = "Direct diagnostic"; names[3] = "Fixed by observable"; names[4] = "Fixed by observable";
            names[5] = "Phase palette shift"; names[6] = "Shared parameter plane"; names[7] = "Shared parameter plane";
            names[8] = "Contour / phase frequency";
        }
        if (state.family == 10) {
            names[0] = "Phase kick kappa"; names[1] = "Phase twist tau";
            names[3] = "Newton relaxation.real"; names[4] = "Newton relaxation.imag";
            names[6] = "Seed.real"; names[7] = "Seed.imag"; names[8] = "Flow ribbon frequency";
        }
        if (state.family == 11) {
            names[0] = "Offset c.real"; names[1] = "Offset c.imag";
            names[3] = "Feedback eta.real"; names[4] = "Feedback eta.imag";
            names[6] = "Spectral spacing d"; names[7] = "Parameter seed.real";
            names[8] = "Colour frequency";
        }
        if (!enabled(id)) {
            if (id == 6 || id == 7 || id == 11)
                return names[id] +
                       (state.family ? ": used in parameter planes" : ": select Seed in parameter plane");
            return names[id] + ": pixel " + ((id == 0 || id == 3) ? "horizontal" : "vertical") + " axis";
        }
        return names[id] + " = " + (id == 2 ? std::to_string(state.iterations) : id == 10 ? std::to_string(state.spectralOrder) : num(value(id), 3));
    }
    // WORKFLOW[WF04]: extra-mode/exposure updates now compare canonical stored values
    // before requesting work; explicit prerender slots still materialize base-state
    // frames. General transactions remain pending; preserve batching and load domains.
    void setValue(int id, double v) {
        if (!std::isfinite(v) || !enabled(id))
            return;
        const bool pausedPlayback=qftFieldMode()&&qftPlaying;
        if(pausedPlayback)qftPause(false);
        if(id==100) {
            const auto update=native_control_updates::prepare(state.displayExposure,v,.25,2.);
            if(!native_control_updates::should_submit(update,audioCacheInternal)){
                if(pausedPlayback){refresh();request();}return;
            }
            state.displayExposure=update.value;
            state.preset=-1;
            request(true);
            return;
        }
        const auto availableSliders=sliders();
        Slider sl{};
        if(qftFieldMode()){
            const auto foundSlider=std::find_if(availableSliders.begin(),availableSliders.end(),
                [&](const Slider& slider){return slider.id==id;});
            if(foundSlider==availableSliders.end())return;
            sl=*foundSlider;
        }else{
            if(id<0||std::size_t(id)>=availableSliders.size())return;
            sl=availableSliders[std::size_t(id)];
        }
        v = std::clamp(v, sl.lo, sl.hi);
        if(qftFieldMode()) {
            if(id==2)v=std::round(v);
            if(value(id)==v&&!audioCacheInternal){if(pausedPlayback){refresh();request();}return;}
            switch(id) {
                case 0:state.c.real(v);break;case 1:state.c.imag(v);break;case 2:state.iterations=int(v);break;
                case 3:state.alpha.real(v);break;case 4:state.alpha.imag(v);break;case 5:state.seed.real(v);break;
                case 6:state.spectralD=v;break;case 7:state.seed.imag(v);break;case 8:state.bands=v;break;case 9:state.spectralWeight=v;break;
                case 10:state.qftTime=v;break;case 11:state.qftTimeRate=v;break;
                case 12:state.qftColorCycles=v;break;case 13:state.qftColorShift=v;break;
                case 14:state.qftColorSaturation=v;break;case 15:state.qftColorGamma=v;break;
                case 16:state.qftColorBlack=v;break;case 17:state.qftColorWhite=v;break;
                case 18:state.qftDrivePhase=v;break;case 19:state.qftLinearGain=v;break;
                case 20:state.qftQuadraticGain=v;break;case 21:state.qftPoleGain=v;break;
                case 22:state.qftStepRelaxation=v;break;case 23:state.qftIncrementPhase=v;break;
                case 24:state.qftDomainRotation=v;break;case 25:state.qftDomainScale=v;break;
                case 26:state.qftDomainAspect=v;break;case 27:state.qftDomainShear=v;break;
                case 28:state.qftRadialPower=v;break;case 29:state.qftAngularTwist=v;break;
                case 30:state.qftSourceGain=v;break;case 31:state.qftSourcePhase=v;break;
                case 32:state.qftCubicGain=v;break;case 33:state.qftCubicPhase=v;break;
                case 34:state.qftConjugateGain=v;break;case 35:state.qftConjugatePhase=v;break;
                default:return;
            }
            qftmain::clampTime(state);
            state.preset=-1;orbitVisible=false;refresh();request(id==8);return;
        }
        if(extraMode()) {
            using Encoding=native_control_updates::Encoding;
            const auto apply=[&](double current,Encoding encoding,auto store) {
                const auto update=native_control_updates::prepare(current,v,sl.lo,sl.hi,encoding);
                if(!native_control_updates::should_submit(update,audioCacheInternal))return false;
                store(update.value);return true;
            };
            bool submit=false;
            if(gaugeAmplitudeMode() && id==0)submit=apply(state.c.real(),Encoding::GaugeAmplitude2,[&](double n){state.c.real(n);});
            else if(gaugeAmplitudeMode() && id==1)submit=apply(state.c.imag(),Encoding::GaugeAmplitude3,[&](double n){state.c.imag(n);});
            else if(gaugePhaseMode() && id==5)submit=apply(state.seed.real(),Encoding::Real,[&](double n){state.seed.real(n);});
            else if(torusCrossMode() && id==5)submit=apply(state.seed.real(),Encoding::Real,[&](double n){state.seed.real(n);});
            else if(identity20Mode() && id==5)submit=apply(state.seed.real(),Encoding::Real,[&](double n){state.seed.real(n);});
            else if(gaugePhaseMode() && id==6)submit=apply(state.seed.imag(),Encoding::Real,[&](double n){state.seed.imag(n);});
            else if(a48Mode() && id==6)submit=apply(state.spectralD,Encoding::A48Cutoff,[&](double n){state.spectralD=n;});
            else if(id==7)submit=apply(state.hue,Encoding::Real,[&](double n){state.hue=n;});
            else if(id==8)submit=apply(state.bands,Encoding::Real,[&](double n){state.bands=n;});
            else if(id==0)submit=apply(state.c.real(),Encoding::Real,[&](double n){state.c.real(n);});
            else if(id==1)submit=apply(state.c.imag(),Encoding::Real,[&](double n){state.c.imag(n);});
            else if(id==2)submit=apply(state.iterations,Encoding::Iterations16,[&](double n){state.iterations=int(n);});
            else if(id==3)submit=apply(state.alpha.real(),feffAMode() && native_control_updates::feff_order_control(state.generation,id) ? Encoding::Integer : Encoding::Real,[&](double n){state.alpha.real(n);});
            else if(id==4 && gaugeMode())submit=apply(state.alpha.imag(),Encoding::Integer,[&](double n){state.alpha.imag(n);});
            else if(id==4 && nseBTenMode())submit=apply(state.alpha.imag(),Encoding::Real,[&](double n){state.alpha.imag(n);});
            else if(id==4 && nseBNextMode())submit=apply(state.alpha.imag(),Encoding::Real,[&](double n){state.alpha.imag(n);});
            else if(id==4 && torusCrossMode())submit=apply(state.alpha.imag(),Encoding::Real,[&](double n){state.alpha.imag(n);});
            else if(id==4 && identity20Mode())submit=apply(state.alpha.imag(),Encoding::Real,[&](double n){state.alpha.imag(n);});
            else if(id==4 && broadMode())submit=apply(state.alpha.imag(),frk_extra::broad_spec(state.generation-279).aux_integer ? Encoding::Integer : Encoding::Real,[&](double n){state.alpha.imag(n);});
            else if(id==4 && a48Mode())submit=apply(state.alpha.imag(),frk_extra::a48_aux_integer(state.generation-173) ? Encoding::Integer : Encoding::Real,[&](double n){state.alpha.imag(n);});
            else if(id==4 && borelTenMode() && (state.generation==168 || state.generation==172))submit=apply(state.alpha.imag(),state.generation==168 ? Encoding::Integer : Encoding::Real,[&](double n){state.alpha.imag(n);});
            if(!submit)return;
            state.preset=-1;refresh();request(id==7 || id==8);return;
        }
        if(directQqrhMode()) {
            if(id==0)state.c.real(v);else if(id==1)state.c.imag(v);
            else if(id==2)state.iterations=std::clamp(int(std::round(v/16))*16,32,1024);
            else if(id==3)state.alpha.real(v);else if(id==4)state.alpha.imag(v);
            else if(id==5)state.seed.real(v);else if(id==6)state.spectralD=v;else if(id==7)state.seed.imag(v);
            else if(id==8)state.method=std::clamp(int(std::round(v))-3,0,2);
            else if(id==9) {
                if(state.generation==6)state.qqrhScale=std::clamp(v,.25,4.);
                else state.qqrhSlope=std::clamp(v,0.,64.);
            }
            state.preset=-1;refresh();request();return;
        }
        if(connectedLambdaMode()) {
            if(id==0)state.c.real(v);else if(id==1)state.c.imag(v);
            else if(id==2)state.iterations=std::clamp(int(std::round(v/16))*16,32,4096);
            else if(id==3)state.alpha.real(v);else if(id==4)state.alpha.imag(v);
            else if(id==5)state.seed.real(v);else if(id==6)state.spectralD=v;else if(id==7)state.seed.imag(v);
            else if(id==8)state.method=std::clamp(int(std::round(v))-3,0,2);
            else if(id==9)state.bkqrQuality=std::clamp(int(std::round(v)),0,2);
            else if(id==10)state.bkqrPrecision=std::clamp(int(std::round(v)),0,4);
            else if(id==11)state.qqrhSlope=std::clamp(v,0.,64.);
            state.preset=-1;orbitVisible=false;refresh();request();return;
        }
        if(legacyLambdaMode()) {
            if(id==0)state.c.real(v);else if(id==1)state.c.imag(v);
            else if(id==2)state.iterations=std::clamp(int(std::round(v/16))*16,32,4096);
            else if(id==3)state.alpha=C(std::clamp(int(std::round(v)),2,8),0);
            else if(id==4)state.method=std::clamp(int(std::round(v)),0,4);
            else if(id==5)state.orbitMode=std::clamp(int(std::round(v)),0,2);
            else if(id==6)state.spectralOrder=std::clamp(int(std::round(v)),0,2)+1;
            else if(id==7)state.seed.real(std::clamp(int(std::round(v)),0,2));
            else if(id==8)state.seed.imag(std::clamp(int(std::round(v)),0,4));
            state.preset=-1;orbitVisible=false;refresh();request();return;
        }
        if(masterMode()) {
            if(labControls && (id==10 || id==11)) {
                if(id==10)state.rhExperiment.twist=v;else state.rhExperiment.blend=v;
                state.preset=-1;refresh();request();return;
            }
            if(labControls && id<9) {
                auto &e=state.rhExperiment;
                switch(id) {
                    case 0:e.power=std::clamp(int(std::round(v)),2,6);break;
                    case 1:e.gain=v;break;
                    case 2:state.iterations=std::clamp(int(std::round(v/16))*16,32,1024);break;
                    case 3:e.relaxation=v;break;case 4:e.memory=v;break;case 5:e.trapRadius=v;break;
                    case 6:e.trapAngle=v;break;case 7:e.exposure=v;break;case 8:e.frequency=v;break;
                }
                state.preset=-1;refresh();request(id==7 || id==8);return;
            }
            if(id==0) state.c.real(v);
            else if(id==1) state.c.imag(v);
            else if(id==2) state.iterations=std::clamp(int(std::round(v/16))*16,32,1024);
            else if(id==3) state.alpha.real(v);
            else if(id==4) state.alpha.imag(v);
            else if(id==5) state.seed.real(v);
            else if(id==6) state.spectralD=v;
            else if(id==7) state.seed.imag(v);
            else if(id==8) state.spectralOrder=std::clamp(int(std::round(v))-2,1,3);
            else if(id==9) state.rhLevel=v;
            if(id!=2) state.preset=-1;
            refresh();request();return;
        }
        if(directAtlasMode()) {
            if(id==0) state.c.real(v);
            else if(id==1) state.c.imag(v);
            else if(id==2) state.iterations=std::clamp(int(std::round(v/16))*16,32,1024);
            else if(id==5) state.hue=v;
            else if(id==8) state.bands=v;
            if(id<2) state.preset=-1;
            refresh();request();return;
        }
        if(riemannMode()) {
            if(id==0) state.riemann.order=std::clamp(int(std::round(v)),1,2);
            else if(id==1) state.riemann.anchor=std::clamp(std::pow(10.,v),1e-6,1e-3);
            else if(id==2) state.iterations=std::clamp(int(std::round(v/16))*16,32,1024);
            else if(id==3 || id==4) {
                C relaxation=state.alpha;
                if(id==3) relaxation.real(v);else relaxation.imag(v);
                const double magnitude=std::abs(relaxation);
                if(magnitude>2) relaxation*=(2-1e-12)/magnitude;
                if(std::abs(relaxation)<1e-12) relaxation=C(.001,0);
                state.alpha=relaxation;
            } else if(id==5) state.hue=v;
            else if(id==8) state.bands=v;
            if(id!=2 && id!=5 && id!=8) state.preset=-1;
            refresh();request();return;
        }
        if(projectMode()) {
            auto &t=state.project;
            if(id==2) state.iterations=std::clamp(int(std::round(v/16))*16,32,1024);
            else if(id==5) state.hue=v;
            else if(id==8) state.bands=v;
            else if(state.generation==1) {
                if(id==0) state.c.real(v); else if(id==1) state.c.imag(v);
                else if(id==3) state.alpha.real(v); else if(id==4) state.alpha.imag(v);
                else if(id==6) t.grhDegree=std::clamp(int(std::round(v/2))*2,12,48);
                else if(id==7) t.grhRadius=v;
                if(std::abs(state.alpha)<1e-12) state.alpha=C(.001,0);
            } else if(state.generation==2) {
                if(id==0) {t.piTerms=std::clamp(int(std::round(v)),16,256);t.piOffset=std::min(t.piOffset,1024-t.piTerms);}
                else if(id==1) t.piOffset=std::clamp(int(std::round(v)),0,1024-t.piTerms);
            } else if(state.generation==3) {
                if(id==0) t.nseModes=std::clamp(int(std::round(v)),4,7);
                else if(id==1) t.nseTime=v; else if(id==3) t.nseSlope=v;
            } else if(state.generation==5 && id==0) t.pcdProbability=v;
            if(id!=2 && id!=5 && id!=8) state.preset=-1;
            refresh();request();return;
        }
        if (spinMode()) {
            auto &q=state.quantum;
            auto &t=state.spin;
            switch(id) {
                case 0:t.twist=v;break; case 1:t.tilt=v;break;
                case 2:if(spinAtlas()) t.gridPower=std::clamp(int(std::round(v)),5,8);
                       else q.samplePower=std::clamp(int(std::round(v)),14,23);break;
                case 3:t.damping=v;break; case 4:t.burnPower=std::clamp(int(std::round(v)),6,13);break;
                case 5:state.hue=v;break; case 6:q.yaw=v;break; case 7:q.pitch=v;break;
                case 8:q.exposure=v;break; case 9:q.zoom=v;break;
                case 10:t.windowPower=std::clamp(int(std::round(v)),5,11);break;
                case 11:q.randomSeed=uint32_t(std::round(v));break;
            }
            if (id<5 || id==10 || id==11) state.preset=-1;
            refresh();request();return;
        }
        if (sphereMode()) {
            auto &q=state.quantum;
            switch(id) {
                case 0:state.sphere.gap=v;break; case 1:state.sphere.lambdaLog=v;break;
                case 2:q.samplePower=std::clamp(int(std::round(v)),14,23);break;
                case 3:state.sphere.lambdaPhase=v;break; case 4:state.sphere.boost=v;break;
                case 5:q.yaw=v;break; case 6:q.pitch=v;break; case 7:q.exposure=v;break;
                case 8:q.zoom=v;break; case 9:state.hue=v;break;
                case 11:q.randomSeed=uint32_t(std::round(v));break;
            }
            if (id==0 || id==1 || id==3 || id==4 || id==11) state.preset=-1;
            refresh();request();return;
        }
        if (quantumMode()) {
            auto &q=state.quantum;
            switch(id) {
                case 0:q.strength=v;break; case 1:q.kick=v;break;
                case 2:q.samplePower=std::clamp(int(std::round(v)),14,23);break;
                case 3:q.axisAzimuth=v;break; case 4:q.axisElevation=v;break;
                case 5:state.hue=v;break; case 6:q.yaw=v;break; case 7:q.pitch=v;break;
                case 8:q.exposure=v;break; case 9:q.zoom=v;break;
                case 10:q.geometry=std::clamp(int(std::round(v)),0,3);break;
                case 11:q.randomSeed=uint32_t(std::round(v));break;
            }
            if (id<5 || id==10 || id==11) state.preset=-1;
            refresh(); request(); return;
        }
        switch (id) {
        case 0:
            state.c.real(v);
            break;
        case 1:
            state.c.imag(v);
            break;
        case 2:
            state.iterations = std::clamp(int(std::round(v / 16)) * 16, 32, 1024);
            break;
        case 3:
            state.alpha.real(v);
            break;
        case 4:
            state.alpha.imag(v);
            break;
        case 5:
            state.hue = v;
            break;
        case 6:
            if (state.family == 11) state.spectralD = v;
            else state.seed.real(v);
            break;
        case 7:
            if (state.family == 11) state.seed.real(v);
            else state.seed.imag(v);
            break;
        case 8:
            state.bands = v;
            break;
        case 9:
            state.spectralWeight = v;
            break;
        case 10:
            state.spectralOrder = std::clamp(int(std::round(v)), 1, 3);
            break;
        case 11:
            state.seed.imag(v);
            break;
        }
        if ((id < 5 && id != 2) || (state.family == 11 && (id == 6 || id == 7 || id >= 9)))
            state.preset = -1;
        refresh();
        request();
    }
    void moveSlider(int x) {
        const auto available=sliders();
        const auto it=std::find_if(available.begin(),available.end(),[&](const Slider& s){return s.id==active;});
        if(it==available.end())return;
        const auto sl=*it;
        double t = double(x - sl.box.x - sc(8)) / std::max(20, sl.box.w - sc(16));
        setValue(active, sl.lo + std::clamp(t, 0., 1.) * (sl.hi - sl.lo));
    }
    Box audioPanelBox() const { return {width-sc(300),0,sc(300),height}; }
    Box audioToggleBox() const { return {width-sc(280),cy(4),sc(105),sc(23)}; }
    Box audioButton(int i) const {
        const auto b=audioPanelBox();
        return {b.x+sc(10)+i*sc(70),sc(36),sc(64),sc(26)};
    }
    Box audioCloseBox() const {const auto b=audioPanelBox();return {b.x+b.w-sc(60),sc(5),sc(50),sc(25)};}
    Box audioPageBox() const {const auto b=audioPanelBox();return {b.x+sc(10),sc(5),sc(165),sc(25)};}
    int audioRowPitch() const { return std::max(sc(25),std::min(sc(39),(height-sc(150))/11)); }
    Box audioControlBox(int i) const {
        const auto b=audioPanelBox();return {b.x+sc(12),sc(122)+i*audioRowPitch(),b.w-sc(24),audioRowPitch()};
    }
    Box audioTrackBox(int i) const {
        const auto b=audioControlBox(i);
        if(b.h<sc(33)) {const int x=b.x+b.w*3/5;return {x,b.y+b.h/2,std::max(1,b.x+b.w-sc(5)-x),1};}
        return {b.x+sc(5),b.y+b.h-sc(9),std::max(1,b.w-sc(10)),1};
    }
    Box circleModeBox() const {
        const auto b=audioControlBox(7);return {b.x,b.y,b.w,sc(26)};
    }
    bool audioTargetValid() const {
        if(audioTarget<0 || inCatalogue || audioFamily!=state.family || audioGeneration!=state.generation ||
           audioPlane!=state.plane || audioLabControls!=labControls || !enabled(audioTarget))return false;
        for(const auto& s:sliders())if(s.id==audioTarget)return true;
        return false;
    }
    static double circleNow() {
        return std::chrono::duration<double>(Clock::now().time_since_epoch()).count();
    }
    // WORKFLOW[WF04]: circle axes require enabled, independent continuous controls.
    // Keep integer/enum exclusions and semantic eligibility with parameter metadata;
    // a storage field named c does not establish a valid selected-c trajectory.
    bool circleSliderContinuous(int id) const {
        if(!enabled(id))return false;
        if(id==100)return true; // final image exposure
        if(state.family==20) {
            if(labControls) {
                const int map=state.rhExperiment.map;
                if(id==4)return map==4||map==8;
                if(id==10)return map==9||map==11;
                if(id==11)return map==10||map==11;
                return id==1||id==3||id==5||id==6||id==7||id==8||id==9;
            }
            return ((id==0||id==1) && state.plane!=0)||id==3||id==4||id==5||id==6||id==7||id==9;
        }
        if(state.family!=25)return false;
        if(identity20Mode())return enabled(id) && (id==3 || id==4 || id==5 || id==7 || id==8);
        if(id==0||id==1)return !(state.generation<=14 && state.plane==0);
        if(id==3)return !(feffAMode() && (state.generation==126 || state.generation==127));
        if(id==4) {
            if(gaugeMode())return false;
            if(broadMode())return !frk_extra::broad_spec(state.generation-279).aux_integer;
            if(a48Mode())return !frk_extra::a48_aux_integer(state.generation-173);
            return !(borelTenMode() && state.generation==168);
        }
        if(id==5)return gaugePhaseMode() || torusCrossMode();
        if(id==6)return gaugePhaseMode() || a48Mode();
        return id==7||id==8;
    }
    bool circleSliderAxes(slider_circle::Axis& x,slider_circle::Axis& y,bool allowOutside=false) const {
        if(inCatalogue || circleSliderX<0 || circleSliderY<0 || circleSliderX==circleSliderY ||
           sliderFamily!=state.family || sliderGeneration!=state.generation || sliderPlane!=state.plane ||
           sliderLabControls!=labControls || !circleSliderContinuous(circleSliderX) || !circleSliderContinuous(circleSliderY))return false;
        bool haveX=false,haveY=false;
        for(const auto& s:sliders()) {
            if(s.id==circleSliderX) {x={s.lo,s.hi,value(s.id)};haveX=true;}
            if(s.id==circleSliderY) {y={s.lo,s.hi,value(s.id)};haveY=true;}
        }
        if(!haveX || !haveY)return false;
        if(!allowOutside)return slider_circle::valid(x) && slider_circle::valid(y);
        const auto sane=[](const slider_circle::Axis& a) {return std::isfinite(a.lo)&&std::isfinite(a.hi)&&
            std::isfinite(a.value)&&a.hi>a.lo&&std::isfinite(a.hi-a.lo);};
        return sane(x)&&sane(y);
    }
    void circleSliderAutoSelect() {
        circleSliderX=circleSliderY=-1;
        sliderFamily=state.family;sliderGeneration=state.generation;sliderPlane=state.plane;sliderLabControls=labControls;
        // Prefer the two selected complex coordinates, then other independent
        // continuous controls; visual hue/contrast are a named fallback.
        const int candidates[]={0,1,3,4,5,6,7,8,9,10,11,100};
        for(int id:candidates)if(circleSliderContinuous(id)) {
            bool present=false;for(const auto& s:sliders())if(s.id==id){present=true;break;}
            if(!present)continue;
            if(circleSliderX<0)circleSliderX=id;else {circleSliderY=id;break;}
        }
    }
    void circleSliderChoose(int id) {
        if(!circleSliderContinuous(id)) {notice("Select an enabled continuous slider; discrete controls are excluded.");return;}
        if(circle.running())circleStop("Circle stopped: selecting slider axes.");
        if(audioCache.size())audioCacheClear(true);
        if(sliderFamily!=state.family || sliderGeneration!=state.generation || sliderPlane!=state.plane || sliderLabControls!=labControls)
            circleSliderX=circleSliderY=-1;
        sliderFamily=state.family;sliderGeneration=state.generation;sliderPlane=state.plane;sliderLabControls=labControls;
        if(circleSliderX<0 || circleSliderY>=0) {circleSliderX=id;circleSliderY=-1;notice("Slider X selected. Ctrl+Shift-click a different slider for Y.");}
        else if(id==circleSliderX) {circleSliderX=-1;notice("Slider X cleared.");}
        else {circleSliderY=id;notice("Slider axes selected. Press C RUN; CENTER moves both to midpoints.");}
        InvalidateRect(window,nullptr,FALSE);
    }
    void circleSliderCenter() {
        if(circle.running())circleStop("Circle stopped for CENTER.");
        slider_circle::Axis x,y;
        if(!circleSliderAxes(x,y,true)) {circleSliderAutoSelect();if(!circleSliderAxes(x,y,true)){notice("No two continuous sliders are available.");return;}}
        if(audioCache.size())audioCacheClear(true);
        const State old=state;sliderCircleBatch=true;
        try {setValue(circleSliderX,x.lo+(x.hi-x.lo)*.5);setValue(circleSliderY,y.lo+(y.hi-y.lo)*.5);}
        catch(...) {sliderCircleBatch=false;state=old;throw;}
        sliderCircleBatch=false;
        slider_circle::Axis xx,yy;
        if(!circleSliderAxes(xx,yy) || std::abs(xx.value-(x.lo+x.hi)*.5)>1e-9*(1.+x.hi-x.lo) ||
           std::abs(yy.value-(y.lo+y.hi)*.5)>1e-9*(1.+y.hi-y.lo)) {
            state=old;refresh();request();notice("CENTER rejected: these controls are dependent.");return;
        }
        refresh();request();notice("CENTER moved both slider values to their midpoints.");
    }
    bool circlePointMatches() const {
        if(!circleSliderMode)return state.c==circleApplied;
        slider_circle::Axis x,y;
        if(!circleSliderAxes(x,y))return false;
        const auto closeEnough=[](double a,double b,double span){return std::abs(a-b)<=1e-10*(1.+span);};
        return closeEnough(x.value,sliderAppliedX,x.hi-x.lo)&&closeEnough(y.value,sliderAppliedY,y.hi-y.lo);
    }
    bool circleDesiredChanged(C desired) const {
        if(!circleSliderMode)return std::abs(desired-state.c)>1e-10;
        slider_circle::Axis x,y;double a=0.,b=0.;
        if(!circleSliderAxes(x,y)||!slider_circle::map(x,y,desired,a,b,circleSliderFlipX,circleSliderSwap))return true;
        return std::abs(a-x.value)>1e-10*(1.+x.hi-x.lo)||std::abs(b-y.value)>1e-10*(1.+y.hi-y.lo);
    }
    audio_circle::Config circleMotionConfig() const {
        auto c=circleConfig;
        if(circleSliderMode)c.radius=sliderCircleRadius;
        return c;
    }
    // Only candidates for which the selected complex value is genuinely c.
    // Gauge modes repurpose state.c for encoded branch amplitudes and are
    // explicitly excluded. A48's two companion-state aliases are excluded.
    bool circleEligible() const {
        if(inCatalogue)return false;
        if(circleSliderMode) {slider_circle::Axis x,y;return circleSliderAxes(x,y);}
        if(state.family==20)return state.plane==1 || state.plane==2;
        if(state.family!=25 || state.plane!=1)return false;
        const int g=state.generation;
        if(g==1 || g==2 || g==3 || g==8 || g==10 || g==14)return true;
        if(g>=163 && g<=172)return borel_ten::uses_c(g-163);
        if(g>=173 && g<=220 && g!=200 && g!=219)return frk_extra::a48_uses_c(g-173);
        if(g>=229 && g<229+frk_extra::nse_b_ten_count)return true;
        if(g>=239 && g<239+frk_extra::nse_b_next_count)return nse_b_next::specs[g-239].uses_c;
        if(g>=279 && g<279+frk_extra::broad_count)return frk_extra::broad_spec(g-279).uses_c;
        return false;
    }
    bool circleTargetValid() const {
        if(!circleEligible() || circleFamily!=state.family || circleGeneration!=state.generation || circlePlane!=state.plane)return false;
        if(circleSliderMode) {
            slider_circle::Axis x,y;
            return circleSliderAxes(x,y) && sliderLabControls==labControls &&
                   x.lo==sliderXLo && x.hi==sliderXHi && y.lo==sliderYLo && y.hi==sliderYHi;
        }
        return true;
    }
    void circleStop(const char* reason=nullptr) {
        if(!circle.running())return;
        circle.stop();
        // Stop first: clearing an in-flight build can submit a replacement
        // render, and that request must not recursively stop the same circle.
        if(audioCacheCircle && audioCache.size())audioCacheClear(true);
        if(!audioOn)KillTimer(window,AUDIO_TIMER);
        if(reason)notice(reason);
        else InvalidateRect(window,nullptr,FALSE);
    }
    void circleToggle() {
        if(circle.running()) {circleStop("Circular c stopped; RUN re-anchors at the current c.");return;}
        if(circleSliderMode && (sliderFamily!=state.family || sliderGeneration!=state.generation ||
                                sliderPlane!=state.plane || sliderLabControls!=labControls))circleSliderAutoSelect();
        if(!circleEligible()) {
            notice(circleSliderMode ? "Choose two enabled continuous sliders first." : "Circular c needs a supported selected-c Julia/lambda view.");return;
        }
        slider_circle::Axis sx,sy;
        const auto motionConfig=circleMotionConfig();
        C initial=state.c;
        if(circleSliderMode) {
            if(!circleSliderAxes(sx,sy) || motionConfig.radius<=0.) {
                notice("Slider circle needs two in-range controls and positive radius.");return;
            }
            bool fits=false;
            for(int orientation=0;orientation<4 && !fits;++orientation) {
                const bool swap=(orientation&2)!=0,flip=(orientation&1)!=0;
                if(slider_circle::fits(sx,sy,motionConfig.radius,flip,swap)) {
                    circleSliderSwap=swap;circleSliderFlipX=flip;fits=true;
                }
            }
            if(!fits) {notice("Circle exceeds slider bounds: reduce radius or click CENTER.");return;}
            initial=slider_circle::initial(sx,sy,circleSliderFlipX,circleSliderSwap);
        } else if(!std::isfinite(state.c.real()) || !std::isfinite(state.c.imag()) ||
           std::abs(state.c-C(circleConfig.radius,0.))+circleConfig.radius>1e6) {
            notice("Circular c exceeds the saved-view parameter bound; reduce radius.");return;
        }
        if(audioCache.size())audioCacheClear(true);
        audioTarget=-1;
        if(!circle.start(initial,motionConfig,circleNow())) {
            notice("Circular c could not start with these settings.");return;
        }
        circleFamily=state.family;circleGeneration=state.generation;circlePlane=state.plane;
        circleApplied=state.c;
        if(circleSliderMode){sliderAppliedX=sx.value;sliderAppliedY=sy.value;
            sliderXLo=sx.lo;sliderXHi=sx.hi;sliderYLo=sy.lo;sliderYHi=sy.hi;}
        SetTimer(window,AUDIO_TIMER,25,nullptr);
        notice(circleSliderMode ? "Slider circle running from current values; audio modulates speed." : "Circular c running; audio modulates speed. Circle starts at current c.");
    }
    // WORKFLOW[WF05]: preserve phase-zero anchoring, normalized slider geometry,
    // range/dependency rejection and atomic X/Y rollback. Future transaction wiring
    // must still emit one complete state and one request, never a half-updated pair.
    void circlePresent(C desired) {
        // One atomic complex update and one request: never render a transient
        // half-updated c. The phase may advance while a previous frame works.
        circleApplying=true;
        try {
            if(circleSliderMode) {
                slider_circle::Axis sx,sy;double vx=0.,vy=0.;
                if(!circleSliderAxes(sx,sy) || !slider_circle::map(sx,sy,desired,vx,vy,circleSliderFlipX,circleSliderSwap)) {
                    circleApplying=false;circleStop("Slider circle stopped: invalid range.");return;
                }
                const State old=state;
                sliderCircleBatch=true;
                try {setValue(circleSliderX,vx);setValue(circleSliderY,vy);}
                catch(...) {sliderCircleBatch=false;state=old;throw;}
                sliderCircleBatch=false;
                slider_circle::Axis tx,ty;
                const bool axesStillValid=circleSliderAxes(tx,ty) && tx.lo==sliderXLo && tx.hi==sliderXHi && ty.lo==sliderYLo && ty.hi==sliderYHi;
                const double ax=value(circleSliderX),ay=value(circleSliderY);
                const auto closeEnough=[](double a,double b,double span){return std::isfinite(a)&&std::abs(a-b)<=1e-10*(1.+span);};
                if(!axesStillValid||!closeEnough(ax,vx,sx.hi-sx.lo)||!closeEnough(ay,vy,sy.hi-sy.lo)) {
                    state=old;circleApplying=false;circleStop("Slider circle stopped: dependent controls cannot form this path.");return;
                }
                sliderAppliedX=ax;sliderAppliedY=ay;
            } else {state.c=desired;circleApplied=desired;}
            state.preset=-1;
            refresh();request();
        } catch(...) {sliderCircleBatch=false;circleApplying=false;throw;}
        circleApplying=false;
    }
    // WORKFLOW[WF05]: cancellation ordering is part of the cache contract: invalidate
    // the generation before joining workers. Retain stale-result checks and the
    // distinction between internal cache presentation and an external scene edit.
    void audioCacheClear(bool redraw=false) {
        const bool building=audioCacheBuilding;
        // Invalidate before joining: every Renderer checks generation during
        // rendering, so cancelling a batch does not wait for entire images.
        if(audioCacheBatch) {
            ++generation;batchPool.stop();audioCacheBatch=false;batchCapture=false;
            batchSubmitted=batchCompleted=batchCapacity=0;
            if(window)KillTimer(window,BATCH_TIMER);
        }
        // Keep the displayed CPU snapshot alive across cache invalidation.
        // If the device has already been removed, a subsequent render will
        // replace the empty frame rather than displaying mismatched pixels.
        const bool readbackLost=audioCacheGpu && frame && frame->pixels.empty() &&
            audioCacheDisplayed<audioCache.size() && !gpuFrameCache.readback(audioCacheDisplayed,frame->pixels);
        gpuFrameCache.destroy();audioCacheGpu=false;gpuCanvasVisible=false;gpuCanvasClip=-1;
        audioCacheBuilding=false;audioCacheInternal=false;audioCacheCircle=false;
        audioCache.clear();audioCacheVisuals.clear();
        audioCacheNext=0;audioCacheDisplayed=std::size_t(-1);
        audioCacheBackendSet=false;audioCacheBackendGpu=false;
        audioCacheExpectedGeneration=audioCacheExpectedRevision=0;
        if(window && (audioOn || circle.running()))SetTimer(window,AUDIO_TIMER,25,nullptr);
        if(building) {++generation;audioRenderOutstanding=false;}
        if((redraw && building) || readbackLost)request();
    }
    void audioCacheSchedule() {
        if(!audioCacheBuilding)return;
        if(inCatalogue || !sameRendererIdentity(state,audioCacheBase)) {
            audioCacheClear(false);notice("Audio cache cancelled: renderer selection changed.");return;
        }
        state=audioCacheBase;
        if((audioCacheCircle ? !circleTargetValid() : !audioTargetValid()) || audioCacheNext>=audioCache.size()) {
            audioCacheClear(true);notice("Audio cache cancelled: target unavailable.");return;
        }
        const auto before=generation.load();
        audioCacheInternal=true;
        try {
            if(audioCacheCircle) {
                // Phase slots cover [0,2*pi); no duplicate endpoint frame.
                const double phase=audio_circle_cache::phaseAt(audioCacheNext,audioCache.size());
                circlePresent(circle.center()+std::polar(circle.config().radius,phase));
            } else {
                const double fraction=double(audioCacheNext)/double(audioCache.size()-1);
                const double parameter=audioCacheLo+(audioCacheHi-audioCacheLo)*fraction;
                setValue(audioTarget,parameter);
            }
        }
        catch(...) {audioCacheInternal=false;audioCacheClear(true);throw;}
        audioCacheInternal=false;
        // A dependent/invalid pair can stop the circle and clear this cache
        // from inside circlePresent; do not index the cleared visual array.
        if(!audioCacheBuilding)return;
        audioCacheExpectedGeneration=generation.load();
        audioCacheExpectedRevision=stateRevision;
        if(audioCacheExpectedGeneration==before) {
            audioCacheClear(true);notice("Audio cache cancelled: render was not submitted.");return;
        }
        try {audioCacheVisuals[audioCacheNext]={diagnostic,trailA,trailB};}
        catch(...) {audioCacheClear(true);throw;}
    }
    bool batchFill() {
        while(audioCacheBatch && audioCacheBuilding && batchSubmitted<audioCache.size() &&
              batchPool.outstanding()<batchCapacity) {
            if(inCatalogue || !sameRendererIdentity(state,audioCacheBase))return false;
            state=audioCacheBase;
            if(!circleTargetValid())return false;
            const auto index=batchSubmitted;
            const double phase=audio_circle_cache::phaseAt(index,audioCache.size());
            batchCapture=true;audioCacheInternal=true;
            try {circlePresent(circle.center()+std::polar(circle.config().radius,phase));}
            catch(...) {batchCapture=false;audioCacheInternal=false;throw;}
            batchCapture=false;audioCacheInternal=false;
            if(!audioCacheBatch || !audioCacheBuilding)return false;
            audioCacheVisuals[index]={diagnostic,trailA,trailB};
            BatchTask task;task.index=index;task.job.generation=audioCacheExpectedGeneration;
            task.job.renderMode=batchRenderMode;
            task.job.stateRevision=audioCacheExpectedRevision;task.job.w=width;task.job.h=canvasH;
            task.job.state=state;task.job.inputAt=Clock::now();
            if(!batchPool.submit(std::move(task)))return false;
            ++batchSubmitted;
        }
        return true;
    }
    bool batchStart() {
        batchRenderMode=renderMode;
        const unsigned total=render_profile::cpuLimits(batchRenderMode,options.threads,
            system_resources::logicalProcessors(),false).cpuRenderer;
        const std::uint64_t pixels=std::uint64_t(width)*std::uint64_t(canvasH)*4ull;
        // Max mode admits more independent frames while retaining a strict
        // bitmap bound. The inner renderer budgets partition the same CPU pool,
        // so this increases queue occupancy without multiplying total workers.
        const bool maximum=batchRenderMode==render_profile::Mode::Max;
        const std::uint64_t inFlightBytes=(maximum?256ull:128ull)*1024ull*1024ull;
        const unsigned outerLimit=maximum?32u:8u;
        const auto frameSlots=inFlightBytes/std::max<std::uint64_t>(pixels,1);
        const auto byMemory=std::max<std::uint64_t>(1,frameSlots>1?frameSlots-1:1);
        const unsigned workers=std::max(1u,std::min({outerLimit,total,
            static_cast<unsigned>(std::min<std::uint64_t>(byMemory,outerLimit))}));
        const unsigned rows=std::max(1u,total/workers);
        batchCapacity=workers;batchSubmitted=batchCompleted=0;
        audioCacheExpectedGeneration=++generation;audioCacheExpectedRevision=++stateRevision;
        const auto expected=audioCacheExpectedGeneration;
        audioCacheBatch=true;
        batchPool.start(workers,batchCapacity,[this,rows,expected](BatchTask task) {
            BatchResult result;result.index=task.index;
            try {
                thread_local std::unique_ptr<Renderer> engine;
                if(!engine) {engine=std::make_unique<Renderer>();engine->init(true,rows);}
                engine->setThreadLimit(rows);
                const auto& j=task.job;const auto r=scene(j.state);
                auto f=std::make_unique<Frame>();
                f->generation=j.generation;f->stateRevision=j.stateRevision;
                f->w=f->targetW=j.w;f->h=f->targetH=j.h;f->stride=1;f->state=j.state;f->inputAt=j.inputAt;
                const auto start=Clock::now();
                if(!engine->render(r,j.w,j.h,double(j.h)/j.w,1,f->pixels,&generation,expected)) {
                    result.error="CPU batch render cancelled";return result;
                }
                f->ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
                f->backend=engine->currentBackend(r,j.w);result.frame=std::move(f);
            } catch(const std::exception& e) {result.error=e.what();}
              catch(...) {result.error="Unknown CPU batch render failure";}
            return result;
        });
        if(!SetTimer(window,BATCH_TIMER,16,nullptr))return false;
        return batchFill();
    }
    void batchPoll() {
        if(!audioCacheBatch || !audioCacheBuilding)return;
        if(batchPool.failed()) {audioCacheClear(true);notice("Parallel prerender failed; returned to CPU rendering.");return;}
        BatchResult done;
        // Limit UI work per tick so uploads do not starve controls.
        for(int k=0;k<4 && batchPool.pop(done);++k) {
            if(!done.frame || done.index>=audioCache.size() || generation.load()!=audioCacheExpectedGeneration) {
                audioCacheClear(true);notice("Parallel prerender cancelled after a worker failure.");return;
            }
            std::shared_ptr<Frame> shown(std::move(done.frame));
            const auto i=done.index;
            if(audioCacheGpu)shown->sonicSignature=visual_sonification::capture(shown->pixels,shown->w,shown->h);
            const bool accepted=audioCacheGpu ?
                audioCache.putMetadata(i,shown,audioCacheExpectedGeneration,audioCacheExpectedRevision) :
                audioCache.put(i,shown,audioCacheExpectedGeneration,audioCacheExpectedRevision);
            if(!accepted || (audioCacheGpu && !gpuFrameCache.upload(i,shown->pixels.data()))) {
                audioCacheClear(true);notice("Prerender cache storage failed; returned to CPU rendering.");return;
            }
            if(audioCacheGpu && frame && frame!=shown)std::vector<std::uint32_t>().swap(frame->pixels);
            backend=shown->backend;frame=std::move(shown);audioCacheDisplayed=i;
            ++batchCompleted;audioCacheNext=batchCompleted;
            // Pending work has a different state snapshot. Suppress overlays
            // until the cache is complete and a matching state is selected.
            frame->generation=0;
            if(batchCompleted==audioCache.size()) {
                batchPool.stop();audioCacheBatch=false;KillTimer(window,BATCH_TIMER);
                audioCacheBuilding=false;audioRenderOutstanding=false;
                frame->generation=audioCacheExpectedGeneration;state=frame->state;
                if(circleSliderMode) {sliderAppliedX=value(circleSliderX);sliderAppliedY=value(circleSliderY);}
                else circleApplied=state.c;
                diagnostic=audioCacheVisuals[i].diagnostic;trailA=audioCacheVisuals[i].trailA;trailB=audioCacheVisuals[i].trailB;
                if(audioCacheGpu && !gpuFrameCache.show(i)) {audioCacheClear(false);request();notice("GPU presentation failed; returned to CPU rendering.");return;}
                SetTimer(window,AUDIO_TIMER,audioCacheGpu?16:25,nullptr);
                notice(std::string(audioCacheGpu?"Parallel GPU":"Parallel CPU")+" cache ready: "+std::to_string(audioCache.size())+" frames. Press UNLOCK to clear.");
                break;
            }
            if(!batchFill()) {audioCacheClear(true);notice("Parallel prerender cancelled: invalid phase or queue.");return;}
        }
        if(audioCacheBatch && audioCacheBuilding)
            notice("Parallel prerender: "+std::to_string(batchCompleted)+" / "+std::to_string(audioCache.size())+" frames.");
        InvalidateRect(window,nullptr,FALSE);
    }
    void audioCacheStartStop() {
        if(audioCacheBuilding || audioCache.size()) {
            const bool building=audioCacheBuilding;
            audioCacheClear(true);
            if(!building)InvalidateRect(window,nullptr,FALSE);
            notice("Audio frame cache cleared.");return;
        }
        const bool forCircle=circle.running();
        if(forCircle && (!circleTargetValid() || !circlePointMatches())) {
            notice("Circular c changed; restart it before building the phase cache.");return;
        }
        if(forCircle && circle.config().radius<=0.) {
            notice("Set a positive circle radius before pre-rendering.");return;
        }
        if(!forCircle && !audioTargetValid()) {notice("Select an audio target slider before building the frame cache.");return;}
        if(hqBusy || dragging || active>=0 || audioDrag>=0) {notice("Finish the current interaction or HQ export before building the frame cache.");return;}
        double lo=0.,hi=0.;
        if(!forCircle) {
            const auto available=sliders();
            const auto it=std::find_if(available.begin(),available.end(),[&](const Slider& s){return s.id==audioTarget;});
            if(it==available.end())return;
            lo=it->lo+(it->hi-it->lo)*audioControls[6];
            hi=it->lo+(it->hi-it->lo)*audioControls[7];
        }
        try {
            // These families use parallel CPU circular prerender plus optional GPU
            // frame storage/playback. broadMode includes CLOWNFIESTA; it does not
            // grant GPU fractal computation. Other paths retain the bounded RAM cache.
            if(forCircle && (nseBTenMode() || nseBNextMode() || torusCrossMode() || identity20Mode() || broadMode())) {
                const auto settings=gpu_cache_plan::settingsFromEnvironment();
                if(settings.budgetBytes && gpuFrameCache.initialize(window,width,canvasH,settings.budgetBytes)) {
                    const auto plan=gpu_cache_plan::plan(width,canvasH,settings,gpuFrameCache.hardwareAvailable());
                    if(plan.valid() && gpuFrameCache.plan(plan.frames,width,canvasH) &&
                       audioCache.planMetadata(width,canvasH,plan.frames)) audioCacheGpu=true;
                }
                if(!audioCacheGpu)gpuFrameCache.destroy();
            }
            if(!audioCacheGpu && !audioCache.plan(width,canvasH)) {notice("Audio cache needs room for at least two frames within 256 MiB.");return;}
            audioCacheVisuals.resize(audioCache.size());
            audioCacheLo=lo;audioCacheHi=hi;audioCacheCircle=forCircle;
            audioCacheBase=state;audioCacheNext=0;audioCacheDisplayed=std::size_t(-1);
            audioCacheBuilding=true;
            if(forCircle)circle.syncClock(circleNow());
            if(forCircle && (nseBTenMode() || nseBNextMode() || torusCrossMode() || identity20Mode() || broadMode())) {
                if(!batchStart()) {audioCacheClear(true);notice("Parallel prerender could not start; returned to CPU rendering.");return;}
            } else audioCacheSchedule();
            if(audioCacheBuilding)notice("Building audio frame cache: 0 / "+std::to_string(audioCache.size())+". Press UNLOCK to cancel.");
        } catch(...) {audioCacheClear(true);throw;}
    }
    void audioCacheDisplayIndex(std::size_t index) {
        if(!audioCache.complete() || hqBusy)return;
        if(inCatalogue || !sameRendererIdentity(state,audioCacheBase)) {
            audioCacheClear(false);notice("Audio cache cleared: renderer selection changed.");return;
        }
        if(index==audioCacheDisplayed && currentFrame())return;
        auto next=audioCache.getShared(index);
        if(!next || index>=audioCacheVisuals.size() || !sameRendererIdentity(next->state,audioCacheBase)) {
            audioCacheClear(false);return;
        }
        if(audioCacheGpu && !gpuFrameCache.show(index)) {
            audioCacheClear(false);request();notice("GPU frame presentation failed; returned to CPU rendering.");return;
        }
        AudioCacheVisual visual;
        // Pixel buffers are immutable; retain the cache's shared frame rather
        // than allocating and copying a full bitmap at every audio change.
        try {visual=audioCacheVisuals[index];}
        catch(const std::bad_alloc&) {
            audioCacheClear(false);notice("Audio cache cleared: insufficient memory for playback frame.");return;
        }
        state=next->state;
        if(audioCacheCircle && circle.running()) {
            if(circleSliderMode) {sliderAppliedX=value(circleSliderX);sliderAppliedY=value(circleSliderY);}
            else circleApplied=state.c;
        }
        diagnostic=std::move(visual.diagnostic);
        trailA=std::move(visual.trailA);trailB=std::move(visual.trailB);
        next->generation=++generation;next->stateRevision=++stateRevision;
        next->inputAt=Clock::now();next->inputMs=-1;
        // At most the currently displayed slot has a CPU readback. All other
        // cached frames keep metadata only; their pixel storage lives on GPU.
        if(audioCacheGpu && frame && frame!=next)std::vector<std::uint32_t>().swap(frame->pixels);
        backend=next->backend;frame=std::move(next);
        audioCacheDisplayed=index;audioRenderOutstanding=false;
        fullOrbitState.reset();fullOrbitWidth=fullOrbitHeight=0;
        InvalidateRect(window,nullptr,FALSE);
    }
    void audioCacheDisplay(double output) { audioCacheDisplayIndex(audioCache.index(output)); }
    void audioConfigure() {
        audio_bridge_set_config(audioControls,1.f+15.f*audioControls[3],.01f+.29f*audioControls[4],
            .05f+1.45f*audioControls[5],audioCutoffs[0],audioCutoffs[1],audioSmoothing);
    }
    void audioControlAt(int i,int x) {
        if(i<0||i>=14)return;
        if(i>=11) {
            const auto track=audioTrackBox(i-11);
            const double t=std::clamp(double(x-track.x)/track.w,0.,1.);
            const auto previous=circleConfig;
            if(i==11 && circleSliderMode)sliderCircleRadius=.5*t;
            else if(i==11)circleConfig.radius=4.*t;
            else if(i==12)circleConfig.base_hz=2.*t;
            else circleConfig.depth=t;
            if(circle.running() && !circleSliderMode && std::abs(state.c-C(circleConfig.radius,0.))+circleConfig.radius>1e6) {
                circleConfig=previous;notice("Circular c exceeds the saved-view parameter bound.");return;
            }
            // Radius edits explicitly re-anchor at displayed c. Frequency and
            // depth edits preserve the orbit's center and phase.
            if(circle.running()) {
                if(i==11 && circleSliderMode) {
                    circleStop("Slider radius changed: press RUN to re-anchor at current values.");
                    InvalidateRect(window,nullptr,FALSE);return;
                }
                if(i==11 && audioCacheCircle && audioCache.size())audioCacheClear(true);
                const bool ok=i==11 ? circle.start(state.c,circleConfig,circleNow()) : circle.configure(circleMotionConfig());
                if(!ok)circleStop("Circular c stopped: invalid settings.");
                if(i==11)circleApplied=state.c;
            }
            InvalidateRect(window,nullptr,FALSE);return;
        }
        if((i==6 || i==7) && audioCache.size())audioCacheClear(true);
        const auto track=audioTrackBox(i);
        const float t=std::clamp(float(x-track.x)/track.w,0.f,1.f);
        if(i<8) {
            audioControls[i]=t;
            if(i==6)audioControls[6]=std::min(audioControls[6],audioControls[7]);
            if(i==7)audioControls[7]=std::max(audioControls[7],audioControls[6]);
        } else if(i<10) {
            const float hz=std::round(21.f+228.f*t);
            if(i==8)audioCutoffs[0]=std::clamp(hz,21.f,audioCutoffs[1]-1.f);
            else audioCutoffs[1]=std::clamp(hz,audioCutoffs[0]+1.f,249.f);
        } else audioSmoothing=t;
        audioConfigure();InvalidateRect(window,nullptr,FALSE);
    }
    void audioStartStop() {
        if(audioOn) {audio_bridge_stop();audioOn=false;audioState={};if(!circle.running())KillTimer(window,AUDIO_TIMER);}
        else {audioConfigure();audioOn=audio_bridge_start()!=0;
            if(audioOn)SetTimer(window,AUDIO_TIMER,audioCacheGpu && audioCache.complete()?16:25,nullptr);
            else notice("Audio worker unavailable or stopping; retry shortly.");}
        audioLastValue=audioLastActual=std::numeric_limits<double>::quiet_NaN();InvalidateRect(window,nullptr,FALSE);
    }
    void audioChooseSlider(int x,int y) {
        for(const auto& s:sliders())if(s.box.has(x,y)&&enabled(s.id)) {
            if(circle.running())circleStop("Circular c stopped: slider mapping selected.");
            if(audioCache.size())audioCacheClear(true);
            if(audioTargetValid() && audioTarget==s.id) {
                audioTarget=-1;notice("Audio target cleared.");return;
            }
            audioTarget=s.id;audioFamily=state.family;audioGeneration=state.generation;
            audioPlane=state.plane;audioLabControls=labControls;
            audioLastValue=audioLastActual=std::numeric_limits<double>::quiet_NaN();
            notice("Audio target: "+label(s.id)+". START enables playback loopback.");return;
        }
    }
    // WORKFLOW[WF04]: audio maps on CPU through the declared slider coordinate range.
    // Preserve pause/backpressure/deadband guards; future canonical no-op detection
    // must follow decoding and quantization, so unchanged integer values do not render.
    void audioTick() {
        if(!audioOn && !circle.running())return;
        if(audioCacheGpu && gpuFrameCache.presentationFailed()) {
            audioCacheClear(false);request();notice("GPU presentation unavailable; returned to CPU rendering.");return;
        }
        if(audioOn)audio_bridge_snapshot(&audioState);
        else audioState={};
        if(circle.running()) {
            if(!circleTargetValid() || !circlePointMatches()) {
                circleStop("Circular c stopped: candidate, plane or c changed.");
            } else {
                const double now=circleNow();
                const bool paused=dragging || active>=0 || audioDrag>=0 || hqBusy || help || audioCacheBuilding;
                if(paused)circle.syncClock(now);
                else {
                    const C desired=circle.advance(now,audioState.output,audioOn && audioState.active);
                    if(audioCacheCircle && audioCache.complete()) {
                        // The motion phase remains continuous; the visible
                        // cached frame is the nearest discrete circle sample.
                        audioCacheDisplayIndex(audio_circle_cache::nearestIndex(circle.phase(),audioCache.size()));
                    } else if(!audioRenderOutstanding && !deferredPreview && !settlePending &&
                       Clock::now()-audioLastSubmit>=std::chrono::milliseconds(60) &&
                       circleDesiredChanged(desired)) {
                        audioLastSubmit=Clock::now();circlePresent(desired);
                    }
                }
            }
            if(audioPanel && !inCatalogue) {const auto b=audioPanelBox();RECT r=b.rect();InvalidateRect(window,&r,FALSE);}
            return;
        }
        if(audioTarget>=0 && !inCatalogue && !audioTargetValid()) {
            if(audioCache.size())audioCacheClear(true);
            audioTarget=-1;notice("Audio target cleared after the candidate controls changed.");
        }
        if(audioCacheBuilding) {
            if(audioPanel && !inCatalogue) {const auto b=audioPanelBox();RECT r=b.rect();InvalidateRect(window,&r,FALSE);}
            return;
        }
        if(audioTarget>=0 && audioTargetValid() && audioState.active && audioCache.complete() &&
           !dragging && active<0 && audioDrag<0 && !hqBusy) {
            audioCacheDisplay(audioState.output);
        } else if(audioTarget>=0 && audioTargetValid() && audioState.active && !audioRenderOutstanding &&
           !dragging && active<0 && audioDrag<0 && !deferredPreview && !settlePending && !hqBusy &&
           Clock::now()-audioLastSubmit>=std::chrono::milliseconds(60)) {
            for(const auto& s:sliders())if(s.id==audioTarget) {
                const double lo=s.lo+(s.hi-s.lo)*audioControls[6];
                const double hi=s.lo+(s.hi-s.lo)*audioControls[7];
                const double v=lo+(hi-lo)*std::clamp(double(audioState.output),0.,1.);
                if(!std::isfinite(audioLastValue)||!std::isfinite(audioLastActual)||
                   std::abs(v-audioLastValue)>std::max(1e-9,(s.hi-s.lo)*.002)||
                   std::abs(value(s.id)-audioLastActual)>std::max(1e-9,(s.hi-s.lo)*.000001)) {
                    audioLastSubmit=Clock::now();setValue(s.id,v);audioLastValue=v;audioLastActual=value(s.id);
                }
                break;
            }
        }
        if(audioPanel && !inCatalogue) {const auto b=audioPanelBox();RECT r=b.rect();InvalidateRect(window,&r,FALSE);}
    }
    void notice(std::string text) {
        catalogueNotice =
            text.rfind("Error:", 0) == 0 || text.rfind("Render error:", 0) == 0 || text.rfind("HQ ", 0) == 0;
        message = std::move(text);
        InvalidateRect(window, nullptr, FALSE);
    }
    void refresh() {
        if(sliderCircleBatch)return;
        if(qftFieldMode()){audioPanel=false;audioDrag=-1;}
        canvasH = std::max(sc(120), height - sc(390 + panelExtra()));
        diagnostic = scene(state);
        trailA.clear();
        trailB.clear();
        if (qftFieldMode() || !orbitVisible || state.family == 9 || sampleMode() || legacyLambdaMode())
            return;
        if(extraMode()) {
            // These families own complete per-pixel state; the legacy z-only step
            // below cannot reproduce their memory, projection and sheet semantics.
            if(clownMode() || aDaggerFiveMode() || cf2Mode() || cf3Mode())return;
            if(state.plane!=1 || hilbertField() || twentyMode() || fortyMode() || sixtyMode() || eightyMode() || nseNewMode() || feffAMode() || jetExtraMode() || aTenMode() || borelTenMode() || a48Mode() || nseBTenMode() || nseBNextMode() || torusCrossMode() || identity20Mode())return;
            frk_extra::Params q;q.lambda=state.alpha.real();q.auxiliary=((state.generation==168 || state.generation==172 || a48Mode()) ? state.alpha.imag() : .1);q.julia_c=state.c;
            q.julia=true;q.iterations=state.iterations;
            // A simple z-only orbit is not valid for the trace, homogeneous,
            // memory or time-driven systems. Trace only truly stateless maps.
            if(structuralMode()) {
                const int i=state.generation-25;
                if(i<4)return;
                C z=picked;
                for(int j=0;j<std::min(state.iterations,256);++j) {
                    if(!structural_five::finite(z) || std::abs(z)>1e9)break;
                    trailA.push_back(point(z));
                    C next;
                    if(!structural_five::step(i,z,state.c,state.alpha.real(),next))break;
                    z=next;
                }
                return;
            }
            if(newTenMode()) {
                C z=picked;
                for(int j=0;j<std::min(state.iterations,256);++j) {
                    if(!new_ten::finite(z) || std::abs(z)>1e9)break;
                    trailA.push_back(point(z));
                    C next;
                    if(!new_ten::step(state.generation-15,z,state.c,state.alpha.real(),next))break;
                    z=next;
                }
                return;
            }
            auto orbit=frk_extra::start(state.generation+17,picked,q);
            for(int j=0;j<std::min(state.iterations,256);++j) {
                if(!frk_extra::finite(orbit.z) || std::abs(orbit.z)>1e9)break;
                trailA.push_back(point(orbit.z));
                orbit=frk_extra::step(state.generation+17,orbit,q.lambda);
            }
            return;
        }
        if(directQqrhMode()) {
            if(state.plane!=1 || !diagnostic.qqrhDirectModel || !diagnostic.qqrhDirectModel->validModel)return;
            std::vector<C> trail;
            diagnostic.qqrhDirectModel->orbit(picked,state.c,state.iterations,&trail);
            for(C z:trail) {
                if(!std::isfinite(z.real()) || !std::isfinite(z.imag()) || std::abs(z)>=1e100)break;
                trailA.push_back(point(z));
            }
            return;
        }
        if(masterMode()) {
            if(state.plane!=1 || !diagnostic.masterModel || !diagnostic.masterModel->validModel) return;
            std::vector<C> trail;
            diagnostic.masterModel->orbitAtLambda(masterPhysicalPicked(),state.c,state.alpha,state.iterations,&trail);
            C previous=picked;
            for(C z:trail) {
                if(!std::isfinite(z.real()) || !std::isfinite(z.imag()) || std::abs(z)>=1e100) break;
                C chartPoint=rhmaster::chartInverse(z,state.rhExperiment.chart,previous);
                if(!std::isfinite(chartPoint.real()) || !std::isfinite(chartPoint.imag()) || std::abs(chartPoint)>=1e100)break;
                trailA.push_back(point(chartPoint));previous=chartPoint;
            }
            return;
        }
        if(tripleMode()) {
            if(state.plane!=1 || !diagnostic.tripleModel || !diagnostic.tripleModel->validModel) return;
            std::vector<C> trail;
            diagnostic.tripleModel->orbit(picked,state.c,state.iterations,&trail);
            for(C z:trail) {
                if(!std::isfinite(z.real()) || !std::isfinite(z.imag()) || std::abs(z)>=1e100) break;
                trailA.push_back(point(z));
            }
            return;
        }
        if(quotientMode()) {
            if(state.plane!=1 || !diagnostic.quotientModel || !diagnostic.quotientModel->validModel) return;
            std::vector<C> trail;
            diagnostic.quotientModel->orbit(picked,state.c,state.iterations,&trail);
            for(C z:trail) {
                if(!std::isfinite(z.real()) || !std::isfinite(z.imag()) || std::abs(z)>=1e100) break;
                trailA.push_back(point(z));
            }
            return;
        }
        if(cubicMode()) {
            if(state.plane!=1 || !diagnostic.cubicModel || !diagnostic.cubicModel->validModel) return;
            std::vector<C> trail;
            diagnostic.cubicModel->orbit(picked,state.c,state.iterations,&trail);
            for(C z:trail) {
                if(!std::isfinite(z.real()) || !std::isfinite(z.imag()) || std::abs(z)>=1e100) break;
                trailA.push_back(point(z));
            }
            return;
        }
        if(riemannMode()) {
            if(!diagnostic.riemannModel || !diagnostic.riemannModel->validModel) return;
            std::vector<C> trail;
            diagnostic.riemannModel->orbit(picked,std::min(state.iterations,192),&trail);
            for(C z:trail) if(std::isfinite(z.real()) && std::isfinite(z.imag()) && std::abs(z)<1e100)
                trailA.push_back(point(z));
            return;
        }
        if(projectMode()) {
            std::vector<C> trail;
            diagnostic.projectModel->orbit(picked,std::min(state.iterations,192),&trail);
            for(C z:trail) if(std::isfinite(z.real()) && std::isfinite(z.imag()) && std::abs(z)<1e100)
                trailA.push_back(point(z));
            return;
        }
        if (state.family == 11) {
            std::vector<C> trail;
            if (spectralGen2())
                spectral::orbitGen2(state.plane == 0 ? picked : state.seed, state.c, state.alpha,
                                   state.spectralD, state.spectralWeight, state.spectralOrder,
                                   std::min(state.iterations, 192), &trail);
            else
                spectral::orbit(state.plane == 0 ? picked : state.seed, state.c, state.alpha,
                                state.spectralD, std::min(state.iterations, 192), &trail);
            for (C z : trail)
                if (std::isfinite(z.real()) && std::isfinite(z.imag()) && std::abs(z) < 1e100)
                    trailA.push_back(point(z));
            return;
        }
        if (state.family) {
            std::vector<C> trail;
            garden::orbit(state.plane == 0 ? picked : state.seed, state.c, state.alpha,
                          *diagnostic.gardenData, state.method, std::min(state.iterations, 192), &trail);
            for (C z : trail)
                if (std::isfinite(z.real()) && std::isfinite(z.imag()))
                    trailA.push_back(point(z));
            return;
        }
        auto add = [&](std::vector<Q> &list, Q q) {
            for (int i = 0; i < 96; i++) {
                list.push_back(q);
                q = advance(q, state.c, state.alpha);
            }
        };
        if (state.plane == 0)
            add(trailA, point(picked));
        else if (state.orbitMode == 3)
            add(trailA, point(state.seed));
        else {
            if (state.orbitMode != 2)
                add(trailA, point({2.4, .8}));
            if (state.orbitMode != 1)
                add(trailB, point({2.4, -.8}));
        }
    }
    static bool sameOrbitScene(const State& a, const State& b) {
        if(a.family!=20 || b.family!=20 || a.generation!=b.generation || a.plane!=b.plane ||
           a.iterations!=b.iterations || a.spectralOrder!=b.spectralOrder || a.method!=b.method ||
           a.c!=b.c || a.alpha!=b.alpha || a.seed!=b.seed || a.spectralD!=b.spectralD ||
           !(a.rhLevel==b.rhLevel || (std::isnan(a.rhLevel)&&std::isnan(b.rhLevel)))) return false;
        for(int i=0;i<3;++i)
            if(a.cameras[i].x!=b.cameras[i].x || a.cameras[i].y!=b.cameras[i].y ||
               a.cameras[i].span!=b.cameras[i].span) return false;
        auto left=a.rhExperiment, right=b.rhExperiment;
        // These controls affect the final paint only. Keep chart, metric and
        // trap geometry in the key because they can require different data.
        left.exposure=right.exposure; left.frequency=right.frequency;
        return rhmaster::sameExperiment(left,right);
    }
    static bool samePaintScene(const State& a, const State& b) {
        return sameOrbitScene(a,b) && a.palette==b.palette && a.hue==b.hue && a.bands==b.bands &&
            a.displayExposure==b.displayExposure &&
            a.rhExperiment.exposure==b.rhExperiment.exposure &&
            a.rhExperiment.frequency==b.rhExperiment.frequency;
    }
    void submitRender(bool previewOnly, bool colourOnly, Clock::time_point inputAt,
                      bool finalPass=false) {
        if (!window || canvasH < 1 || width < 1)
            return;
        Job j;
        j.renderMode=renderMode;
        j.generation = ++generation;
        audioRenderOutstanding=true;
        j.stateRevision = stateRevision;
        j.w = width;
        j.h = canvasH;
        if (inCatalogue) {
            auto box = previewBox();
            j.w = renderMode==render_profile::Mode::Max ? box.w : std::min(box.w, 384);
            j.h = renderMode==render_profile::Mode::Max ? box.h : std::max(32, j.w * box.h / box.w);
        }
        j.state = state;
        j.inputAt = inputAt;
        j.previewOnly = previewOnly;
        j.qftTimePreview=qftFieldMode()&&qftPlaying;
        // An explicit paint hint is never enough by itself: a stale full
        // frame must not turn a newer dynamics change into a recolour job.
        j.singlePass = audioCacheInternal || finalPass || (colourOnly && fullOrbitState &&
            fullOrbitWidth==j.w && fullOrbitHeight==j.h && sameOrbitScene(*fullOrbitState,j.state));
        lastSubmittedAt=Clock::now();
        if(previewOnly) {
            previewInFlight=true;
            previewGeneration=j.generation;
        }
        {
            std::lock_guard<std::mutex> lock(mutex);
            current = j;
            pending = true;
        }
        cv.notify_one();
        InvalidateRect(window, nullptr, FALSE);
    }
    void interactionTick() {
        if(qftCacheBuilding)return;
        if(inCatalogue) {
            deferredPreview=settlePending=previewInFlight=false;
            KillTimer(window,INTERACTION_TIMER);
            return;
        }
        const auto now=Clock::now();
        // Let one preview finish even under a stream of mouse events. New
        // input replaces only the pending snapshot instead of cancelling
        // every in-flight frame before it can become visible.
        if(deferredPreview && !previewInFlight &&
           now-lastSubmittedAt>=std::chrono::milliseconds(33)) {
            const bool colourOnly=deferredColourOnly;
            deferredPreview=false; deferredColourOnly=true;
            submitRender(true,colourOnly,latestInputAt);
        }
        if(settlePending && !deferredPreview && !previewInFlight &&
           !dragging && active<0 && now>=settleDue) {
            settlePending=false;
            // A compatible full recolour may already have completed while
            // the slider was held. Do not repeat that exact paint on release.
            if(!currentFrame() || frame->stride!=1 || frame->targetW!=width ||
               frame->targetH!=canvasH)
                submitRender(false,settleColourOnly,latestInputAt,true);
        }
        if(!deferredPreview && !settlePending && !previewInFlight)
            KillTimer(window,INTERACTION_TIMER);
    }
    void finishInteraction() {
        if(inCatalogue || (!settlePending && !deferredPreview)) return;
        settleDue=Clock::now()+std::chrono::milliseconds(100);
        SetTimer(window,INTERACTION_TIMER,16,nullptr);
        interactionTick();
    }
    // WORKFLOW[WF05]: preserve revision cancellation and preview/refinement coalescing.
    // Cached RGB already contains colour/exposure choices: colour-only does not imply
    // reusable prerendered RGB. Retain a cache only when its complete dependencies match.
    void request(bool colourOnly=false) {
        if(sliderCircleBatch || batchCapture)return;
        if(!window || canvasH<1 || width<1) return;
        // External requests end an incomplete sequence. A completed sequence can
        // survive cursor/rate edits; only playback may select a nearby timestamp.
        if(qftCacheBuilding)qftCacheClear();
        if(qftCache.size() && !qftCacheMatches())qftCacheClear();
        if(qftCache.complete() && !hqBusy && qftCacheDisplay(state.qftTime,!qftPlaying))return;
        if(circle.running() && !circleApplying && (!circleTargetValid() || !circlePointMatches()))
            circleStop("Circular c stopped: candidate, plane or c changed.");
        // Normal scene changes invalidate every pre-rendered audio frame.
        if(!audioCacheInternal && audioCache.size())audioCacheClear(false);
        ++stateRevision;
        latestInputAt=Clock::now();
        if(!inCatalogue && (dragging || active>=0 || wheelInput)) {
            if(!settlePending)settleColourOnly=colourOnly;
            else settleColourOnly=settleColourOnly&&colourOnly;
            settlePending=true;
            settleDue=latestInputAt+std::chrono::milliseconds(100);
            if(!deferredPreview)deferredColourOnly=colourOnly;
            else deferredColourOnly=deferredColourOnly&&colourOnly;
            deferredPreview=true;
            SetTimer(window,INTERACTION_TIMER,16,nullptr);
            if(options.interaction=="latest") {
                deferredPreview=false; deferredColourOnly=true;
                submitRender(true,colourOnly,latestInputAt);
                InvalidateRect(window,nullptr,FALSE);
                return;
            }
            interactionTick();
            InvalidateRect(window,nullptr,FALSE);
            return;
        }
        // Discrete commands, view loads and catalogue changes replace all
        // queued interaction work and cancel the old revision immediately.
        deferredPreview=settlePending=previewInFlight=false;
        deferredColourOnly=settleColourOnly=true;
        KillTimer(window,INTERACTION_TIMER);
        submitRender(false,colourOnly,latestInputAt);
    }
    // WORKFLOW[WF05]: preserve worker ownership, background compilation, fallback and
    // stale-completion guards when extending candidate dispatch. Control descriptors
    // belong outside pixel/iteration loops; metadata reuse must not add hot-loop work.
    void workerLoop() {
        Renderer cpuPreviewEngine;
        // The measured small RH frames favour CPU32 over GPU16 plus repairs.
        // This renderer owns only a lazy CPU pool; it creates no D3D device.
        const unsigned hardwareThreads=system_resources::logicalProcessors();
        const unsigned previewThreads=render_profile::cpuLimits(configuredRenderMode(options),
            options.threads,hardwareThreads,false).cpuRenderer;
        const unsigned compilingThreads=render_profile::cpuLimits(configuredRenderMode(options),
            options.threads,hardwareThreads,true).cpuRenderer;
        cpuPreviewEngine.init(true,previewThreads);
        cpuPreviewEngine.enableExposureFrameCache(true);
        rhbackground::BackgroundGpu gpuBackend;
        gpuBackend.start(options.cpu,
            options.maxRender?configuredRendererThreads(options):options.threads,
            [handle=window,requestedCpu=options.cpu](bool ok) {
                if(!requestedCpu)PostMessageW(handle,GPU_READY,ok?1:0,0);
            },options.maxRender);
        bool compilerReported=options.cpu;
        bool nseCallbackInstalled=false;
        std::cout << "BACKEND=" << (options.cpu?"CPU requested":"CPU while GPU shaders compile in background")
                  << "\nDETAIL=UI logic and CPU rendering continue independently of shader compilation"
                  << "\nCPU_THREADS=" << (options.threads ? std::to_string(options.threads) : "auto")
                  << "\nRENDER_PROFILE=" << (options.maxRender?"max":"responsive")
                  << "\nREFINE_PROFILE=" << options.refine
                  << "\nINTERACTION_POLICY=" << options.interaction
                  << "\nPREVIEW_DEVICE=" << options.previewDevice
                  << "\nPREVIEW_CPU_THREADS=" << previewThreads
                  << "\nCPU_WORKERS_DURING_COMPILE=" << compilingThreads
                  << "\nRH_BACKEND_POLICY=" << options.rhBackend
                  << "\nGPU_WAIT=" << (options.gpuTuning.waitPolicy==rhgpu::WaitPolicy::Responsive?"responsive":"legacy-sleep")
                  << "\nGPU_SCHEDULE=" << (options.gpuTuning.schedule==rhgpu::Schedule::Legacy?"legacy":"adaptive") << std::endl;
        auto startup = new std::string("Ready. The active family backend is shown below the canvas. H opens controls.");
        PostMessageW(window, NOTICE, 0, reinterpret_cast<LPARAM>(startup));
        for (;;) {
            Job job;
            bool exporting = false;
            {
                std::unique_lock<std::mutex> lock(mutex);
                cv.wait(lock, [&] { return closing || pending || hqPending; });
                if (closing)
                    break;
                if (hqPending) {
                    job = exportJob;
                    hqPending = false;
                    exporting = true;
                } else {
                    job = current;
                    pending = false;
                }
            }
            try {
                Renderer* accelerated=gpuBackend.renderer();
                if(accelerated) {
                    accelerated->enableExposureFrameCache(true);
                    accelerated->setGpuTuning(options.gpuTuning);
                    accelerated->setFullUtilization(job.renderMode==render_profile::Mode::Max);
                    if(!nseCallbackInstalled) {
                        accelerated->setNseCompileCallback([handle=window](int candidate,bool ok) {
                            if(IsWindow(handle))PostMessageW(handle,NSE_B_GPU_READY,WPARAM(candidate+1),ok?1:0);
                        });
                        accelerated->setExperimentalNse(true);
                        nseCallbackInstalled=true;
                    }
                }
                const auto jobLimits=render_profile::cpuLimits(job.renderMode,options.threads,
                    hardwareThreads,gpuBackend.loading());
                cpuPreviewEngine.setThreadLimit(jobLimits.cpuRenderer);
                if(accelerated)accelerated->setThreadLimit(jobLimits.acceleratedFallback);
                if(!compilerReported&&gpuBackend.ready()) {
                    compilerReported=true;
                    std::cout<<"BACKGROUND_GPU="<<(accelerated?"READY":"FAILED")
                        <<" COMPILE_MS="<<gpuBackend.elapsedMs()
                        <<" DETAIL="<<(accelerated?accelerated->backend:gpuBackend.error())<<std::endl;
                }
                Scene r = scene(job.state);
                if (exporting) {
                    const bool nseExport=r.state.family==25 && r.state.generation>=229 && r.state.generation<=238;
                    Renderer& exportEngine=(!accelerated||nseExport||rhPreferCpu(options,r.state))?cpuPreviewEngine:*accelerated;
                    std::vector<uint32_t> data;
                    bool ok = exportEngine.render(r, job.w, job.h, double(job.h) / job.w, job.samples, data,
                                            &exportGeneration, job.generation);
                    if (ok) {
                        writeBmp(job.output, data, job.w, job.h);
                        const auto qs=exportEngine.quantumStats();
                        const auto ss=exportEngine.sphericalStats();
                        const auto ts=exportEngine.spinStats();
                        metadata(job.output, job.state, job.w, job.h, job.samples, exportEngine.currentBackend(r, job.w), &qs, &ss, &ts, r.projectModel.get(), r.riemannModel.get(), r.cubicModel.get(), r.quotientModel.get(), r.tripleModel.get(), r.masterModel.get(), r.qqrhDirectModel.get());
                    }
                    auto text = new std::string(ok ? "HQ saved: " + utf8(job.output.filename().wstring())
                                                   : "HQ cancelled.");
                    PostMessageW(window, NOTICE, 1, reinterpret_cast<LPARAM>(text));
                    continue;
                }
                const auto strides=render_profile::strides(job.renderMode,job.qftTimePreview,
                    job.singlePass,job.previewOnly,options.interaction,options.refine);
                for (int stride : strides) {
                    if (generation.load() != job.generation)
                        break;
                    // Publication is atomic; context ownership begins here,
                    // after the compiler has finished all device-only work.
                    accelerated=gpuBackend.renderer();
                    if(accelerated) {
                        accelerated->enableExposureFrameCache(true);
                        accelerated->setGpuTuning(options.gpuTuning);
                        accelerated->setFullUtilization(job.renderMode==render_profile::Mode::Max);
                    }
                    const auto passLimits=render_profile::cpuLimits(job.renderMode,options.threads,
                        hardwareThreads,gpuBackend.loading());
                    cpuPreviewEngine.setThreadLimit(passLimits.cpuRenderer);
                    if(accelerated)accelerated->setThreadLimit(passLimits.acceleratedFallback);
                    auto f = std::make_unique<Frame>();
                    f->generation = job.generation;
                    f->stateRevision = job.stateRevision;
                    f->w = (job.w + stride - 1) / stride;
                    f->h = (job.h + stride - 1) / stride;
                    f->targetW = job.w;
                    f->targetH = job.h;
                    f->stride = stride;
                    f->state = job.state;
                    f->inputAt = job.inputAt;
                    f->projectModel = r.projectModel;
                    f->riemannModel = r.riemannModel;
                    f->cubicModel = r.cubicModel;
                    f->quotientModel = r.quotientModel;
                    f->tripleModel = r.tripleModel;
                    f->masterModel = r.masterModel;
                    f->qqrhDirectModel = r.qqrhDirectModel;
                    const bool cpuPreview=!options.cpu && r.state.family==20 && stride>1 &&
                        (options.previewDevice=="cpu" || (options.previewDevice=="auto" &&
                            std::uint64_t(f->w)*std::uint64_t(f->h)<=65536));
                    Renderer& frameEngine=(job.forceCpu||!accelerated||rhPreferCpu(options,r.state)||cpuPreview)?cpuPreviewEngine:*accelerated;
                    auto start = Clock::now();
                    if (!frameEngine.render(r, f->w, f->h, r.state.family==26?double(f->h)/f->w:double(job.h)/job.w, 1, f->pixels, &generation,
                                       job.generation, stride==1 ? 0 : stride>=8 ? 17 : 19))
                        break;
                    f->ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
                    f->gpuMetrics = frameEngine.rhGpuMetrics();
                    f->backend = frameEngine.currentBackend(r, f->w);
                    f->quantumStats = frameEngine.quantumStats();
                    f->sphereStats = frameEngine.sphericalStats();
                    f->spinStats = frameEngine.spinStats();
                    if (!PostMessageW(window, FRAME, 0, reinterpret_cast<LPARAM>(f.get())))
                        break;
                    f.release();
                }
            } catch (const std::exception &e) {
                auto s = new std::string("Render error: " + std::string(e.what()));
                PostMessageW(window, NOTICE, exporting ? 1 : 0, reinterpret_cast<LPARAM>(s));
            }
            if(!exporting)
                PostMessageW(window,RENDER_DONE,static_cast<WPARAM>(job.generation),0);
        }
    }
    void fill(HDC dc, Box b, COLORREF c) {
        HBRUSH brush = CreateSolidBrush(c);
        RECT r = b.rect();
        FillRect(dc, &r, brush);
        DeleteObject(brush);
    }
    void border(HDC dc, Box b, COLORREF c) {
        HBRUSH brush = CreateSolidBrush(c);
        RECT r = b.rect();
        FrameRect(dc, &r, brush);
        DeleteObject(brush);
    }
    void text(HDC dc, Box b, const std::string &s, COLORREF c, UINT align = DT_LEFT) {
        SetTextColor(dc, c);
        SetBkMode(dc, TRANSPARENT);
        RECT r = b.rect();
        auto ws = wide(s);
        DrawTextW(dc, ws.c_str(), int(ws.size()), &r,
                  align | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
    }
    void line(HDC dc, int x, int y, int xx, int yy, COLORREF c, int thickness = 1) {
        HPEN p = CreatePen(PS_SOLID, sc(thickness), c);
        auto old = SelectObject(dc, p);
        MoveToEx(dc, x, y, nullptr);
        LineTo(dc, xx, yy);
        SelectObject(dc, old);
        DeleteObject(p);
    }
    void button(HDC dc, Box b, const std::string &s, bool chosen = false, bool on = true) {
        fill(dc, b, chosen ? RGB(69, 49, 104) : RGB(29, 31, 41));
        border(dc, b, chosen ? RGB(184, 156, 244) : RGB(69, 77, 93));
        b.x += sc(4);
        b.w -= sc(8);
        text(dc, b, s,
             !on      ? RGB(103, 110, 129)
             : chosen ? RGB(251, 244, 255)
                      : RGB(217, 221, 234),
             DT_CENTER);
    }
    void slider(HDC dc, Slider s) {
        bool on = enabled(s.id);
        text(dc, {s.box.x + sc(2), s.box.y, s.box.w - sc(4), sc(20)}, label(s.id),
             on ? RGB(224, 229, 241) : RGB(116, 124, 146));
        int left = s.box.x + sc(8), w = s.box.w - sc(16), top = s.box.y + sc(25);
        int knob = left + int(std::clamp((value(s.id) - s.lo) / (s.hi - s.lo), 0., 1.) * w);
        fill(dc, {left, top - sc(2), w, sc(5)}, on ? RGB(62, 69, 81) : RGB(36, 39, 51));
        if (on) {
            fill(dc, {left, top - sc(2), knob - left, sc(5)}, RGB(171, 133, 242));
            fill(dc, {knob - sc(5), top - sc(7), sc(11), sc(15)},
                 active == s.id ? RGB(255, 221, 138) : RGB(229, 225, 247));
        }
        if(audioTargetValid() && audioTarget==s.id)
            text(dc,{s.box.x+s.box.w-sc(22),s.box.y,sc(20),sc(19)},"A",RGB(255,205,135),DT_CENTER);
        if(circleSliderMode && sliderFamily==state.family && sliderGeneration==state.generation && sliderPlane==state.plane && sliderLabControls==labControls && (s.id==circleSliderX || s.id==circleSliderY))
            text(dc,{s.box.x+s.box.w-sc(42),s.box.y,sc(20),sc(19)},s.id==circleSliderX?"X":"Y",RGB(82,220,210),DT_CENTER);
    }
    void paintAudioPanel(HDC dc) {
        const auto panel=audioPanelBox();
        fill(dc,panel,RGB(17,22,31));border(dc,panel,RGB(90,132,155));
        button(dc,audioPageBox(),audioCirclePage?"CIRCLE [switch]":"AUDIO [switch]",audioCirclePage);
        button(dc,audioCloseBox(),"X [U]");
        button(dc,audioButton(0),audioCirclePage?(audioOn?"A STOP":"A START"):(audioOn?"STOP":"START"),audioOn);
        button(dc,audioButton(1),audioCirclePage?(circle.running()?"C STOP":"C RUN"):"CLEAR",circle.running() && audioCirclePage,audioCirclePage?(circle.running()||circleSliderMode||circleEligible()):audioTarget>=0);
        button(dc,audioButton(2),audioCirclePage&&circleSliderMode?"CENTER":"RETRY",false,audioCirclePage&&circleSliderMode?true:audioOn);
        button(dc,audioButton(3),audioCache.size()?"UNLOCK":"PREREND",audioCache.size()!=0,
               audioCirclePage ? (circle.running()||audioCache.size()!=0) : (!circle.running() && (audioTargetValid()||audioCache.size()!=0)));
        if(audioCirclePage) {
            const auto config=circleConfig;
            std::string stateText=circleSliderMode ? (circle.running()?"SLIDER CIRCLE ACTIVE":circleEligible()?"SLIDER CIRCLE READY":"SELECT TWO CONTINUOUS SLIDERS") :
                (circle.running()?"CIRCLE ACTIVE: "+complexText(state.c):circleEligible()?"CIRCLE READY: selected complex c":"SELECT A SUPPORTED JULIA/LAMBDA VIEW");
            text(dc,{panel.x+sc(12),sc(68),panel.w-sc(24),sc(22)},stateText,RGB(255,205,135));
            const double hz=circle.running()?circle.frequency(audioState.output,audioOn && audioState.active):config.base_hz;
            const std::string cacheState=audioCacheCircle && audioCacheBuilding ? " | building "+std::to_string(audioCacheNext)+"/"+std::to_string(audioCache.size()) : audioCacheCircle && audioCache.complete() ? " | discrete cache" : "";
            text(dc,{panel.x+sc(12),sc(92),panel.w-sc(24),sc(22)},"Frequency "+num(hz,3)+" Hz  |  audio "+(audioOn&&audioState.active?"active":"neutral")+cacheState,RGB(180,203,220));
            const std::string labels[3]={circleSliderMode?"Slider radius "+num(100.*sliderCircleRadius,1)+"% of span":"Circle radius "+num(config.radius,3),"Base frequency "+num(config.base_hz,3)+" Hz","Audio depth "+num(config.depth,3)};
            const double positions[3]={circleSliderMode?sliderCircleRadius/.5:config.radius/4.,config.base_hz/2.,config.depth};
            for(int i=0;i<3;++i) {
                const auto b=audioControlBox(i),track=audioTrackBox(i);
                const bool compact=b.h<sc(33);
                text(dc,{b.x,b.y,compact?std::max(1,track.x-b.x-sc(4)):b.w,compact?b.h:sc(18)},labels[i],RGB(210,220,232));
                const int knob=track.x+int(std::clamp(positions[i],0.,1.)*track.w),top=track.y;
                fill(dc,{track.x,top-sc(2),track.w,sc(4)},RGB(60,71,86));
                fill(dc,{track.x,top-sc(2),knob-track.x,sc(4)},RGB(82,220,210));
                fill(dc,{knob-sc(3),top-sc(6),sc(7),sc(12)},RGB(242,244,245));
            }
            const int y=audioControlBox(3).y;
            text(dc,{panel.x+sc(12),y,panel.w-sc(24),sc(20)},"PREREND builds discrete circle frames; UNLOCK clears.",RGB(180,203,220));
            text(dc,{panel.x+sc(12),y+sc(23),panel.w-sc(24),sc(20)},"Audio below / above 0.5 slows / speeds.",RGB(180,203,220));
            text(dc,{panel.x+sc(12),y+sc(46),panel.w-sc(24),sc(20)},"With audio off, motion uses the base frequency.",RGB(180,203,220));
            button(dc,circleModeBox(),circleSliderMode?"MODE: SLIDER CIRCLE":"MODE: SELECTED c",circleSliderMode);
            if(circleSliderMode) {
                const int y2=circleModeBox().y+sc(29);
                const bool sameContext=sliderFamily==state.family && sliderGeneration==state.generation && sliderPlane==state.plane && sliderLabControls==labControls;
                const bool xValid=sameContext && circleSliderX>=0 && circleSliderContinuous(circleSliderX);
                const bool yValid=sameContext && circleSliderY>=0 && circleSliderContinuous(circleSliderY);
                text(dc,{panel.x+sc(12),y2,panel.w-sc(24),sc(20)},xValid?"X: "+label(circleSliderX):"X: not selected",RGB(200,210,225));
                text(dc,{panel.x+sc(12),y2+sc(21),panel.w-sc(24),sc(20)},yValid?"Y: "+label(circleSliderY):"Y: not selected",RGB(200,210,225));
                text(dc,{panel.x+sc(12),y2+sc(42),panel.w-sc(24),sc(20)},"Ctrl+Shift-click sliders to choose X, Y.",RGB(180,203,220));
            }
            return;
        }
        text(dc,{panel.x+sc(12),sc(68),panel.w-sc(24),sc(22)},
             audioTargetValid()?std::string("TARGET: ")+label(audioTarget):"Shift-click any enabled slider",RGB(255,205,135));
        text(dc,{panel.x+sc(12),sc(92),panel.w-sc(24),sc(22)},
             audioCacheBuilding?("Building frames "+std::to_string(audioCacheNext)+" / "+std::to_string(audioCache.size())):
             audioCache.complete()?("Cached "+std::to_string(audioCache.size())+" frames | Level "+num(audioState.output,3)):
             audioOn?(std::string("Level ")+num(audioState.output,3)+" | "+audioState.status):"Playback loopback stopped",RGB(180,203,220));
        const std::string names[11]={"20-"+num(audioCutoffs[0],0)+" Hz",num(audioCutoffs[0],0)+"-"+num(audioCutoffs[1],0)+" Hz",
            num(audioCutoffs[1],0)+"-250 Hz","Gain","Attack","Release","Map min","Map max","Bass split 1","Bass split 2","Smoothing"};
        for(int i=0;i<11;++i) {
            const auto b=audioControlBox(i), track=audioTrackBox(i);
            std::string v;
            if(i<3)v=num(audioControls[i],2);
            else if(i==3)v=num(1+15*audioControls[i],1)+"x";
            else if(i==4)v=num(10+290*audioControls[i],0)+"ms";
            else if(i==5)v=num(50+1450*audioControls[i],0)+"ms";
            else if(i<8)v=num(100*audioControls[i],0)+"%";
            else if(i<10)v=num(audioCutoffs[i-8],0)+" Hz";
            else v=num(1000.f*audioSmoothing,0)+"ms";
            const bool compact=b.h<sc(33);
            text(dc,{b.x,b.y,compact?std::max(1,track.x-b.x-sc(4)):b.w,compact?b.h:sc(18)},names[i]+" "+v,RGB(210,220,232));
            const float pos=i<8?audioControls[i]:(i<10?(audioCutoffs[i-8]-21.f)/228.f:audioSmoothing);
            const int knob=track.x+int(std::clamp(pos,0.f,1.f)*track.w),top=track.y;
            fill(dc,{track.x,top-sc(2),track.w,sc(4)},RGB(60,71,86));
            fill(dc,{track.x,top-sc(2),knob-track.x,sc(4)},RGB(82,220,210));
            fill(dc,{knob-sc(3),top-sc(6),sc(7),sc(12)},RGB(242,244,245));
            if(i<3)fill(dc,{track.x,top+sc(7),int(std::clamp(audioState.band[i],0.f,1.f)*track.w),sc(2)},RGB(112,157,255));
        }
    }
    void marker(HDC dc, Box area, Camera cam, C z, COLORREF color) {
        double x = area.x + area.w * (.5 + (z.real() - cam.x) / cam.span),
               y = area.y + area.h * .5 - (z.imag() - cam.y) * area.w / cam.span;
        if (x < area.x + 7 || y < area.y + 7 || x > area.x + area.w - 7 || y > area.y + area.h - 7)
            return;
        line(dc, int(x) - 6, int(y), int(x) + 7, int(y), RGB(4, 4, 8), 3);
        line(dc, int(x), int(y) - 6, int(x), int(y) + 7, RGB(4, 4, 8), 3);
        line(dc, int(x) - 6, int(y), int(x) + 7, int(y), color);
        line(dc, int(x), int(y) - 6, int(x), int(y) + 7, color);
    }
    void drawTrail(HDC dc, Box area, Camera cam, const std::vector<Q> &list, COLORREF col) {
        int saved = SaveDC(dc);
        IntersectClipRect(dc, area.x, area.y, area.x + area.w, area.y + area.h);
        POINT old{};
        bool prev = false;
        for (size_t i = 0; i < list.size(); i++) {
            C z;
            if (!affine(list[i], z)) {
                prev = false;
                continue;
            }
            double x = area.x + area.w * (.5 + (z.real() - cam.x) / cam.span),
                   y = area.y + area.h * .5 - (z.imag() - cam.y) * area.w / cam.span;
            if (!std::isfinite(x) || !std::isfinite(y) || std::abs(x) > 50000 || std::abs(y) > 50000) {
                prev = false;
                continue;
            }
            POINT p{LONG(x), LONG(y)};
            if (prev && std::abs(p.x - old.x) < area.w * 2 && std::abs(p.y - old.y) < area.h * 2)
                line(dc, old.x, old.y, p.x, p.y, col);
            fill(dc, {p.x - sc(2), p.y - sc(2), sc(4), sc(4)}, i == 0 ? RGB(255, 235, 178) : col);
            old = p;
            prev = true;
        }
        RestoreDC(dc, saved);
    }
    void drawLegacyLambdaGuides(HDC dc) {
        if(!legacyLambdaMode()) return;
        const auto b=legacyLambdaBox();
        const auto &cam=state.cameras[2];
        const int saved=SaveDC(dc);
        IntersectClipRect(dc,b.x,b.y,b.x+b.w,b.y+b.h);
        const double axisX=b.x+b.w*(.5-cam.x/cam.span),axisY=b.y+b.h*(.5+cam.y/cam.span);
        if(std::isfinite(axisX) && axisX>=b.x && axisX<b.x+b.w)
            line(dc,int(axisX),b.y,int(axisX),b.y+b.h,RGB(111,112,135));
        if(std::isfinite(axisY) && axisY>=b.y && axisY<b.y+b.h)
            line(dc,b.x,int(axisY),b.x+b.w,int(axisY),RGB(111,112,135));
        bool previous=false;int oldX=0,oldY=0;
        for(int i=0;i<=192;++i) {
            const double angle=2*pi*i/192;
            const double x=b.x+b.w*(.5+(std::cos(angle)-cam.x)/cam.span);
            const double y=b.y+b.h*(.5-(std::sin(angle)-cam.y)/cam.span);
            if(!std::isfinite(x) || !std::isfinite(y) || std::abs(x)>50000 || std::abs(y)>50000) {previous=false;continue;}
            if(previous)line(dc,oldX,oldY,int(x),int(y),RGB(198,177,220));
            oldX=int(x);oldY=int(y);previous=true;
        }
        marker(dc,b,cam,C(1,0),RGB(255,221,138));
        text(dc,{b.x+sc(9),b.y+sc(5),b.w-sc(18),sc(20)},connectedLambdaMode() ? "Im outer lambda / unit circle guide" : "Im lambda / unit circle guide",RGB(233,228,241));
        text(dc,{b.x+sc(9),b.y+b.h-sc(25),b.w-sc(18),sc(20)},connectedLambdaMode() ? "Re outer lambda" : "Re lambda",RGB(233,228,241),DT_RIGHT);
        RestoreDC(dc,saved);
    }
    void drawOrbit(HDC dc) {
        if (qftFieldMode() || !orbitVisible || state.family == 9 || sampleMode() || legacyLambdaMode())
            return;
        if(directAtlasMode()) {
            if(state.plane==1) drawTrail(dc,{0,0,width,canvasH},state.cameras[1],trailA,RGB(255,222,148));
            return;
        }
        if (state.plane == 0) {
            drawTrail(dc, {0, 0, width, canvasH}, state.cameras[0], trailA, RGB(255, 222, 148));
            return;
        }
        marker(dc, {0, 0, width, canvasH}, state.cameras[state.plane],
               state.plane == 1 ? state.c : state.alpha, RGB(255, 221, 138));
        Box b{width - sc(296), sc(16), sc(280), std::min(sc(190), canvasH - sc(30))};
        if (b.h < sc(95))
            return;
        fill(dc, b, RGB(14, 15, 25));
        border(dc, b, RGB(146, 111, 204));
        text(dc, {b.x + sc(10), b.y + sc(5), b.w - sc(20), sc(20)}, "Dynamical orbit / z plane",
             RGB(236, 222, 255));
        Box plot{b.x + sc(10), b.y + sc(28), b.w - sc(20), b.h - sc(50)};
        Camera cam = (state.family == 6 || state.family == 7 || state.family == 8 || state.family == 10) ? state.cameras[0] : state.family ? Camera{state.family == 2 ? .5 : 0, 0, 5.4} : Camera{2.1, 0, 9};
        line(dc, plot.x, plot.y + plot.h / 2, plot.x + plot.w, plot.y + plot.h / 2, RGB(42, 44, 59));
        if (!state.family) {
            marker(dc, plot, cam, {2, 0}, RGB(145, 148, 171));
            marker(dc, plot, cam, {4, 0}, RGB(145, 148, 171));
        }
        drawTrail(dc, plot, cam, trailA, RGB(255, 221, 138));
        drawTrail(dc, plot, cam, trailB, RGB(171, 151, 247));
        text(dc, {b.x + sc(10), b.y + b.h - sc(22), b.w - sc(20), sc(19)},
             state.family ? "gold: selected seed orbit" : "gold: +critical / lilac: -critical",
             RGB(153, 160, 183));
    }
    void hilbertInspector(HDC dc) {
        if(!hilbertField() || !hilbertInspectorVisible || help || width<sc(520) || canvasH<sc(270))return;
        const auto& model=qqrh_hilbert::cached(state.alpha.real());
        const double overlap=model.coherence(hilbertPicked);
        const double distance=model.projective_distance(hilbertPicked);
        const double metric=model.projective_metric(hilbertPicked);
        marker(dc,{0,0,width,canvasH},state.cameras[state.plane],hilbertPicked,RGB(255,222,148));
        Box b{width-sc(330),sc(14),sc(316),sc(223)};
        fill(dc,b,RGB(12,18,30));
        border(dc,b,RGB(136,155,187));
        auto old=SelectObject(dc,smallFont);
        text(dc,{b.x+sc(12),b.y+sc(7),b.w-sc(24),sc(19)},
            "HILBERT INSPECTOR / I: hide",RGB(233,219,168));
        text(dc,{b.x+sc(12),b.y+sc(30),b.w-sc(24),sc(18)},
            "z = "+complexText(hilbertPicked),RGB(210,220,237));
        text(dc,{b.x+sc(12),b.y+sc(51),b.w-sc(24),sc(18)},
            "Squared overlap = "+num(overlap,7),RGB(210,220,237));
        text(dc,{b.x+sc(12),b.y+sc(72),b.w-sc(24),sc(18)},
            "Projective angle = "+num(distance,6)+" rad",RGB(210,220,237));
        text(dc,{b.x+sc(12),b.y+sc(93),b.w-sc(24),sc(18)},
            "Local metric g = "+num(metric,7),RGB(210,220,237));
        // Log weights avoid overflow when inspecting far from the origin.
        std::array<double,qqrh_hilbert::degree+1> weights{};
        const double scale=std::max(std::abs(hilbertPicked.real()),std::abs(hilbertPicked.imag()));
        if(scale>0. && std::isfinite(scale)) {
            const C reduced=hilbertPicked/scale;
            const double logMagnitude=std::log(scale)+.5*std::log(std::norm(reduced));
            double largest=-std::numeric_limits<double>::infinity();
            for(int n=0;n<=qqrh_hilbert::degree;++n) {
                weights[n]=2.*std::log(std::abs(model.v[n]))+2.*n*logMagnitude;
                largest=std::max(largest,weights[n]);
            }
            double total=0.;
            for(double& value:weights){value=std::exp(value-largest);total+=value;}
            for(double& value:weights)value/=total;
        } else weights[0]=1.;
        const int plotX=b.x+sc(13),plotY=b.y+sc(146),plotW=b.w-sc(26),plotH=sc(44);
        text(dc,{plotX,b.y+sc(119),plotW,sc(18)},
            "Coefficient probabilities |v_n z^n|^2 / K",RGB(155,177,207));
        line(dc,plotX,plotY+plotH,plotX+plotW,plotY+plotH,RGB(71,87,110));
        for(int n=0;n<=qqrh_hilbert::degree;++n) {
            const int left=plotX+n*plotW/(qqrh_hilbert::degree+1);
            const int right=plotX+(n+1)*plotW/(qqrh_hilbert::degree+1);
            const int barH=int(std::round(plotH*weights[n]));
            if(barH>0)fill(dc,{left+sc(2),plotY+plotH-barH,std::max(1,right-left-sc(4)),barH},RGB(210,174,94));
            text(dc,{left,b.y+sc(195),right-left,sc(17)},std::to_string(n),RGB(154,173,199),DT_CENTER);
        }
        SelectObject(dc,old);
    }
    void helpOverlay(HDC dc) {
        if (!help)
            return;
        Box b{sc(18), sc(18), std::min(sc(qftFieldMode()?1000:775), width - sc(36)), std::min(sc(334), canvasH - sc(32))};
        if (b.h < sc(190))
            return;
        fill(dc, b, RGB(16, 17, 27));
        border(dc, b, RGB(184, 156, 244));
        std::vector<std::string> lines = {
            "FRAKTALFAKTUR / native Windows controls",
            "Drag: pan   Wheel: cursor-centred zoom   Right-click: pick + orbit",
            "J / C / A: z-start, c, alpha plane   1-4: presets   F11: fullscreen",
            "E: explore picked parameter   B: back   R: reset camera",
            "S: save BMP   Shift+S: HQ   Ctrl+S/O: save/load view   H: help",
            "Esc: cancel HQ, dismiss help, or leave fullscreen",
            "Click sliders, drag, or use the wheel for fine adjustments.",
            "R(z) = c + (3/5) alpha z(8-3z) / ((2-z)(4-z))",
            "Critical seeds: (12 +/- 4i)/5. Poles: 2 and 4.",
            "Poles go to infinity; infinity returns to c - (9/5) alpha.",
            "Period labels are numerical detections up to 16, not proofs.",
            "GPU: float32. Deep zoom switches to double-precision CPU.",
            "BMP saves the canvas. HQ quality is set from the catalogue."};
        if (state.family)
            lines = {"FRAKTALFAKTUR / " + familyName(state.family) + " generation " +
                         std::to_string(state.generation),
                     "Drag: pan   Wheel: zoom   Right-click: pick + orbit   Tab: "
                     "catalogue",
                     "J/C/A: z-start / first parameter / second parameter   1-4: presets",
                     "Newton: z <- z - f/f'     Halley: z <- z - 2ff'/(2f'^2 - ff'')",
                     state.family == 1 ? "P[0]=1; P[n+1]=1+a*z*P[n](z^2)+b*z^4*P[n](z^4)"
                                       : "Graph: " + std::to_string(state.generation) +
                                             " x 1 x 1 cells, source (0,0,0) to (L,1,1)",
                     state.family == 1 ? "f(z)=(1-z)P[n](z); a and b are complex branch weights."
                                       : "f(p)=C[L](p)-target; complex relaxation multiplies the step.",
                     state.family == 1 ? "Generation is selected in the catalogue."
                                       : "C[L] counts connected bond subsets exactly; "
                                         "rendering is numerical.",
                     "Root phase: hue by final root, bands by approach time.",
                     "Dark purple: iteration limit; amber: derivative pole; grey: cutoff.",
                     "Convergence uses a scaled relative polynomial residual.",
                     "S: BMP   Ctrl+S: view   Ctrl+O: load view   F11: fullscreen",
                     "Finite diagnostics; no mathematical convergence proof is claimed.",
                     "Deep zoom uses double-precision CPU. HQ quality: catalogue."};
        if (state.family == 3) {
            lines[4] = "S(n)=(3n+1)/2^a; words (a1,...,aN) use a in {1,2,3}.";
            lines[5] = "Each word fixes n=r mod 2^(A+1), where A=sum(a).";
            lines[6] = "Embed: rho(q)=sum[j=1..A] (2*bit_j(r)-1)*q^(j-1).";
            lines[7] = "f(z)=product(z-rho); complex relaxation multiplies the step.";
            lines[8] = "Cylinder basins: colour by reached word; dark = iteration limit.";
            lines[9] = "Convergence: nearest-root distance / (1+root magnitude) < 3e-6.";
            lines[11] = "The complex embedding is a chosen geometry for exact "
                        "residue cylinders.";
        }
        if (state.family == 4) {
            auto &t = diagnostic.gardenData->transfer;
            lines[4] = "Odd states 1.." + std::to_string(t.cutoff) + "; follow S(n)=(3n+1)/2^valuation.";
            lines[5] = "At 1 or an outgoing boundary jump: restart uniformly, with feedback q.";
            lines[6] = "T(q)=Q+q*u*b^T; det(zI-T)=z^(M-L)*D(z).";
            lines[7] = "D(z)=z^L-q*sum[l=1..L] (h_l/M)*z^(L-l).";
            lines[8] = "h_l counts states taking exactly l steps to the next restart.";
            lines[9] = "This garden iterates D; the fixed zero factor is removed.";
            lines[11] = "Finite transfer model; q=1 is stochastic. Complex q deforms its spectrum.";
        }
        if (state.family == 5) {
            lines[4] = "Cayley core: q(z)=4z/(1+z)^2; q=1-((z-1)/(z+1))^2.";
            lines[5] = "P0=z; Q0=1; Pnext=4PQ; Qnext=(P+Q)^2.";
            lines[6] = "f=P[depth]-target*Q[depth]; maximum degree 2^depth.";
            lines[7] = "Newton/Halley acts on this polynomial; relaxation multiplies its step.";
            lines[9] = "Common jet scaling avoids overflowing powers; poles are not roots.";
            lines[11] = "Chosen complex dynamics from the exact kernel identity.";
        }
        if (state.family == 6) {
            lines[0] = "FRAKTALFAKTUR / " + lfunctionName(state.generation);
            lines[4] = "f(s)=L(s,chi)-target; target=0 selects the L-function zeros.";
            lines[5] = "Euler-Maclaurin continuation and functional equation; analytic jets.";
            lines[6] = "Re s in [-8,12], Im s in [-80,80]; grey means evaluator cutoff.";
            lines[7] = "CPU double precision. Converged basins use absolute L residual.";
            lines[9] = "Complex target changes the level set; relaxation changes the iteration.";
            lines[11] = "A numerical exploration of the RH/GRH objects; not a zero certificate.";
            lines[12] = "See RH_GRH_MATHEMATICS.txt and LFUNCTION_NUMERICS.txt.";
        }
        if (state.family == 7) {
            lines[0] = "FRAKTALFAKTUR / Primitive GRH Cayley / chi mod 5";
            lines[4] = "w=tanh(log(2)*(s-1/2)); sheet inverse adds i*pi*k before division by log(2).";
            lines[5] = "At target=0: f=A(s)L(s,chi), A=(5/pi)^((s+1)/2) Gamma((s+1)/2).";
            lines[6] = "A common completion factor is divided from f,f',f''; Newton/Halley is unchanged.";
            lines[7] = "GRH carrier: Re(s)=1/2 maps exactly to Re(w)=0, drawn as the vertical guide.";
            lines[8] = "Sheet k=" + std::to_string(state.generation) + " contains the selected vertical branch of atanh.";
            lines[9] = "Convergence uses |L-target|, avoiding false zeros from Gamma decay.";
            lines[11] = "This is a numerical phase portrait of the primitive GRH object, not a proof certificate.";
            lines[12] = "See PRIMITIVE_GRH_CAYLEY_MATHEMATICS.txt.";
        }
        if (state.family == 8) {
            lines[0] = "FRAKTALFAKTUR / Primitive Character Pair / chi5 x chibar5";
            lines[4] = "P(s)=Lambda(s,chi5)*Lambda(s,chibar5), with both primitive quartic characters.";
            lines[5] = "At target=0 the attractors are the union of the chi5 and chibar5 zero sets.";
            lines[6] = "The common completion factor A(s)^2 is divided from all jets; Newton/Halley is unchanged.";
            lines[7] = "L(s,chibar)=conjugate(L(conjugate(s),chi)); analytic derivative jets use the same identity.";
            lines[8] = "The paired basins expose the conjugation / functional-equation mirror geometry directly.";
            lines[9] = "A nonzero target is a normalized exploratory deformation of the pair product.";
            lines[11] = "Numerical phase portrait only; convergence is not a GRH certificate.";
            lines[12] = "See PRIMITIVE_PAIR_MATHEMATICS.txt.";
        }
        if (state.family == 9) {
            lines = {"FRAKTALFAKTUR / literal GRH Cayley observable diagnostic",
                     "Shared plane: x=log2(a), y=logit(r); drag/zoom moves all three panels together.",
                     "LEFT: phase of Theta_chi(z+), brightness from log|Theta|.",
                     "MIDDLE: phase + magnitude of R_chi(z+)=Theta'/Theta.",
                     "RIGHT: signed magnitude of C_chi(a,r), the literal two-point observable.",
                     "z+ = a-2ar+2ia sqrt(r(1-r)); z- = conjugate(z+).",
                     "Theta_chi(z)=completedPair_chi(1/2+sqrt(z)) on the principal slit branch.",
                     "C=4a[z-R(z-)-z+R(z+)]/(z--z+).",
                     "Critical-line zeros approach the slit boundary r -> 1; off-line zeros would be interior failures.",
                     "Right-click reports numerical a,r and C at the clicked point.",
                     "1-4: boundary/wide/high/extreme-boundary presets. Palette buttons change contrast only.",
                     "CPU double precision; all three panels share each expensive completed-L evaluation.",
                     "Numerical visualization only. See GRH_OBSERVABLE_MATHEMATICS.txt."};
        }
        if (state.family == 10) {
            lines = {"FRAKTALFAKTUR / GRH Phase-Feedback Garden / primitive chi mod 5",
                     "Cayley plane w on sheet 3; the completed primitive-L zeros remain fixed attractors.",
                     "Base motion is exact completed-L Newton or Halley after common-factor cancellation.",
                     "A bounded residual-phase kick is added: kappa*Phi(f;tau)/(1+0.4|w|^2).",
                     "Phi=tanh(0.8|f|)*(f/|f|)*exp(i*tau*arg(f)); Phi tends to zero at every zero.",
                     "Therefore feedback changes basin boundaries without moving the GRH zero attractors.",
                     "kappa controls turbulence; tau twists residual phase; complex relaxation rotates the root step.",
                     "Preset 1: flowing default. 2: eddy zoom. 3: turbulent weave. 4: Halley feedback.",
                     "The vertical Cayley carrier Re(w)=0 is the image of Re(s)=1/2.",
                     "This nonlinear feedback map is exploratory dynamics built from the formal GRH object.",
                     "It is NOT itself a new GRH equivalence or proof certificate.",
                     "CPU double precision; the launcher accepts --threads and --refine options.",
                     "See GRH_PHASE_FEEDBACK_MATHEMATICS.txt."};
        }
        if (state.family == 11) {
            lines = {"FRAKTALFAKTUR / Spectral Jet Determinant",
                     "F(x)=x^2+c+eta*d^2*(x^2-d^2)/(x^2+d^2)^2; direct rational iteration.",
                     "Two equal positive atoms: q=1/2-d and 1/2+d; centered coordinate x=z-1/2.",
                     "J: x-start plane. C: complex c plane. A: complex eta plane.",
                     "The parameter planes follow the selected seed, initially x=0.",
                     "Right-click in J traces an orbit and selects its start as the parameter seed.",
                     "Pole markers toggles the guides at +id and -id. Seed=0 restores the marked seed.",
                     "Drag sliders or use the wheel. Spectral spacing d controls the two-atom separation.",
                     "1: lace. 2: islands. 3: filaments. 4: quadratic control (eta=0).",
                     "Escape palette: dark means not escaped at this budget; magenta means numerical failure.",
                     "Pole trap and orbit phase colour finite orbit geometry, including unresolved points.",
                     "S: BMP; Ctrl+S/O: save/load view; HQ: catalogue quality; F11: fullscreen; Tab: catalogue.",
                     "GPU at normal zoom; double-precision CPU at deep zoom. See SPECTRAL_JET_MATHEMATICS.txt."};
        }
        if (spectralGen2()) {
            lines = {"FRAKTALFAKTUR / Spectral Jet Generation 2: three atoms",
                     "F(x)=x^2+c+eta*(R_s*R_(s+2)/R_(s+1)^2-1); choose jet order s=1,2,3.",
                     "Centered atoms: -d, 0.35d, +d. Their positive locations are q=1/2+atom.",
                     "Weights: (1-m)/2, m, (1-m)/2. Middle weight m changes the spectral geometry.",
                     "J: initial x. C: complex c. A: complex eta. Parameter planes follow the selected seed.",
                     "Right-click in J traces an orbit and selects the complex parameter seed.",
                     "Atom guides mark the three real atoms, not the map's complex poles.",
                     "Sliders: c, eta, spacing d, middle weight m, jet order s and both seed components.",
                     "1: Triad. 2: Split branches. 3: Second jet. 4: Third jet.",
                     "Smooth escape: dark is unresolved at the budget; magenta is numerical failure.",
                     "Denominator trap measures cancellation near R_(s+1)=0, not Euclidean pole distance.",
                     "S: BMP; Ctrl+S/O: views; HQ: catalogue quality; F11: fullscreen; Tab: generations.",
                     "Canceled polynomial evaluation crosses spectral atoms safely. See SPECTRAL_GENERATION_2.txt."};
        }
        if (quantumMode()) {
            lines={"FRAKTALFAKTUR / Quantum Measurement Histories",
                "Each point is a conditioned weak-measurement state on the Bloch sphere.",
                "K_i=(I+epsilon*n_i.sigma)/sqrt(N*(1+epsilon^2)); sum K_i^dag K_i=I.",
                "Rotate the state by the unitary kick, choose a Born-weighted outcome, normalize.",
                "J: rotatable sphere. C: equal-area longitude/height atlas. A: mean/history comparison.",
                "Drag: rotate. Wheel: zoom. Arrow keys: rotate. R: reset orientation and zoom.",
                "1: tetrahedron. 2: octahedron. 3: icosahedron. 4: kicked dodecahedron.",
                "Strength changes the measurement. Geometry changes its directions. Kick changes precession.",
                "New history / N changes the replay seed. Reusing a seed reproduces the same chains.",
                "Mean view: cyan is exact ensemble decay, amber is a finite-chain estimate (before burn-in).",
                "Density uses retained states after burn-in; finite samples are not a dimension certificate.",
                "S: BMP; Ctrl+S/O: views; HQ: renderer-specific sampling; Tab: catalogue; F11: fullscreen.",
                "Parallel CPU sampling; cached points support camera and colour changes without resampling."};
        }
        if (sphereMode()) {
            lines={"FRAKTALFAKTUR / Spherical Fractals / "+std::to_string(state.generation),
                state.generation==3 ? "McMullen: f(z)=z^3+lambda/z^3 on the Riemann sphere."
                                    : "Four circle reflections generate a spherical group limit set.",
                state.generation==3 ? "Backward iteration chooses uniformly among the six preimages, with multiplicity."
                                    : "Reduced reflection words choose among the other three generators at each step.",
                state.generation==3 ? "Lambda magnitude and phase change the map; topology depends on the parameter."
                                    : "Tangency gives an Apollonian gasket; separating the circles gives Schottky dust.",
                "J: rotatable sphere. C: equal-area longitude/height atlas. A: front/back hemispheres.",
                "Drag: rotate. Wheel: zoom. Arrow keys: rotate. R: reset orientation and zoom.",
                "1-4: presets. Circle separation applies to Schottky; lambda controls apply to McMullen.",
                "Conformal display boost redistributes the visible geometry without resampling the dynamics.",
                "N: new reproducible sample. E/B: raise/lower the sample budget. Replay seed saves with views.",
                "Density measures sampled words or inverse branches, not Born probabilities or uniform area.",
                "Finite samples reveal geometry; they do not certify dimension or parameter-specific topology.",
                "S: BMP; Ctrl+S/O: views; HQ: renderer-specific sampling; Tab: catalogue; F11: fullscreen.",
                "Parallel CPU sampling; cached points support camera and colour changes without resampling."};
        }
        if (spinMode()) {
            lines={"FRAKTALFAKTUR / Dissipative Spin Chaos / "+std::to_string(state.generation),
                "Each step: tilt about y, twist about z by k*height, then damp toward the south pole.",
                "The spin length stays one. Initial points are seeded; subsequent dynamics is deterministic.",
                state.generation==3 ? "J: parameter atlas. C: selected sphere. A: selected equal-area atlas."
                                    : "J: sphere. C: equal-area atlas. A: front/back hemispheres.",
                state.generation==3 ? "Atlas: drag pans, wheel zooms at cursor, right-click selects k/tau, E opens its sphere."
                                    : "Drag: rotate. Wheel: zoom. Arrows: rotate. R: reset camera. E/B: sample budget.",
                state.generation==3 ? "B returns to the parameter atlas. R resets its bounds. Grid width controls sampling resolution."
                                    : "1-4: presets. N selects new initial points. Camera and palette changes reuse cached trajectories.",
                "Cloud colours: visit density, finite-time tangent growth, or mean log area change.",
                "Atlas colours: finite-time tangent growth, mean log area change, or final spin height.",
                "Burn-in discards transients; cloud burn-in is at least the Lyapunov averaging window.",
                "The stretching estimate propagates an analytic tangent derivative along each orbit.",
                "Finite samples and positive finite-time growth do not certify chaos, stationarity or dimension.",
                "S: BMP; Ctrl+S/O: views; HQ: denser cloud or parameter grid; Tab: catalogue; F11: fullscreen.",
                "Parameter scans use the same seeded initial state in each cell; coexisting basins can be missed."};
        }
        if(projectMode()) {
            lines={projectTitle(state.generation),
                "Drag: pan   Wheel: cursor-centred zoom   Right-click: trace orbit   1-4: presets",
                "This entry uses the complex initial-state plane. Its update rule is fixed.",
                formula(state),
                state.generation==1 ? "GRH: finite polynomial model of the centered completed chi5/chibar5 pair."
                : state.generation==2 ? "PI: actual binary pairs at n=1024+offset+t, minus the fixed-anchor drift 1024*c(n)."
                : state.generation==3 ? "NSE: spectral energies of an exact periodic shear; viscosity changes coefficients."
                : state.generation==4 ? "COLLATZ: the entire shortcut extension is applied twice per displayed step."
                : "P_c(d,q): q=2 GP-4 quintic in the complex dimension variable sigma=2d-1.",
                state.generation==1 || state.generation==4 ? "Direct dynamics: finite cycle detection and unresolved orbit diagnostics."
                                                         : "Newton dynamics: root basins with numerical convergence thresholds.",
                "An iteration limit or large-magnitude cutoff is not an escape theorem.",
                "These complex dynamical maps do not prove the underlying project conjectures.",
                "Palettes: basin/cycle phase, convergence/recurrence time, finite orbit structure.",
                "S: BMP   Ctrl+S: view   Ctrl+O: load view   R: reset camera   Tab: catalogue",
                "The command --plot-five DIRECTORY saves all five maps and a labelled contact sheet.",
                "CPU double precision. HQ quality: catalogue."};
        }
        if(riemannMode()) {
            lines={riemannTitle(state.generation),
                "Drag: pan   Wheel: cursor-centred zoom   Right-click: trace orbit   1-4: presets",
                state.generation>=4 ? "Five fixed moments c0..c4 determine this polynomial; the moment order is H2."
                                    : "Finite witness H1: two nodes. H2: three nodes with one prescribed anchor.",
                formula(state),
                state.generation==7 ? "Joukowski coordinate: t=(z+1/z)/2, with t=(q-mu)/sigma; the cleared expression is polynomial."
                    : state.generation>=4 ? "Standardized coordinate: z=(q-mu)/sigma, with mean mu and positive scale sigma."
                                          : "kappa(z)=(27/4) z (1-z)^2; generations differ in their polynomial pullback.",
                "Newton: z <- z - alpha P/P'. Halley: z <- z - alpha 2PP'/(2P'^2-PP'').",
                "The complex relaxation alpha is nonzero and has magnitude at most 2.",
                state.generation==6 ? "Jacobi closure sets the terminal diagonal to zero; this is an explicit finite model choice."
                                    : "The witness uses finite rounded RH-branch moments; its construction is numerical.",
                state.generation>=4 ? "The witness anchor is diagnostic only; these fixed moment polynomials do not depend on it."
                                    : "H2 anchor changes may fail positivity checks; model status reports such failures.",
                "Basin colours and recurrence diagnostics do not prove the infinite RH binding.",
                state.generation>=4 ? "BMP exports save moments, standardization, witness diagnostics and the actual iteration."
                                    : "BMP exports save the actual model's moments, nodes, weights and residual.",
                "S: BMP   Ctrl+S: view   Ctrl+O: load view   R: reset camera   Tab: catalogue",
                "CPU double precision. HQ quality: catalogue."};
        }
        if(cubicMode()) {
            lines={"RH / Jacobi cubic Julia atlas",
                "Direct iteration: f_c(z)=z^3-A*z+c, A=1+h+b^2/3 from five fixed RH moments.",
                "The finite Jacobi characteristic cubic is translated to its depressed cubic form.",
                "Atlas: each pixel is c; follow BOTH critical points +/- sqrt(A/3).",
                "Right-click the atlas to select c and open its Julia plane. C or B returns to the atlas.",
                "J: selected Julia plane. Right-click there to trace an initial-state orbit.",
                "An escape-radius crossing detects escape numerically; budget-limited orbits stay unresolved.",
                "Nonescape within a finite budget does not certify a connected Julia set.",
                "1: critical atlas. 2: symmetric Julia. 3: critical-fixed Julia. 4: complex Julia.",
                "Palettes: critical fates, escape time, finite orbit structure. A is fixed; c changes the map.",
                "Drag: pan. Wheel: zoom. R: reset camera. Tab: catalogue. H: help.",
                "S: BMP; Ctrl+S/O: views; HQ: catalogue quality. CPU double precision.",
                "The finite RH moment model and this cubic dynamics do not prove RH."};
        }
        if(quotientMode()) {
            lines={"RH / Jacobi quotient Julia atlas",
                "Direct rational iteration: f_c(z)=lambda*(z-b-1/z)+c, lambda=1/sqrt(h)>1.",
                "Consecutive orthogonal polynomials give (z*z-b*z-1)/(sqrt(h)*z).",
                "Five fixed RH moments determine b and h; this is a finite Jacobi quotient.",
                "Atlas: each pixel is c; follow BOTH critical points +i and -i.",
                "Right-click the atlas to open its Julia plane. C or B returns; J selects Julia.",
                "Julia view colours the infinity basin. Right-click to trace a finite orbit prefix.",
                "Pole 0 maps to infinity; infinity is fixed, with multiplier sqrt(h)<1.",
                "An escape-radius crossing detects the infinity basin numerically; finite nonescape is unresolved.",
                "1: critical atlas. 2: symmetric Julia. 3: critical-fixed Julia. 4: complex Julia.",
                "Palettes: critical fates / escape phase, escape time, finite orbit structure.",
                "Drag: pan. Wheel: zoom. R: reset. Tab: catalogue. S: BMP; Ctrl+S/O: views.",
                "The finite RH moment model and this rational dynamics do not prove RH."};
        }
        if(tripleMode()) {
            lines={momenttriple::title(state.generation),momenttriple::formula(state.generation),
                "A=1+h+b*b/3; a=1+b*b/4; eta=sqrt(h), from the fixed RH point moments.",
                state.generation==1 ? "Conjugation reverses orientation; the second iterate is holomorphic of degree nine." :
                state.generation==2 ? "Q+(z)=z*z-a+c, then Q-(z)=z*z-a-c. A displayed step is the full return." :
                                     "The rational map has degree three; its simple pole 0 maps to infinity.",
                "Atlas: each pixel is c; every finite critical orbit is followed.",
                "Right-click atlas: choose c and open Julia. J: Julia. C / B: atlas.",
                "Right-click Julia: trace a finite orbit. Dark nonescape stays unresolved.",
                "Palette 0 encodes the escaped-critical subset; it is not a connectedness label.",
                "1: atlas. 2: c=0 Julia. 3: critical fixed. 4: complex Julia.",
                "Drag: pan. Wheel: zoom. R: reset. Tab: catalogue. H: help.",
                "S: BMP; Ctrl+S/O: views. HQ: higher resolution. CPU double precision.",
                "These three iterated maps are visualization constructions from finite moments, not RH proofs."};
        }
        if(extraMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "Fractal dynamics added to the original 18-map RH Lab GPU v1.8 catalogue.",
                "J: starting-z plane. C/B: parameter-c portrait. P: cycle palette. 1-4: presets.",
                "Parameter portraits start from z=0; Newton and Halley maps always start from each pixel.",
                "Right-click a parameter to open its Julia plane; right-click Julia to trace finite orbits.",
                "Adjust real lambda and the iteration budget. The two selected-c sliders apply to Julia views.",
                "GPU computes Shader Model 5 fractal pixels; deep zoom automatically uses CPU double precision.",
                "GPU and CPU floating-point classifications may diverge near fractal boundaries and poles.",
                "Dark pixels mean finite-budget nonescape or nonconvergence, not a certified set membership.",
                "Drag pan / wheel zoom / R reset / Tab catalogue / S BMP / Ctrl+S/O views / H help.",
                "This is a mathematical visualization, not a proof of RH, Collatz, or an L-function hypothesis."};
        }
        if(nseNewMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "B: exact shear data. D: symbolic scale models / finite projection or slice.",
                "Iteration and symbolic branches are rendering constructions, not physical NSE time.",
                "D h=1/102 is illustrative; no full PDE flow is represented.",
                "CPU parallel double. Finite budget and floating-point boundaries are numerical.",
                "Right-click: inspect classification. Orbit traces are disabled.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(nseBTenMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "a=exp(-t); R_a(z)=0.5*(a*z/(1-a*z)+a/(z-a)).",
                "Periodic shear Fourier data with constructed complex iteration; not NSE time evolution.",
                "J: initial-state plane; C/B: parameter c plane. Right-click parameter: choose c.",
                "Shear coupling and Fourier decay t are adjustable, including circular slider motion.",
                "CPU parallel double; finite iteration, pole and convergence classifications are numerical.",
                "Dark pixels are unresolved at the selected finite iteration budget.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(nseBNextMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "CPU parallel double; finite classifications are numerical only.",
                "Adjust map coupling and the additional labeled parameter slider.",
                "J: initial state; C/B: c plane for dual modes. Right click: inspect.",
                "Heat modes use an adaptive bounded Fourier sum; cutoffs are indeterminate.",
                "Cayley, moving poles and crossed shear use finite-time tangent-growth colors.",
                "Crossed shear is a synthetic torus composition; finite tangent growth is not NSE flow.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(torusCrossMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "Finite K=16 Fourier shear; gamma, delta and the labeled third parameter are adjustable.",
                "Synthetic area-preserving torus map, not NSE fluid evolution.",
                "Colors show finite-time growth of an initial tangent; not a proof of chaos or fractality.",
                "Driven mode evolves theta from zero; arbitrary omega need not be periodic.",
                "CPU parallel double; slider-circle and audio modulation are supported.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(identity20Mode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "Identity-derived finite portrait; not an NSE flow or proof of fractality.",
                "First ten: equal-kick orbit diagnostics; detail gain is an optical parameter.",
                "First four use resonance detuning from gamma_m(kappa), not absolute gamma.",
                "Last ten: synthetic orthogonal or parabolic transport with two independent kicks.",
                "CPU parallel double; slider-circle and audio modulation supported.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(broadMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "Finite numerical iteration; poles and escape thresholds are numerical classifications.",
                "Near-return colors indicate a finite numerical recurrence, not a proven periodic orbit.",
                "Map strength and the labeled auxiliary parameter are adjustable.",
                "CPU parallel evaluation; audio and circle controls are supported.",
                "Circular prerender can cache completed frames on the GPU when available.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(clownMode()) {
            const auto& spec=frk_extra::broad_spec(state.generation-279);
            const std::string controls=(spec.uses_lambda ? std::string("Strength: ")+frk_extra::broad_strength_name(state.generation-279) : "Strength disabled")+
                (spec.uses_aux ? std::string("; auxiliary: ")+spec.aux_name+(spec.aux_integer?" (integer).":".") : "; auxiliary disabled.");
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "Constructed finite maps; numerical classifications do not certify NSE flow or fractality.",
                controls,
                "Each pixel/frame resets declared companion state; legacy z-only orbit traces are disabled.",
                "J: initial state; C/B: c plane where enabled. Right-click: finite classification.",
                "CPU double evaluation; optional GPU storage/playback of completed frames only.",
                "Audio targets enabled sliders; circular slider axes exclude integer controls.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(cf2Mode()) {
            const auto& spec=frk_extra::broad_spec(state.generation-279);
            const std::string controls=(spec.uses_lambda ? std::string("Strength: ")+frk_extra::broad_strength_name(state.generation-279) : "Strength disabled")+
                (spec.uses_aux ? std::string("; auxiliary: ")+spec.aux_name+"." : "; auxiliary disabled.");
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "CLOWNFIESTA-derived finite maps; numerical portraits do not prove NSE or fractality.",
                controls,
                spec.dual ? "Dynamic plane: pixel z, selected c. Parameter plane: pixel c, seed 0.37+0.19i." :
                            "Dynamic plane only: pixel z; c unused.",
                "Companion states reset per pixel and per frame; scalar orbit traces disabled.",
                "CPU parallel double; optional GPU storage/playback of completed frames only.",
                "Audio targets enabled sliders; continuous circles use declared domains.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(cf3Mode()) {
            const auto& spec=frk_extra::broad_spec(state.generation-279);
            const std::string controls=(spec.uses_lambda ? std::string("Strength: ")+frk_extra::broad_strength_name(state.generation-279) : "Strength disabled")+
                (spec.uses_aux ? std::string("; auxiliary: ")+spec.aux_name+(spec.aux_integer?" (integer).":".") : "; auxiliary disabled.");
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "CLOWNFIESTA-derived finite maps; numerical portraits do not prove NSE or fractality.",
                controls,
                spec.dual ? "Dynamic plane: pixel z, selected c. Parameter plane: pixel c, seed 0.37+0.19i." :
                            "Dynamic plane only: pixel z.",
                "Companion states reset per pixel and per frame; scalar orbit traces disabled.",
                "CPU parallel double; optional GPU storage/playback of completed frames only.",
                "Audio targets enabled sliders; circles use declared continuous domains.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(aDaggerFiveMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "Five constructed finite maps from cubic cusp and discriminant formulas.",
                "gamma is the selected complex parameter; lambda scan and critical lambda* lie in [0,0.5].",
                "J: starting-z plane. C/B: gamma plane with seed z0=0.37+0.19i.",
                "Each pixel/frame resets companion state; legacy z-only orbit traces are disabled.",
                "Finite escape and root-residual colors do not certify an NSE implication or fractality.",
                "CPU double evaluation; optional GPU storage/playback of completed frames only.",
                "Audio targets enabled sliders; continuous gamma/lambda slider circles are supported.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(feffAMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "A-jet data plus explicitly added numerical iterations; not NSE time evolution.",
                "Radial n selects the derivative order 2..12; Fibonacci coupling 1 matches the chosen jet data.",
                "The Hamiltonian kick map is synthetic; the frozen stream is a field, not a fractal claim.",
                "Halley markers show Schwarzian zeros; traps classify finite orbit proximity.",
                "CPU parallel double; magnitude and root thresholds are numerical.",
                "Right-click: inspect classification. Drag pan / wheel zoom / S BMP / Ctrl+S/O / Tab."};
        }
        if(jetExtraMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "Fourier/Gram data derive from A initial jets; quadrature uses finite limits.",
                "Stream, Borel and transfer iterations are added models, not NSE time.",
                "Mirror product is not a second iterate; trace threshold is finite.",
                "CPU parallel double; poles and convergence are numerical classifications.",
                "Right-click: inspect classification; finite orbit traces are disabled.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(gaugeMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "Depth N controls an exact finite scalar gauge-action model, not physical NSE time.",
                "Normalized optical intensity has mean 1; raw intensity also includes B and 4^(-N).",
                "Amplitudes a=2, b=3 give the canonical p model; sliders generalize its weights.",
                "Phase offsets enter each dyadic factor; F x F remains canonical.",
                "Amplitude spectrum uses D_N; intensity spectrum uses D_N-D_N, a different support.",
                "Interval and polar images use explicitly chosen similarities; finite views have finite depth.",
                "Presets 1-4: default, depths 3, 6, 9. Raw scale uses log10(B).",
                "Physical identification and an NSE fractal conclusion remain open.",
                "CPU parallel double. Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(a48Mode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "A-profile identities and constructed iteration; not Navier-Stokes time evolution.",
                "C/B: parameter plane; J: starting-state plane. Preset 2 switches when available.",
                "Map and shape controls appear where applicable; some parameters use finite quadrature.",
                "CPU parallel double. Numerical cutoff, unresolved branch or pole is not a divergence proof.",
                "Finite-state fields and cycles are numerical observables, not proof of fractality.",
                "Right-click selects c where available; model-parameter planes provide inspection.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(borelTenMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "Borel, jet and envelope maps are synthetic iterations, not NSE time evolution.",
                "C/B: parameter plane; J: dynamical plane. Presets 1 and 2 select views when available.",
                "Borel and spectral cut maps use a fixed principal branch; cut/precision stops are indeterminate.",
                "Interpolation exposes separate degree d and lambda; Fourier filter exposes lambda and heat t.",
                "CPU parallel double; magnitude and convergence thresholds are finite numerical classifications.",
                "Right-click: parameter selects c; dynamical view inspects finite orbit.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(aTenMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "A initial-profile identities feed added complex iteration; not NSE time evolution.",
                "Fourier mode: each pixel supplies the parameter; fixed initial state is z=0.",
                "Gradient and reciprocal symbol: C/B parameter plane, J dynamical plane; preset 2 also switches.",
                "Fourier: finite quadrature, |z|<=80; singularity color can mean numerical indeterminacy.",
                "Right-click: inspect classification; full-state orbit traces are disabled.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
            if(state.generation==161)lines[5]="Finite terminal chart angle is a numerical observable, not proof of fractality.";
        }
        if(eightyMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                state.generation==98 ? "Each pixel is the parameter p; z0 is the selected c." : "Each pixel supplies the initial state.",
                "C and lambda sliders are active only where used by this map.",
                "CPU parallel double. Magnitude thresholds are finite numerical classifications.",
                "Right-click: inspect classification. Orbit traces are disabled for these systems.",
                "Magenta: numerical singularity. Dark: unresolved at the finite budget.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(sixtyMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                state.generation==71 ? "Each pixel is parameter w; seed z0=0." : state.generation==85 ? "Each pixel is spectral parameter E." : "Each pixel supplies the displayed initial state.",
                "C and lambda sliders are active only where used by this map.",
                "CPU parallel double. Magnitude thresholds are finite numerical classifications.",
                "Right-click: inspect classification. Orbit traces are disabled for these systems.",
                "Magenta: numerical singularity. Dark: unresolved at the finite budget.",
                "Projective maps treat infinity as a valid state where the formula permits it.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(fortyMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                state.generation==51 ? "Each pixel is parameter w; seed z0=0." : state.generation==65 ? "Each pixel is the spectral parameter E." : "Each pixel supplies the initial state.",
                "C and lambda sliders are active only where used by this map.",
                "CPU parallel double. Magnitude thresholds are finite numerical classifications.",
                "Right-click: inspect classification. Orbit traces are disabled for these systems.",
                "Magenta: numerical singularity. Dark: unresolved at the finite budget.",
                "Projective maps treat infinity as a valid state where the formula permits it.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(twentyMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                state.generation==34 ? "Pixel is parameter w; the tracked critical point is sqrt(lambda)." : "Each pixel supplies the displayed initial condition / spectral parameter.",
                "C and lambda sliders are enabled only for maps that use them.",
                "Parallel CPU double; finite threshold colors are numerical observations.",
                "Right-click: inspect classification. Orbit trace disabled for these systems.",
                "Magenta marks singularity; dark means unresolved at finite budget.",
                "Gaussian CF uses finite itinerary colors; near-zero means numerical termination.",
                "Drag pan / wheel zoom / S BMP / Ctrl+S/O views / Tab catalogue."};
        }
        if(structuralMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "Finite structural dynamics in the pixel plane; parallel CPU double.",
                "C and lambda sliders are enabled only when used by this model.",
                "Trace, projective, reciprocal-memory and time-driven models carry extra state; no z-only orbit trace.",
                "Magenta: numerical singularity. Dark: unresolved at finite budget.",
                "Projective colors describe finite chordal iteration, not Euclidean escape.",
                "S BMP / Ctrl+S/O views / Tab catalogue. Numerical pictures, not proofs."};
        }
        if(newTenMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "Each pixel is the initial z. Drag pan / wheel zoom / right-click orbit.",
                "Selected c and lambda control the dynamical maps; Newton maps use neither.",
                "CPU parallel double precision; no GPU implementation for these ten entries.",
                "Magenta: pole or numerical singularity. Dark: unresolved at the finite budget.",
                "Xi jet: numerical degree-six truncation of actual Theta(200w), normalized at 0.",
                "Binary: toy bits 110100, low-power first. No input digit claim.",
                "S BMP / Ctrl+S/O views / Tab catalogue. Numerical pictures, not proofs."};
        }
        if(hilbertMode()) {
            lines={std::string(frk_extra::extra_catalogue[state.generation-1].label),formula(state),
                "Finite Hardy space: 13 coefficients, n=0..12; b_n=200^n*a_n/a_0 from the original Theta table.",
                "R is the scaled radius. Physical Theta radius r=200R. v_n=b_n*R^n, normalized to norm 1.",
                "Overlap: |<w(z),v>|^2/||w(z)||^2. Projective ray angle = acos(sqrt(overlap)), in radians.",
                "Metric: g=partial_z partial_conj(z) log ||w(z)||^2; palette displays g/(1+g).",
                "Right-click either field: inspect angle, local metric, and 13 probabilities. I: show/hide inspector.",
                "Kernel H(z)=sum v_n^2 z^n. H=0 means w(z) is orthogonal to v in this finite model.",
                "Kernel Newton follows z-H/H'; kernel feedback follows z^2+c-.35*H/H'.",
                "Shift and angular entries use c_k=<B^k v,v>; their existing dynamics are preserved.",
                "J: Julia / starting-z plane. C/B: parameter portrait for shift or kernel-feedback fractals.",
                "Drag pan / wheel zoom / R reset / Tab catalogue / P palette / S BMP / Ctrl+S/O views.",
                "Finite numerical geometry and new dynamical maps. No full-Theta tail bound or RH proof."};
        }
        if(masterMode()) {
            if(labControls) {
                lines={masterTitle(state.generation),
                    "T: preset bank (Original Lab / Currents / Weaves). 1..4: bank presets. V: main controls.",
                    "F: map. D: Julia chart. I: coloring. K: Taylor degree. P: three original palettes.",
                    "Cayley currents multiply the host by (1+d)/(1-d); conjugate currents reverse orientation.",
                    "Alternating tides switch ordinary / conjugate carriers; inertial eddies add previous-step motion.",
                    "Twist rotates feedback in maps 9 / 11. Blend mixes z with conjugate(z) in maps 10 / 11.",
                    "Charts: Cartesian z=w; reciprocal z=1/w; log-polar z=exp(w); Joukowski z=(w+1/w)/2.",
                    "Charts change Julia pixels only. Orbit traces follow inverse branches; chart poles end a trace.",
                    "Colors: original; endpoint phase; circle trap; rotated cross trap; orbit winding;",
                    "feedback phase; finite-tail period; orbit radius. Exposure and frequency change coloring.",
                    "Power sets the polynomial host; gain scales feedback; relaxation mixes old and proposed states.",
                    "Memory controls the inertial map. Trap radius / angle shape the circle and rotated cross.",
                    "J: Julia. C/B: c. A: lambda. Tab: catalogue. S: BMP; Ctrl+S/O: views. HQ: supersampling.",
                    "GPU float32; --cpu uses double/long-double. Numerical limits stay unresolved."};
            } else {
                lines={masterTitle(state.generation),formula(state),
                    "V: lab controls. T: preset bank. F: map. D: Julia chart. I: coloring. K: Taylor N=8 / 16 / 32.",
                    "J: Julia. C/B: c portrait. A: complex lambda. Portraits follow fixed physical seed z0=0.",
                    "R is the normalized angular radius; level selects the candidate's equipotential or count level.",
                    "Julia charts affect pixels and orbit traces; c and lambda coordinates remain unchanged.",
                    "Right-click a parameter plane to select c or lambda and open Julia; Julia click traces an orbit.",
                    "Main presets 1..4: default Julia; seeded c portrait; degree 8 Julia; degree 32 Julia.",
                    "Lab banks: Original Lab / Currents / Weaves. V exposes their presets and Twist / Blend sliders.",
                    "P: three original palettes. [ / ]: hue. Comma / period: bands. Drag: pan. Wheel: zoom.",
                    "R: reset camera. Tab: catalogue. H: help. F11: fullscreen. Save orbit: displayed chart trace.",
                    "S: BMP; Ctrl+S/O: views. HQ: catalogue quality. Exports include all experimental parameters.",
                    "Magnitude |z|>16 is a display cutoff; finite-tail periods are numerical recurrence observations.",
                    "GPU float32; --cpu: CPU reference. Finite budgets and numerical limits do not certify RH."};
            }
        }
        if(legacyLambdaMode()) {
            lines={"Original BKQR lambda map / native catalogue",formula(state),
                "This entry scans complex lambda using the original finite ensemble and host-map policies.",
                "A: lambda plane only. F: host. B: GREEDY / SUB / ADD. C: RAW / SELFDUAL / COMPACT.",
                "Hosts: Julia, Newton, Tricorn, Burning Ship, Nova. The power and complex c define the host.",
                "P / M: cycle nine metrics. Palette row also selects previous or next metric.",
                "Candidate: gradient of sampled statistics. Lyap: finite separation growth, not a rigorous exponent.",
                "Quality and precision presets choose the finite grid and seed budget; step budget truncates orbits.",
                "The complex domain is a square with equal axes; default bounds are [-2,2] x [-2,2].",
                "Drag inside the square: pan. Wheel: cursor-centred zoom. Right-click: lambda coordinate readout.",
                "1: raw greedy. 2: raw subtract. 3: selfdual greedy. 4: compact greedy.",
                "R: reset bounds. S: BMP. Ctrl+S/O: views. Tab: catalogue. H: help. F11: fullscreen.",
                "These sampled diagnostics reproduce the old dynamics; numerical textures do not certify phase transitions."};
        }
        if(connectedRhLambdaMode()) {
            lines={"BKQR outer lambda / "+std::string(masterTitle(state.generation)),
                "RH host Q_j(z)=z^2+c+eta*response_j(z); outer update z_next=z+(1+sigma*H(lambda))*(Q_j(z)-z).",
                "Lambda is the complex pixel coordinate. Inner complex eta is an independent RH-host control.",
                "B: branch GREEDY / SUB / ADD. C: H = RAW / SELFDUAL / COMPACT. K: Taylor N = 8 / 16 / 32.",
                "Choose Master, Sub_1 or Sub_2 in the catalogue. Sub_2 fixes angular x=-1.",
                "At lambda=0 the update is Q_j. Forced SUB at lambda=1 is identity (continuous pole extension).",
                "GREEDY freezes at lambda=1 only where Q_j is finite and its SUB branch is chosen.",
                "P / M: nine sampled metrics. Candidate is a sampled gradient; lyap/twin are finite separation growth.",
                "Quality and precision presets change grid/seed budgets. Step budget truncates the finite ensemble.",
                "Square domain: drag to pan, wheel to zoom, right-click for lambda readout. A stays in this plane.",
                "1: raw greedy. 2: raw subtract. 3: selfdual greedy. 4: compact greedy. RH host controls are retained.",
                "R: reset bounds. S: BMP. Ctrl+S/O: views. Tab: catalogue. H: help. F11: fullscreen.",
                "Finite Taylor hosts and sampled wrapper diagnostics do not certify RH or infinite-time phase boundaries."};
        }
        if(connectedQqrhLambdaMode()) {
            lines={std::string(qqrhTitle(state.generation))+" / original BKQR outer lambda wrapper",
                state.generation<=2 ? "Direct host Q=c+eta*(F(b*z+h)-F(h)); eta=0 gives the constant host c."
                                    : "Feedback host Q=z^2+c-eta*F(b*z+h)/(b*F'(b*z+h)); eta=0 gives z^2+c.",
                "Outer update: z_next=z+(1+sigma*H(lambda))*(Q-z). Inner complex eta is independent of pixel lambda.",
                "Channels: curvature, dyadic, Laplacian 1, Laplacian 2, moving boundary. Tab opens the catalogue.",
                "Curvature does not use x. Moving boundary alone uses continuous slope m; a_m=(1-m^2)/(1+m^2).",
                "B: GREEDY / SUB / ADD. C: RAW / SELFDUAL / COMPACT. K: Taylor N = 8 / 16 / 32.",
                "At lambda=0 the update is Q. Forced SUB at lambda=1 is identity by continuous pole extension.",
                "GREEDY freezes at lambda=1 only where Q is finite and its SUB branch is chosen.",
                "P / M: nine finite metrics. Candidate is a sampled gradient; lyap/twin are finite separation growth.",
                "Quality / precision choose grid and seed budgets. Steps truncate the sampled orbits.",
                "Square: drag / wheel / right-click readout. Presets 1-4 retain host controls. R: bounds. S: BMP.",
                "Ctrl+S/O: views. H: help. Formula and complete parameters are recorded with exported images.",
                "Real-variable positivity certificates do not certify complex orbits, sampled phase boundaries or RH."};
        }
        if(directQqrhMode()) {
            lines={std::string(qqrhTitle(state.generation))+" / direct iteration",
                state.generation==6 ? "K_k(y)=k*C_H(k*y)-C_H(y); z_next=c+eta*(K_k(b*z+h)-K_k(h))."
                    : state.generation<=2 ? "z_next=c+eta*(F(b*z+h)-F(h)); eta=0 gives the constant map c."
                                    : "z_next=z^2+c-eta*F(b*z+h)/(b*F'(b*z+h)); eta=0 gives z^2+c.",
                "C / B: parameter c portrait, using the fixed seed z0=0. J: Julia at selected c.",
                "Eta is an independent fixed complex coefficient. The pixel is c in the portrait and z0 in Julia.",
                "Right-click the c portrait to select c and open Julia; right-click Julia to trace a finite orbit.",
                state.generation==6 ? "C_H=-d_y[y*H'/H], H=T(-y). Kappa=1 gives exactly c; kappa=2 is dyadic. Angular x is unused."
                    : "Curvature channels omit x. Moving boundary alone uses slope m; scale-ratio curvature uses kappa.",
                "K: Taylor N = 8 / 16 / 32. 1: selected Julia. 2: c portrait. 3: N=8 Julia. 4: N=32 Julia.",
                "P: three palettes. [ / ]: hue. Comma / period: bands. Drag: pan. Wheel: zoom. R: reset.",
                "The parameter portrait samples one seed; its colours do not certify connectedness.",
                "Magnitude |z|>16 is a display cutoff. Numerical failures and finite budget limits stay unresolved.",
                "Finite-tail near-periods are recurrence observations, not certified stable cycles.",
                "S: BMP. Ctrl+S/O: views. Save orbit: finite CSV trace and parameters. HQ: catalogue quality.",
                "Real-variable positivity certificates do not certify complex dynamics or RH. Tab: catalogue. H: help."};
        }
        if(qftFieldMode()) {
            lines={"QFT PHASEFLOW / native finite initial-state fields",
                "F_eta(z,g) = [z + eta*sqrt(1-q)*g - eta*sqrt(q)/sqrt(1-q*q)*conj(g)*z*z]",
                "                 / [1 - eta*conj(g)*z/sqrt(1-q)]",
                "LEFT: g=z-z0. RIGHT: m_next=rho*m+(1-rho)*(z-z0), g=m_next.",
                "Every frame starts at z=pixel, m=pixel-z0; no particles or stored trajectories.",
                "Time OFF: N kicks with eta=epsilon or epsilon*dt; selected nominal or exponential memory.",
                "Time ON: t=k*dt+h; full kicks epsilon*dt plus one final epsilon*h kick.",
                "Time memory: rho^(h/dt), or exp(-h/T). Each timestamp restarts the initial field.",
                "T: time ON/OFF. Space: play/pause. F7: one dt. F8: prerender/cancel/clear.",
                "Playback rate is field units/s; cursor stops at 120s. Static N is independent.",
                "65 fields in thirteen banks of five; latest 497-506: Schur, Lyapunov, optimized Echo, secants and consistency.",
                "Drag/wheel: pan/zoom. Right-click: endpoint text. S/Shift+S: BMP/HQ. Ctrl+S/O: views.",
                "1-4: presets. V/P: field. B: memory. Z: zero epsilon. R: camera. Tab: catalogue."};
        } else lines.insert(lines.begin()+1, "S: BMP   Shift+S: HQ   Shift+O: orbit/stats   Ctrl+S/O: views   Shift+R: reset all");
        int y = b.y + sc(9);
        for (size_t i = 0; i < lines.size() && y + sc(19) < b.y + b.h; i++, y += sc(23))
            text(dc, {b.x + sc(12), y, b.w - sc(24), sc(21)}, lines[i],
                 i == 0 ? RGB(239, 224, 255) : RGB(201, 209, 229));
    }
    void releasePaintBuffer() {
        if(paintDC && paintPrevious)SelectObject(paintDC,paintPrevious);
        if(paintBitmap)DeleteObject(paintBitmap);
        if(paintDC)DeleteDC(paintDC);
        paintDC=nullptr; paintBitmap=nullptr; paintPrevious=nullptr;
        paintWidth=paintHeight=0;
    }
    bool ensurePaintBuffer(HDC target) {
        if(paintDC && paintWidth==width && paintHeight==height)return true;
        releasePaintBuffer();
        if(width<1 || height<1)return false;
        paintDC=CreateCompatibleDC(target);
        paintBitmap=CreateCompatibleBitmap(target,width,height);
        if(!paintDC || !paintBitmap) {releasePaintBuffer();return false;}
        paintPrevious=SelectObject(paintDC,paintBitmap);
        if(!paintPrevious || paintPrevious==HGDI_ERROR) {
            paintPrevious=nullptr;releasePaintBuffer();return false;
        }
        paintWidth=width;paintHeight=height;
        return true;
    }
    void visualSoundObservePaint() {
        if(!visualSoundEnabled)return;
        if(!visualSoundOutput.healthy()) {
            const int failure=visualSoundOutput.failureCode();
            visualSoundOutput.stop();visualSoundEnabled=false;
            visualSoundTracker.reset();visualSoundLastFrame=nullptr;
            notice("Visual sound output failed (waveOut stage "+std::to_string(failure)+"). F10 retries; F6 tests.");
            InvalidateRect(window,nullptr,FALSE);
            return;
        }
        // Preserve a manually requested confirmation sample across UI paints;
        // resumed frame comparison retains the last visual baseline.
        if(Clock::now()<visualSoundSampleUntil)return;
        if(inCatalogue) {
            if(visualSoundLastFrame){
                visualSoundOutput.silence();visualSoundTracker.reset();
                visualSoundLastFrame=nullptr;visualSoundLastRevision=0;
            }
            return;
        }
        // A provisional preview is often stale while the next full frame is
        // computed. Keep the prior signature: otherwise every live QFT frame
        // becomes a new silent baseline and no motion is ever audible.
        if(!currentFrame() || !frame)return;
        if(frame.get()==visualSoundLastFrame && frame->stateRevision==visualSoundLastRevision)return;
        if(!frame->sonicSignature.valid && !frame->pixels.empty())
            frame->sonicSignature=visual_sonification::capture(frame->pixels,frame->w,frame->h);
        visualSoundLastFrame=frame.get();visualSoundLastRevision=frame->stateRevision;
        if(!frame->sonicSignature.valid){
            visualSoundOutput.silence();visualSoundTracker.reset();return;
        }
        const bool hadBaseline=visualSoundTracker.hasBaseline();
        const auto note=visualSoundTracker.advance(frame->sonicSignature,
            visual_sonification::sensitivityGain(visualSoundFx[0]),
            visual_sonification::inputMix(visualSoundInput),
            visual_sonification::dynamicsInput(visualSoundDynamics),
            visual_sonification::spatialInput(visualSoundSpatial),
            visual_sonification::microInput(visualSoundMicro),
            visual_sonification::precisionInput(visualSoundPrecision));
        // Starting an output device also plays a confirmation tone. The
        // first image only establishes the visual baseline; it must not
        // immediately cancel that confirmation with a silent note.
        if(hadBaseline)visualSoundOutput.submit(note);
    }
    void presentPaint(HDC target,HDC dc) {
        // Render the optional FX popover after all underlying controls. It
        // resides in the parent control area, outside the GPU child canvas.
        if(visualSoundFxOpen){
            HGDIOBJ previous=SelectObject(dc,font);
            paintVisualSoundFxPanel(dc);
            SelectObject(dc,previous);
        }
        if(dc!=target)BitBlt(target,0,0,width,height,dc,0,0,SRCCOPY);
        visualSoundObservePaint();
        // A UI paint timestamp, rather than GPU completion alone, includes
        // event coalescing, worker queueing and transfer back to the window.
        if(!inCatalogue && currentFrame() && frame->inputMs<0 && frame->inputAt!=Clock::time_point{}) {
            frame->inputMs=std::chrono::duration<double,std::milli>(Clock::now()-frame->inputAt).count();
            RECT status{0,canvasH,width,canvasH+sc(28)};
            InvalidateRect(window,&status,FALSE);
        }
    }
    bool gpuReadCurrent() {
        if(!audioCacheGpu || !frame || !frame->pixels.empty())return true;
        return audioCacheDisplayed<audioCache.size() &&
            gpuFrameCache.readback(audioCacheDisplayed,frame->pixels);
    }
    bool syncGpuCanvas() {
        if(!audioCacheGpu)return false;
        if(gpuFrameCache.presentationFailed()) {
            audioCacheClear(false);request();notice("GPU presentation unavailable; returned to CPU rendering.");return false;
        }
        const bool visible=audioCache.complete() && !audioCacheBuilding && !inCatalogue &&
            (nseBTenMode() || nseBNextMode() || torusCrossMode() || identity20Mode() || broadMode()) && !help && !dragging && active<0 && audioDrag<0 && !hqBusy &&
            !orbitVisible && !gpuPaintCapture && currentFrame();
        if(!visible && !gpuReadCurrent()) {
            audioCacheClear(false);request();notice("GPU readback unavailable; returned to CPU rendering.");return false;
        }
        const int clip=audioPanel?std::max(0,audioPanelBox().x):width;
        if(visible && clip!=gpuCanvasClip) {gpuFrameCache.setClipWidth(clip);gpuCanvasClip=clip;}
        if(visible!=gpuCanvasVisible) {gpuFrameCache.setVisible(visible);gpuCanvasVisible=visible;}
        return visible;
    }
    // Main-runner amendment: paired finite QFT fields share the established
    // catalogue, camera, input scheduler, export jobs and native controls.
    bool qftCacheMatches() const {
        return qftCache.size()>=2 && !inCatalogue && qftFieldMode() &&
            state.qftTimeEnabled && width==qftCacheWidth && canvasH==qftCacheHeight &&
            qft_prerender::sameScene(state,qftCacheBase);
    }
    void qftStopQueuedPreview() {
        // Cancel before dropping queued work. The worker retains its renderer and
        // D3D context; cancellation never introduces another context owner.
        ++generation;
        audioRenderOutstanding=false;
        deferredPreview=settlePending=previewInFlight=false;
        deferredColourOnly=settleColourOnly=true;
        if(window)KillTimer(window,INTERACTION_TIMER);
        std::lock_guard<std::mutex> lock(mutex);
        pending=false;
    }
    void qftCacheClear(bool redraw=false) {
        if(qftCacheBuilding)qftStopQueuedPreview();
        qftCacheBuilding=false;
        qftPlayWhenReady=false;
        qftCache.clear();qftCacheTimes.clear();
        qftCacheWidth=qftCacheHeight=0;
        qftCacheNext=0;qftCacheDisplayed=std::size_t(-1);
        qftCacheExpectedGeneration=qftCacheExpectedRevision=0;
        qftCacheBackendSet=qftCacheBackendGpu=qftCacheForceCpu=false;
        // The currently displayed shared frame remains alive after clear().
        if(redraw && window){refresh();request();}
    }
    bool qftCacheDisplay(double targetTime,bool exact) {
        if(!qftCache.complete() || !qftCacheMatches() || hqBusy ||
           qftCacheTimes.size()!=qftCache.size())return false;
        const auto index=qft_prerender::nearestIndex(qftCacheTimes,targetTime);
        auto next=qftCache.getShared(index);
        State wanted=state;
        if(!exact)wanted.qftTime=qftCacheTimes[index];
        else wanted.qftTime=targetTime;
        if(!next || !qft_prerender::exactFrame(*next,wanted,width,canvasH))return false;
        // The continuous cursor and the displayed sample are distinct. Do not
        // relabel stored pixels or restore the snapshot's obsolete playback rate.
        state.qftTime=targetTime;
        if(frame==next && qftCacheDisplayed==index && currentFrame() &&
           !audioRenderOutstanding && !previewInFlight && !deferredPreview && !settlePending) {
            InvalidateRect(window,nullptr,FALSE);return true;
        }
        qftStopQueuedPreview();
        next->generation=generation.load();next->stateRevision=++stateRevision;
        next->inputAt=Clock::now();next->inputMs=-1;
        latestInputAt=next->inputAt;
        backend=next->backend;frame=std::move(next);qftCacheDisplayed=index;
        fullOrbitState.reset();fullOrbitWidth=fullOrbitHeight=0;
        InvalidateRect(window,nullptr,FALSE);
        return true;
    }
    void qftCacheSchedule() {
        if(!qftCacheBuilding)return;
        if(!qftCacheMatches() || qftCacheNext>=qftCacheTimes.size() || hqBusy) {
            qftCacheClear(true);notice("QFT prerender cancelled: scene changed.");return;
        }
        Job j;
        j.renderMode=renderMode;
        j.generation=++generation;j.stateRevision=stateRevision;
        j.w=qftCacheWidth;j.h=qftCacheHeight;
        j.state=qftCacheBase;j.state.qftTime=qftCacheTimes[qftCacheNext];
        j.singlePass=true;j.qftTimePreview=false;j.forceCpu=qftCacheForceCpu;
        j.inputAt=Clock::now();
        qftCacheExpectedGeneration=j.generation;qftCacheExpectedRevision=j.stateRevision;
        audioRenderOutstanding=true;
        {std::lock_guard<std::mutex> lock(mutex);current=std::move(j);pending=true;}
        cv.notify_one();
        InvalidateRect(window,nullptr,FALSE);
    }
    bool qftCacheBegin(bool forceCpu) {
        qftCacheClear();qftStopQueuedPreview();
        try {
            if(!qftCache.plan(width,canvasH)) {
                notice("QFT prerender needs room for two full frames within 256 MiB.");
                return false;
            }
            qftCacheTimes=qft_prerender::sampleTimes(qftmain::timeHorizon(state),qftCache.size());
            qftCacheBase=state;qftCacheWidth=width;qftCacheHeight=canvasH;
            qftCacheForceCpu=forceCpu;qftCacheBuilding=true;
            ++stateRevision;
            qftCacheSchedule();
            return qftCacheBuilding;
        } catch(const std::exception& e) {
            qftCacheClear();notice(std::string("QFT prerender unavailable: ")+e.what());
            return false;
        }
    }
    void qftCacheStartStop() {
        if(qftCacheBuilding || qftCache.size()) {
            qftPause(false);qftCacheClear(true);notice("QFT prerender cache cleared.");return;
        }
        if(!qftFieldMode() || inCatalogue || width<2 || canvasH<1)return;
        if(hqBusy || dragging || active>=0) {
            notice("Finish the current interaction or export before QFT prerender.");return;
        }
        qftPause(false);
        // Prerender prepares a complete replay. Its first subsequent Play must
        // start at the first cached frame, including after a previous run ended.
        state.qftTimeEnabled=true;state.qftTime=0.;state.preset=-1;
        orbitVisible=false;help=false;refresh();
        if(!qftCacheBegin(options.cpu)){request();return;}
        notice("QFT prerender: 0 / "+std::to_string(qftCache.size())+" full frames. Press Play now or when ready; F8 cancels.");
    }
    void qftCacheAccept(std::unique_ptr<Frame> result) {
        if(!qftCacheBuilding || !result || result->generation!=qftCacheExpectedGeneration)return;
        try {
            State wanted=qftCacheBase;
            if(qftCacheNext>=qftCacheTimes.size())throw std::runtime_error("invalid frame index");
            wanted.qftTime=qftCacheTimes[qftCacheNext];
            if(result->generation!=generation.load() || result->stateRevision!=qftCacheExpectedRevision ||
               !qftCacheMatches() || !qft_prerender::exactFrame(*result,wanted,qftCacheWidth,qftCacheHeight))
                throw std::runtime_error("stale or mismatched frame");
            const bool gpu=qft_prerender::isGpuBackend(result->backend);
            if(qftCacheBackendSet && gpu!=qftCacheBackendGpu) {
                // An admitted GPU can fail later. Restart once on the established
                // CPU renderer so a single sequence never mixes FP32 and double.
                if(qftCacheBackendGpu && !gpu && !qftCacheForceCpu) {
                    const bool queuedPlay=qftPlayWhenReady;
                    if(qftCacheBegin(true)) {
                        qftPlayWhenReady=queuedPlay;
                        notice("QFT GPU fallback: rebuilding the complete sequence on CPU."+
                            std::string(queuedPlay?" Playback remains queued.":""));
                    }
                    else request();
                    return;
                }
                throw std::runtime_error("numerical backend changed");
            }
            qftCacheBackendSet=true;qftCacheBackendGpu=gpu;
            if(!gpu)qftCacheForceCpu=true;
            if(!qftCache.put(qftCacheNext,std::move(result),qftCacheExpectedGeneration,qftCacheExpectedRevision))
                throw std::runtime_error("frame storage or memory limit");
            ++qftCacheNext;
            if(qftCacheNext==qftCache.size()) {
                const bool queuedPlay=qftPlayWhenReady;
                qftPlayWhenReady=false;
                qftCacheBuilding=false;audioRenderOutstanding=false;
                qftCacheExpectedGeneration=qftCacheExpectedRevision=0;
                // Preserve a paused off-grid cursor: only its exact frame can be
                // current. The complete sequence remains available for playback.
                if(!qftCacheDisplay(state.qftTime,true)){refresh();request();}
                if(queuedPlay) {
                    // Start the playback clock only after the sequence is ready;
                    // preparation time must never consume the playback interval.
                    qftTimeCommand(1);
                    if(qftPlaying)notice("Playing prerendered QFT frames.");
                } else notice("QFT cache ready: "+std::to_string(qftCache.size())+
                    " full frames / "+(qftCacheBackendGpu?"GPU":"CPU")+". Play uses this cache; F8 clears.");
            } else {
                qftCacheSchedule();
                if(qftCacheBuilding)notice("QFT prerender: "+std::to_string(qftCacheNext)+" / "+
                    std::to_string(qftCache.size())+" full frames."+
                    (qftPlayWhenReady?" Playback queued; Space cancels queued play.":" Press Play to queue playback; F8 cancels."));
            }
        } catch(const std::exception& e) {
            qftCacheClear(true);notice(std::string("QFT prerender cancelled: ")+e.what());
        }
    }
    double qftClockTime() const {
        const double elapsed=qftPlaying?std::max(0.,std::chrono::duration<double>(Clock::now()-qftPlayAnchorWall).count()):0.;
        return std::clamp(qftPlaying?qftPlayAnchorTime+elapsed*state.qftTimeRate:state.qftTime,0.,qftmain::timeHorizon(state));
    }
    void qftPause(bool renderFinal=true) {
        if(!qftPlaying)return;
        state.qftTime=qftClockTime();qftPlaying=false;
        if(window)KillTimer(window,QFT_TIME_TIMER);
        if(renderFinal){refresh();request();}
        if(window)InvalidateRect(window,nullptr,FALSE);
    }
    void qftTimeTick() {
        if(!qftPlaying)return;
        if(!qftFieldMode()||inCatalogue||!state.qftTimeEnabled){qftPause(false);return;}
        if(qftCache.size() && !qftCacheMatches())qftCacheClear();
        if(qftCache.complete() && !dragging && active<0 && !hqBusy && !help) {
            const double next=qftClockTime();
            if(next>=qftmain::timeHorizon(state)) {
                qftPlaying=false;KillTimer(window,QFT_TIME_TIMER);
            }
            if(qftCacheDisplay(next,false))return;
        }
        // The wall clock advances independently. Publish only after the owner
        // worker completes the preceding snapshot; never cancel it each tick.
        if(audioRenderOutstanding||previewInFlight||deferredPreview||settlePending||
           dragging||active>=0||hqBusy||help)return;
        const double next=qftClockTime();
        if(next==state.qftTime)return;
        state.qftTime=next;
        if(next>=qftmain::timeHorizon(state)){
            qftPlaying=false;KillTimer(window,QFT_TIME_TIMER);
        }
        refresh();request();
    }
    void qftTimeCommand(int index) {
        if(hqBusy){notice("Time controls are paused during image export.");return;}
        if(index==1 && qftCacheBuilding && qftCacheMatches()) {
            // Play during preparation records intent only. In particular it
            // must not invalidate the in-flight Job or start the time clock.
            qftPlayWhenReady=!qftPlayWhenReady;
            notice(qftPlayWhenReady?"Playback queued: the prepared sequence will play when ready.":
                "Queued playback cancelled. Prerender continues.");
            InvalidateRect(window,nullptr,FALSE);return;
        }
        if(qftCacheBuilding)qftCacheClear();
        if(index==1&&qftPlaying){qftPause();return;}
        qftPause(false);
        if(index==0){state.qftTimeEnabled=!state.qftTimeEnabled;state.qftTime=0;}
        else if(index==1){
            if(!state.qftTimeEnabled){state.qftTimeEnabled=true;state.qftTime=0;}
            state.qftTime=qft_prerender::playbackStartTime(state.qftTime,qftmain::timeHorizon(state));
            help=false;
            qftPlayAnchorTime=state.qftTime;qftPlayAnchorWall=Clock::now();qftPlaying=true;
            if(!SetTimer(window,QFT_TIME_TIMER,33,nullptr)){
                qftPlaying=false;notice("Cannot start the field playback timer.");return;
            }
        }else if(index==2){
            if(!state.qftTimeEnabled){state.qftTimeEnabled=true;state.qftTime=0;}
            state.qftTime=std::min(qftmain::timeHorizon(state),state.qftTime+state.seed.imag());
        }else if(index==3)state.qftTime=0;
        qftmain::clampTime(state);state.preset=-1;refresh();request();
    }
    Box qftAuxButton(int i) const {
        const int m=sc(12),g=sc(10),w=(width-2*m-2*g)/3;
        const int start=m+w+g,total=2*w+g,gap=sc(6),bw=(total-4*gap)/5;
        return {start+i*(bw+gap),cy(284),bw,sc(30)};
    }
    void qftChangeView(int generation) {
        generation=qftmain::uiClampGeneration(generation);
        if(state.generation==generation)return;
        if(activeEntry>=0&&activeEntry<int(entryStates.size()))entryStates[activeEntry]=state;
        state.generation=generation;state.preset=-1;state.plane=0;
        orbitVisible=false;identifyState();refresh();request();
        SetWindowTextW(window,wide("FRAKTALFAKTUR / QFT phaseflow / "+std::string(qftUiTitle(generation))).c_str());
    }
    void qftPreset(int index) {
        qftPause(false);
        qftmain::preset(state,index);orbitVisible=false;help=false;refresh();request();
    }
    void qftModeButton(int index) {
        if(index==5){qftControlPage=(qftControlPage+1)%5;active=-1;InvalidateRect(window,nullptr,FALSE);return;}
        if(index<2&&state.qftTimeEnabled){notice("Time mode uses eta=epsilon*h; static kick mode applies with Time OFF.");return;}
        qftPause(false);
        if(index==0){state.method=0;state.orbitMode=0;}
        else if(index==1)state.method=1;
        else if(index==2)state.orbitMode=0;
        else if(index==3){if(!state.qftTimeEnabled)state.method=1;state.orbitMode=1;}
        else if(index==4)state.alpha.real(0);
        else{help=!help;refresh();request();return;}
        state.preset=-1;orbitVisible=false;refresh();request();
    }
    void paintQftControls(HDC dc) {
        const std::string quality=currentFrame()?(frame->stride==1?"FULL RES":std::to_string(frame->stride)+"x PREVIEW"):"REFINING";
        text(dc,{sc(12),cy(3),std::max(sc(50),visualSoundSampleBox().x-sc(24)),sc(23)},
             "QFT / "+std::string(qftUiTitle(state.generation))+" / paired initial-state fields",RGB(237,222,255));
        paintRenderMode(dc);
        paintVisualSound(dc);
        button(dc,{width-sc(165),cy(4),sc(153),sc(23)},"Renderers [Tab]");
        text(dc,{sc(12),cy(28),std::max(sc(60),visualSoundFxButtonBox().x-sc(22)),sc(17)},quality+
            (frame&&frame->state.family==26?(frame->state.qftTimeEnabled?" / SHOWN t="+num(frame->state.qftTime,6):" / SHOWN STATIC"):std::string{})+
            " / "+(frame?frame->backend:std::string("preparing native backend"))+
            (frame?" / "+num(frame->ms,2)+" ms":std::string{}),RGB(165,184,209));
        static const char* presets[]={"1  Zero kick","2  Adaptive / echo","3  Long memory","4  Shifted anchor"};
        for(int i=0;i<4;i++)button(dc,row(i,4,49),presets[i],state.preset==i);
        const char* parameterPage=qftControlPage==0?"Kick params":qftControlPage==1?"Operator params":qftControlPage==2?"Domain params":qftControlPage==3?"Visual params":"Dynamics params";
        const char* modes[]={"eta = epsilon","eta = eps*dt","Memory: rho","Memory: exp(-dt/T)","Zero epsilon",
            parameterPage,"Formula / Help"};
        const bool memoryTime=(state.qftTimeEnabled||state.method)&&state.orbitMode;
        for(int i=0;i<7;i++)button(dc,row(i,7,81),modes[i],i==0?!state.qftTimeEnabled&&state.method==0:i==1?!state.qftTimeEnabled&&state.method==1:i==2?!memoryTime:i==3?memoryTime:i==5?qftControlPage!=0:i==6&&help,i>=2||!state.qftTimeEnabled);
        const int qftViewBase=qftmain::uiBankBase(state.generation);
        for(int i=0;i<qftmain::UiBankSize;i++) {
            const int generation=qftViewBase+i+1;
            button(dc,row(i,qftmain::UiBankSize,113),qftUiTitle(generation),
                state.generation==generation,generation<=qftmain::FieldCount);
        }
        for(const auto&s:sliders())slider(dc,s);
        if(qftControlPage==1)
            text(dc,{sc(12),cy(239),width-sc(24),sc(20)},"Finite-kick shaping: neutral values recover the historical quotient; non-neutral values use CPU double.",RGB(154,171,198));
        else if(qftControlPage==2)
            text(dc,{sc(12),cy(239),width-sc(24),sc(20)},"Operator channels: constant source, cubic z^3, and conjugate coupling; zero gains recover the historical quotient.",RGB(154,171,198));
        else if(qftControlPage==3)
            text(dc,{sc(12),cy(239),width-sc(24),sc(20)},"Initial-domain shaping: neutral values preserve coordinates; non-neutral values use CPU double.",RGB(154,171,198));
        else if(qftControlPage==4)
            text(dc,{sc(12),cy(239),width-sc(24),sc(20)},"Visual grading only: finite QFT dynamics and prerender timestamps remain unchanged.",RGB(154,171,198));
        const char* outputs[]={"Reset camera","Save BMP","HQ export","Save view","Load view"};
        for(int i=0;i<5;i++)button(dc,qftAuxButton(i),outputs[i]);
        const std::string timeButtons[]={state.qftTimeEnabled?"Time ON [T]":"Time OFF [T]",qftPlayWhenReady?"Cancel play [Space]":qftPlaying?"Pause [Space]":"Play [Space]","Step +dt [F7]","Reset t=0",
            qftCacheBuilding?"Cancel prerender [F8]":qftCache.complete()?"Clear cache [F8]":"Prerender [F8]"};
        for(int i=0;i<5;i++)button(dc,row(i,5,326),timeButtons[i],
            i==0?state.qftTimeEnabled:i==1?(qftPlaying||qftPlayWhenReady):i==4&&qftCache.size(),!hqBusy);
        const auto&v=state.cameras[0];
        const double eta=state.alpha.real()*((state.qftTimeEnabled||state.method)?state.seed.imag():1.0);
        const double rho=memoryTime?std::exp(-state.seed.imag()/state.spectralWeight):state.seed.real();
        text(dc,{sc(12),cy(455),width-sc(24),sc(20)},"Span "+num(v.span,6)+" / full-step eta="+num(eta,6)+
            " / rho="+num(rho,6)+" / time max=120s / "+(qftPlaying?"PLAYING":qftPlayWhenReady?"WAITING TO PLAY":state.qftTimeEnabled?"PAUSED":"STATIC")+
            (qftCacheBuilding?" / BUILD "+std::to_string(qftCacheNext)+"/"+std::to_string(qftCache.size()):
             qftCache.complete()?" / CACHED "+std::to_string(qftCache.size())+" FRAMES":std::string{}),RGB(172,183,205));
        text(dc,{sc(12),cy(478),width-sc(24),sc(19)},message,RGB(228,205,150));
        auto old=SelectObject(dc,smallFont);
        text(dc,{sc(12),cy(498),width-sc(24),sc(17)},"Space: play/pause / F8: prerender / T: time / F7: step / G: parameter page / V: field / drag: pan / wheel: zoom / S: BMP / Ctrl+S,O: views",RGB(127,136,160));
        SelectObject(dc,old);
    }
    void qftClick(int x,int y) {
        if(Box{width-sc(165),cy(4),sc(153),sc(23)}.has(x,y)){showCatalogue();return;}
        if(y<canvasH){
            if(help){help=false;InvalidateRect(window,nullptr,FALSE);return;}
            dragging=true;dragX=x;dragY=y;dragCamera=state.cameras[0];SetCapture(window);return;
        }
        for(int i=0;i<4;i++)if(row(i,4,49).has(x,y)){qftPreset(i);return;}
        for(int i=0;i<7;i++)if(row(i,7,81).has(x,y)){qftModeButton(i);return;}
        for(int i=0;i<qftmain::UiBankSize;i++)if(row(i,qftmain::UiBankSize,113).has(x,y)){
            qftChangeView(qftmain::uiGenerationForSlot(state.generation,i));return;
        }
        for(int i=0;i<5;i++)if(row(i,5,326).has(x,y)){
            if(i==4)qftCacheStartStop();else qftTimeCommand(i);return;
        }
        for(int i=0;i<5;i++)if(qftAuxButton(i).has(x,y)){
            if(i==0)resetCamera();else if(i==1)saveBmp();else if(i==2)saveHQ();else viewDialog(i==3);return;
        }
        for(const auto&s:sliders())if(s.box.has(x,y)&&enabled(s.id)){active=s.id;SetCapture(window);moveSlider(x);return;}
    }
    void qftKey(WPARAM k,bool ctrl) {
        if(k==VK_TAB){showCatalogue();return;}
        if(k=='T'){qftTimeCommand(0);return;}
        if(k==VK_SPACE){qftTimeCommand(1);return;}
        if(k==VK_F7){qftTimeCommand(2);return;}
        if(k==VK_F8){qftCacheStartStop();return;}
        if(k>='1'&&k<='4'){qftPreset(int(k-'1'));return;}
        if(k=='V'||k=='P'){qftChangeView(qftmain::uiNextGeneration(state.generation));return;}
        if(k=='M'){qftModeButton(state.method?0:1);return;}
        if(k=='G'){qftModeButton(5);return;}
        if(k=='B'){qftModeButton((state.qftTimeEnabled||state.method)&&state.orbitMode?2:3);return;}
        if(k=='Z'){qftModeButton(4);return;}
        if(k=='H'){qftPause();help=!help;InvalidateRect(window,nullptr,FALSE);return;}
        if(k=='R'){if(GetKeyState(VK_SHIFT)<0)qftPreset(1);else resetCamera();return;}
        if(k=='S'){if(ctrl)viewDialog(true);else if(GetKeyState(VK_SHIFT)<0)saveHQ();else saveBmp();return;}
        if(k=='O'){if(ctrl)viewDialog(false);return;}
        if(k==VK_F11){toggleFullscreen();return;}
        if(k==VK_ESCAPE){if(hqBusy){++exportGeneration;notice("Cancelling HQ...");}else if(qftCacheBuilding){qftCacheClear(true);notice("QFT prerender cancelled.");}else if(help){help=false;InvalidateRect(window,nullptr,FALSE);}else if(full)toggleFullscreen();else showCatalogue();return;}
        if(k==VK_HOME){resetCamera();return;}
        if(k==VK_ADD||k==VK_OEM_PLUS){zoom(width/4,canvasH/2,.8);return;}
        if(k==VK_SUBTRACT||k==VK_OEM_MINUS){zoom(width/4,canvasH/2,1.25);return;}
        auto&v=state.cameras[0];
        if(k==VK_LEFT)v.x-=v.span*.08;else if(k==VK_RIGHT)v.x+=v.span*.08;
        else if(k==VK_UP)v.y+=v.span*.08;else if(k==VK_DOWN)v.y-=v.span*.08;else return;
        request();
    }
    void paint(HDC target) {
        const bool gpuVisible=syncGpuCanvas();
        HDC dc=ensurePaintBuffer(target)?paintDC:target;
        auto oldFont = SelectObject(dc, font);
        fill(dc, {0, 0, width, height}, RGB(6, 7, 13));
        if (inCatalogue) {
            paintCatalogue(dc);
            SelectObject(dc, oldFont);
            presentPaint(target,dc);
            return;
        }
        if (gpuVisible) {
            // The child swapchain presents the resident image. The parent
            // still paints status, controls and the clipped audio panel.
        } else if (frame && !frame->pixels.empty()) {
            BITMAPINFO bi{};
            bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bi.bmiHeader.biWidth = frame->w;
            bi.bmiHeader.biHeight = -frame->h;
            bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 32;
            bi.bmiHeader.biCompression = BI_RGB;
            SetStretchBltMode(dc, COLORONCOLOR);
            StretchDIBits(dc, 0, 0, width, canvasH, 0, 0, frame->w, frame->h, frame->pixels.data(), &bi,
                          DIB_RGB_COLORS, SRCCOPY);
        } else
            text(dc, {0, canvasH / 2 - sc(15), width, sc(30)}, "FRAKTALFAKTUR / preparing the first frame",
                 RGB(211, 192, 247), DT_CENTER);
        if(qftFieldMode()) {
            const int half=width/2;
            fill(dc,{0,0,width,sc(25)},RGB(8,12,21));
            text(dc,{sc(10),0,half-sc(20),sc(25)},"ADAPTIVE / g = z - z0",RGB(139,220,224),DT_CENTER);
            text(dc,{half+sc(10),0,width-half-sc(20),sc(25)},"ECHO / g = updated memory",RGB(226,170,226),DT_CENTER);
        }
        // A previous preview may remain visible while input is coalesced.
        // Suppress current-state overlays until their image is also current.
        if (currentFrame()) {
        if (jetExtraMode() && state.generation==151 && state.plane==1) {
            // Exact critical lines of T(x,y)=(y,x*x*(y-2)+2).
            const Camera cam=state.cameras[1];
            const double px=width*(.5-cam.x/cam.span);
            const double py=canvasH*.5-(2.-cam.y)*width/cam.span;
            if(std::isfinite(px) && px>=0 && px<width)
                line(dc,int(px),0,int(px),canvasH,RGB(255,221,138));
            if(std::isfinite(py) && py>=0 && py<canvasH)
                line(dc,0,int(py),width,int(py),RGB(255,221,138));
            marker(dc,{0,0,width,canvasH},cam,C(2,2),RGB(255,120,120));
        }
        if ((state.family == 7 || state.family == 10) && state.plane == 0) {
            const auto &v = state.cameras[0];
            int carrierX = int(std::lround(width * (.5 - v.x / v.span)));
            if (carrierX >= 0 && carrierX < width) {
                line(dc, carrierX, 0, carrierX, canvasH, RGB(214, 191, 92));
                text(dc, {std::min(carrierX + sc(7), width - sc(300)), sc(8), sc(292), sc(19)},
                     "GRH carrier  Re(s)=1/2  <->  Re(w)=0", RGB(232, 212, 126));
            }
        }
        if (state.family == 9) {
            int pw = width / 3;
            line(dc, pw, 0, pw, canvasH, RGB(215, 205, 231), 2);
            line(dc, 2 * pw, 0, 2 * pw, canvasH, RGB(215, 205, 231), 2);
            fill(dc, {0, 0, width, sc(29)}, RGB(8, 9, 15));
            text(dc, {sc(8), sc(5), pw - sc(16), sc(20)}, "Theta_chi(z+)  phase", RGB(237, 225, 255), DT_CENTER);
            text(dc, {pw + sc(8), sc(5), pw - sc(16), sc(20)}, "R_chi(z+) = Theta'/Theta", RGB(237, 225, 255), DT_CENTER);
            text(dc, {2 * pw + sc(8), sc(5), width - 2 * pw - sc(16), sc(20)}, "literal C_chi(a,r)", RGB(237, 225, 255), DT_CENTER);
        }
        if (state.family == 11 && state.plane == 0 && state.method == 1 &&
            state.spectralD > 0 && (spectralGen2() || std::norm(state.alpha) > 0)) {
            if (spectralGen2()) {
                for (double a : {-1.0, .35, 1.0})
                    marker(dc, {0,0,width,canvasH}, state.cameras[0], C(a*state.spectralD,0), RGB(243,208,119));
            } else {
                marker(dc, {0,0,width,canvasH}, state.cameras[0], C(0,state.spectralD), RGB(243,208,119));
                marker(dc, {0,0,width,canvasH}, state.cameras[0], C(0,-state.spectralD), RGB(243,208,119));
            }
        }
        if (quantumMode()) {
            fill(dc,{0,0,width,sc(26)},RGB(8,9,17));
            text(dc,{sc(12),sc(3),width-sc(24),sc(20)},
                state.plane==0 ? "CONDITIONED HISTORIES / Bloch sphere" :
                state.plane==1 ? "EQUAL-AREA ATLAS / longitude versus Bloch height" :
                "HISTORIES + ENSEMBLE / structure retained by individual measurements",RGB(222,227,246));
        }
        if (sphereMode()) {
            fill(dc,{0,0,width,sc(26)},RGB(8,9,17));
            if (state.plane==2) {
                text(dc,{sc(12),sc(3),width/2-sc(24),sc(20)},"FRONT HEMISPHERE",RGB(222,227,246));
                text(dc,{width/2+sc(12),sc(3),width/2-sc(24),sc(20)},"BACK HEMISPHERE",RGB(222,227,246));
            } else text(dc,{sc(12),sc(3),width-sc(24),sc(20)},
                state.plane==0 ? "SPHERICAL FRACTALS / sampled limit geometry" :
                                "EQUAL-AREA ATLAS / longitude versus sphere height",RGB(222,227,246));
        }
        if (spinMode() && !spinAtlas()) {
            fill(dc,{0,0,width,sc(26)},RGB(8,9,17));
            const bool dual=state.generation!=3 && state.plane==2;
            if (dual) {
                text(dc,{sc(12),sc(3),width/2-sc(24),sc(20)},"SPIN DYNAMICS / FRONT",RGB(222,227,246));
                text(dc,{width/2+sc(12),sc(3),width/2-sc(24),sc(20)},"BACK HEMISPHERE",RGB(222,227,246));
            } else text(dc,{sc(12),sc(3),width-sc(24),sc(20)},
                (state.generation==3 ? state.plane==1 : state.plane==0)
                    ? "DISSIPATIVE SPIN / retained deterministic trajectories"
                    : "SPIN EQUAL-AREA ATLAS / longitude versus height",RGB(222,227,246));
        }
        if(cubicMode()) {
            if(state.plane==0) marker(dc,{0,0,width,canvasH},state.cameras[0],state.c,RGB(255,221,138));
            else if(diagnostic.cubicModel && diagnostic.cubicModel->validModel) {
                marker(dc,{0,0,width,canvasH},state.cameras[1],C(diagnostic.cubicModel->critical,0),RGB(255,221,138));
                marker(dc,{0,0,width,canvasH},state.cameras[1],C(-diagnostic.cubicModel->critical,0),RGB(171,151,247));
            }
        }
        if(feffAMode() && (state.generation==128 || state.generation==141)) {
            const double y=1./std::sqrt(6.);
            marker(dc,{0,0,width,canvasH},state.cameras[1],C(0,y),RGB(255,221,138));
            marker(dc,{0,0,width,canvasH},state.cameras[1],C(0,-y),RGB(255,221,138));
        }
        if(feffAMode() && state.generation==129)
            marker(dc,{0,0,width,canvasH},state.cameras[1],C(-1./6.,0),RGB(255,221,138));
        if(quotientMode()) {
            if(state.plane==0) marker(dc,{0,0,width,canvasH},state.cameras[0],state.c,RGB(255,221,138));
            else if(diagnostic.quotientModel && diagnostic.quotientModel->validModel) {
                marker(dc,{0,0,width,canvasH},state.cameras[1],C(0,1),RGB(255,221,138));
                marker(dc,{0,0,width,canvasH},state.cameras[1],C(0,-1),RGB(171,151,247));
                marker(dc,{0,0,width,canvasH},state.cameras[1],C(0,0),RGB(255,120,120));
            }
        }
        if(tripleMode()) {
            if(state.plane==0)marker(dc,{0,0,width,canvasH},state.cameras[0],state.c,RGB(255,221,138));
            else if(diagnostic.tripleModel&&diagnostic.tripleModel->validModel) {
                const auto starts=diagnostic.tripleModel->criticalPoints(state.c);
                const COLORREF colours[]={RGB(255,221,138),RGB(171,151,247),RGB(114,218,218)};
                for(size_t k=0;k<starts.size();++k)marker(dc,{0,0,width,canvasH},state.cameras[1],starts[k],colours[k]);
                if(state.generation==3)marker(dc,{0,0,width,canvasH},state.cameras[1],C{},RGB(255,120,120));
            }
        }
        if(directQqrhMode() && state.plane==0)
            marker(dc,{0,0,width,canvasH},state.cameras[0],state.c,RGB(255,221,138));
        if(masterMode()) {
            if(state.plane==0)
                marker(dc,{0,0,width,canvasH},state.cameras[0],state.c,RGB(255,221,138));
            else if(state.plane==2) {
                const auto &cam=state.cameras[2];
                const double axisX=width*(.5-cam.x/cam.span);
                const double axisY=canvasH*.5+cam.y*width/cam.span;
                if(std::isfinite(axisX) && axisX>=0 && axisX<width)
                    line(dc,int(axisX),0,int(axisX),canvasH,RGB(86,91,116));
                if(std::isfinite(axisY) && axisY>=0 && axisY<canvasH)
                    line(dc,0,int(axisY),width,int(axisY),RGB(86,91,116));
                text(dc,{sc(12),sc(6),sc(260),sc(20)},"Im lambda / fixed seed z0=0",RGB(216,218,235));
                text(dc,{width-sc(130),canvasH-sc(27),sc(118),sc(20)},"Re lambda",RGB(216,218,235),DT_RIGHT);
                marker(dc,{0,0,width,canvasH},cam,state.alpha,RGB(255,221,138));
                marker(dc,{0,0,width,canvasH},cam,C(1,0),RGB(174,163,252));
                const double refX=width*(.5+(1-cam.x)/cam.span);
                if(std::isfinite(refX) && std::isfinite(axisY) && refX>=7 && refX<width-7 && axisY>=7 && axisY<canvasH-7)
                    text(dc,{std::clamp(int(refX)+sc(9),sc(8),std::max(sc(8),width-sc(245))),
                             std::clamp(int(axisY)-sc(26),sc(5),std::max(sc(5),canvasH-sc(25))),sc(235),sc(20)},
                         "lambda=1 / reference only",RGB(197,187,255));
            }
        }
        drawLegacyLambdaGuides(dc);
        drawOrbit(dc);
        hilbertInspector(dc);
        }
        helpOverlay(dc);
        fill(dc, {0, canvasH, width, height - canvasH}, RGB(16, 17, 25));
        line(dc, 0, canvasH, width, canvasH, RGB(98, 78, 125));
        if(qftFieldMode()) {paintQftControls(dc);SelectObject(dc,oldFont);presentPaint(target,dc);return;}
        std::string plane = state.family == 9 ? "shared (log2 a, logit r)" : state.plane == 0   ? "z-start"
                            : state.plane == 1 ? (state.family == 1   ? "a plane"
                                                  : state.family == 4 ? "feedback plane"
                                                  : state.family == 3 ? "q embedding plane"
                                                  : state.family >= 2 ? "target plane"
                                                                      : "c plane")
                                               : (state.family == 1   ? "b plane"
                                                  : state.family >= 2 ? "relaxation plane"
                                                                      : "alpha plane");
        if(cubicMode()) plane=state.plane==0 ? "critical-orbit parameter atlas" : "selected cubic Julia plane";
        if(tripleMode()) plane=state.plane==0 ? "all-critical parameter atlas" : state.generation==2 ? "return-map Julia plane" : "selected Julia / infinity basin";
        if(quotientMode()) plane=state.plane==0 ? "critical escape parameter atlas" : "rational Julia / infinity basin";
        if(masterMode()) plane=state.plane==0 ? "c portrait / fixed seed z0=0" : state.plane==2 ?
            "complex lambda / fixed seed z0=0" : "selected Julia / finite orbit diagnostics";
        if(legacyLambdaMode())plane="original BKQR lambda plane / square domain";
        if(connectedLambdaMode())plane="BKQR outer lambda / RH host / square domain";
        if(connectedQqrhLambdaMode())plane="BKQR outer lambda / QQRH host / square domain";
        if(directQqrhMode())plane=state.plane==0 ? "c portrait / fixed seed z0=0 / fixed eta" : "selected Julia / direct QQRH";
        if(extraMode()) {
            const int driver=state.generation+17;
            plane=eightyMode() && state.generation==98 ? "parameter p plane / seed z0=selected c" :
                sixtyMode() && state.generation==71 ? "parameter w plane / seed z0=0" :
                sixtyMode() && state.generation==85 ? "spectral parameter E plane" :
                fortyMode() && state.generation==51 ? "parameter w plane / seed z0=0" :
                fortyMode() && state.generation==65 ? "spectral parameter E plane" :
                twentyMode() && state.generation==34 ? "parameter w plane / one critical orbit" :
                twentyMode() && (state.generation==41 || state.generation==44) ? "spectral parameter E plane" :
                frk_extra::is_field_driver(driver) ? "complex z plane / direct Hilbert geometry" :
                frk_extra::seed_at_pixel(driver) ? "complex starting-z plane" :
                state.plane==0 ? "parameter c plane / seed z0=0" : "Julia z plane / selected c";
            if(state.generation==153)plane=state.plane==0 ? "complex tau plane / one critical orbit" : "gradient initial-state plane / real tau";
            if(state.generation==157)plane="complex c parameter plane / fixed seed z0=0";
            if(state.generation==161)plane="complex z slice / adjustable initial w";
            if(nseBTenMode() && state.plane==0)plane=state.generation>=237 ? "complex c plane / seed 0.6+0.2i" : "complex c plane / seed 0";
            if(nseBNextMode()) {
                const int i=state.generation-239;
                plane=i==9 ? "torus initial (x,y) / finite tangent-growth field" : i==3 ? "complex initial z / real Cayley coupling" :
                    state.plane==1 ? "complex starting-z plane / selected c" :
                    (i==6 || i==7) ? "complex c plane / seed 1" : i==4 ? "complex c plane / seed 0.13+0.31i" : "complex c plane / seed 0";
            }
            if(torusCrossMode())plane="torus initial (x,y) / finite directional tangent growth";
            if(identity20Mode())plane=state.generation<269 ? "torus initial (x,y) / finite orbit diagnostic" : "torus initial (x,y) / finite directional tangent growth";
            if(broadMode())plane=state.generation==296 ? "complex lambda plane / selected c / fixed seed" : state.plane==0 ? "complex c parameter plane / designated seed" : "complex starting-z plane / selected c";
            if((cf2Mode() || cf3Mode()) && !frk_extra::broad_spec(state.generation-279).uses_c)plane="complex starting-z plane / c unused";
            if(aDaggerFiveMode())plane=state.plane==0 ? "complex gamma parameter plane / seed 0.37+0.19i" : "complex starting-z plane / selected gamma";
            if(state.generation==162)plane=state.plane==0 ? "complex c parameter plane / critical orbit +c" : "Julia initial-state plane / selected c";
            if((borelTenMode() || a48Mode()) && !frk_extra::seed_at_pixel(driver))plane=state.plane==0 ? "complex c parameter plane / designated seed" : "complex initial-state plane / selected c";
            if(a48Mode() && frk_extra::a48_dual(driver-190) && !frk_extra::a48_uses_c(driver-190))
                plane=state.plane==0 ? "complex model parameter / designated seed" : "complex initial-state plane / real model parameter";
            if(gaugeMode()) {
                const int mode=state.generation-221;
                plane=mode<=2 ? "finite optical phase coordinates x,y" :
                      mode<=5 ? "normalized finite frequency coordinates" :
                      mode==6 ? "interval-product coordinates" : "polar interval-product coordinates";
            }
        }
        if(projectMode() || riemannMode()) plane="complex initial-state plane";
        if (state.family == 11)
            plane = state.plane == 0 ? "x-start plane" : state.plane == 1 ? "c / selected-seed slice" : "eta / selected-seed slice";
        if (quantumMode()) plane=state.plane==0 ? "Bloch sphere" : state.plane==1 ? "Equal-area atlas" : "Histories / ensemble";
        if (spinMode()) plane=spinAtlas() ? "Twist / damping atlas" : state.generation==3 ? (state.plane==1 ? "Selected spin sphere" : "Selected equal-area atlas") : state.plane==0 ? "Spin sphere" : state.plane==1 ? "Equal-area atlas" : "Front / back hemispheres";
        if (sphereMode()) plane=state.plane==0 ? "Riemann sphere" : state.plane==1 ? "Equal-area atlas" : "Front / back hemispheres";
        std::string quality =
            currentFrame() &&
                (!masterMode() || samePaintScene(frame->state,state))
                ? (frame->stride == 1 ? "FULL RES" : std::to_string(frame->stride) + "x PREVIEW")
                : "REFINING";
        std::string top = quality + " / " + (frame ? num(frame->ms,1) : "--") + " ms  |  " + familyName(state.family) +
                          (state.family ? " g" + std::to_string(state.generation) : "") + "  |  " + plane +
                          (masterMode() && frame && frame->gpuMetrics.cacheHit ? " / cached colour" : "") +
                          (currentFrame() && frame->inputMs>=0 ? " / input "+num(frame->inputMs,0)+" ms" : "") + "  |  " +
                          backend;
        text(dc, {sc(12), cy(4), std::max(sc(50),visualSoundSampleBox().x-sc(24)), sc(22)}, top, RGB(235, 229, 248));
        paintRenderMode(dc);
        paintVisualSound(dc);
        button(dc, audioToggleBox(), "Audio [U]",audioPanel);
        button(dc, {width - sc(165), cy(4), sc(153), sc(23)}, "Renderers [Tab]");
        std::string info =
            (legacyLambdaMode() || directAtlasMode() || projectMode() || riemannMode() || state.family == 11 || sampleMode()) ? std::string{} : state.family ? "Generation " + std::to_string(state.generation) + "    degree " +
                               std::to_string(diagnostic.gardenData->degree) + "    " +
                               (state.method == 1 ? "Halley" : "Newton") + "    " +
                               (state.family == 1   ? "a = "
                                : state.family == 4 ? "feedback = "
                                : state.family == 3 ? "q = "
                                                    : "target = ") +
                               complexText(state.c) + "    " +
                               (state.family == 1 ? "b = " : "relaxation = ") + complexText(state.alpha)
                         : "c = " + complexText(state.c) + "    alpha = " + complexText(state.alpha) +
                               "    critical periods: + " + periodText(diagnostic.a.period) + " / - " +
                               periodText(diagnostic.b.period) + (diagnostic.same ? " (same cycle)" : "");
        if (state.family == 6)
            info = lfunctionName(state.generation) + "    " + (state.method ? "Halley" : "Newton") +
                   "    target = " + complexText(state.c) + "    relaxation = " + complexText(state.alpha);
        if (state.family == 7)
            info = "primitive chi mod 5    Cayley sheet k=" + std::to_string(state.generation) + "    " +
                   (state.method ? "Halley" : "Newton") + "    normalized target = " + complexText(state.c) +
                   "    relaxation = " + complexText(state.alpha);
        if (state.family == 8)
            info = "primitive chi5 x chibar5 pair    " + std::string(state.method ? "Halley" : "Newton") +
                   "    normalized target = " + complexText(state.c) + "    relaxation = " + complexText(state.alpha);
        if (state.family == 9)
            info = "primitive chi5 completed-pair closure    x=log2(a)    y=logit(r)    three synchronized exact-observable panels";
        if (state.family == 10)
            info = "primitive chi mod 5    Cayley sheet 3    " + std::string(state.method ? "Halley" : "Newton") +
                   " + phase feedback    kappa=" + num(state.c.real(),3) + "    tau=" + num(state.c.imag(),3);
        if (state.family == 11)
            info = "Direct map   c=" + complexText(state.c) + "   eta=" + complexText(state.alpha) +
                   "   d=" + num(state.spectralD,3) + "   seed=" + complexText(state.seed);
        if (spectralGen2())
            info = "Three atoms / jet " + std::to_string(state.spectralOrder) + "   c=" + complexText(state.c) +
                   "   eta=" + complexText(state.alpha) + "   d=" + num(state.spectralD,3) +
                   "   middle weight=" + num(state.spectralWeight,3);
        if (quantumMode()) {
            info=std::string(quantum::geometryName(state.quantum.geometry))+" / strength="+num(state.quantum.strength,3)+
                " / kick="+num(state.quantum.kick,3)+" / replay seed="+std::to_string(state.quantum.randomSeed);
            if (currentFrame()) info+=" / samples="+std::to_string(frame->quantumStats.samples)+
                " / |history mean|="+num(frame->quantumStats.meanNorm,4);
        }
        if (sphereMode()) {
            info=state.generation==3 ? "McMullen / log10|lambda|="+num(state.sphere.lambdaLog,3)+" / arg="+num(state.sphere.lambdaPhase,3)
                 : state.generation==2 ? "Schottky / circle gap="+num(state.sphere.gap,4) : "Apollonian / tangent reflection circles";
            info+=" / display boost="+num(state.sphere.boost,3)+" / seed="+std::to_string(state.quantum.randomSeed);
            if (currentFrame()) info+=" / samples="+std::to_string(frame->sphereStats.samples);
        }
        if (spinMode()) {
            info="k="+num(state.spin.twist,3)+" / beta="+num(state.spin.tilt,3)+" / tau="+num(state.spin.damping,3);
            if (currentFrame()) {
                const auto &st=frame->spinStats;
                info+=spinAtlas() ? " / grid="+std::to_string(st.gridWidth)+"x"+std::to_string(st.gridHeight)+
                                   " / starts/cell="+std::to_string(st.startsPerCell)
                                 : " / samples="+std::to_string(st.samples);
                info+=" / finite-time growth="+num(st.meanLyapunov,4)+" / log area="+num(st.meanAreaRate,4);
            }
        }
        if(projectMode()) info=std::string(projectTitle(state.generation))+" / "+
            (state.generation==1 ? "finite approximation degree "+std::to_string(state.project.grhDegree)
             : state.generation==2 ? std::to_string(state.project.piTerms)+" actual pi pairs / offset="+std::to_string(state.project.piOffset)
             : state.generation==3 ? "nu*t="+num(state.project.nseTime,6)+" / modes="+std::to_string(state.project.nseModes)
             : state.generation==4 ? "F composed with F / finite orbit diagnostics"
             : "q=2 / p="+num(state.project.pcdProbability,9));
        if(projectMode() && diagnostic.projectModel && !diagnostic.projectModel->validModel)
            info="MODEL UNAVAILABLE: "+diagnostic.projectModel->statusText;
        if(riemannMode()) {
            info=(state.generation>=4 ? std::string("Five fixed H2 moments / ")
                                     : "Finite H"+std::to_string(state.riemann.order)+" witness / ")+
                std::string(state.method ? "Halley" : "Newton")+" / relaxation="+complexText(state.alpha);
            if(diagnostic.riemannModel) {
                info+=" / degree="+std::to_string(diagnostic.riemannModel->degree);
                if(!diagnostic.riemannModel->validModel) info="MODEL UNAVAILABLE: "+diagnostic.riemannModel->statusText;
            }
        }
        if(cubicMode()) {
            info="Direct cubic / c="+complexText(state.c);
            if(diagnostic.cubicModel) {
                info+=" / A="+num(diagnostic.cubicModel->A,8)+" / critical points +/- "+num(diagnostic.cubicModel->critical,6);
                if(!diagnostic.cubicModel->validModel) info="MODEL UNAVAILABLE: "+diagnostic.cubicModel->statusText;
            } else info="MODEL UNAVAILABLE: missing cubic model";
        }
        if(quotientMode()) {
            info="Jacobi quotient / c="+complexText(state.c);
            if(diagnostic.quotientModel) {
                info+=" / lambda="+num(diagnostic.quotientModel->lambda,7)+" / critical +/-i; pole 0";
                if(!diagnostic.quotientModel->validModel) info="MODEL UNAVAILABLE: "+diagnostic.quotientModel->statusText;
            } else info="MODEL UNAVAILABLE: missing quotient model";
        }
        if(extraMode()) {
            const auto& entry=frk_extra::extra_catalogue[state.generation-1];
            info=std::string(entry.label)+" / real lambda="+num(state.alpha.real(),4)+
                " / selected c="+complexText(state.c)+" / "+
                (twentyMode() && state.generation==34 ? "parameter w / one critical orbit" : state.plane==0?"parameter c":"starting z")+
                " / finite orbit classification";
            if(nseNewMode()) {
                const int model=state.generation-111;
                info=std::string(entry.label)+(frk_extra::nse_uses_c(model)?" / parameter="+complexText(state.c):"")+
                    (frk_extra::nse_uses_lambda(model)?" / scale="+num(state.alpha.real(),4):"")+
                    " / finite CPU classification";
            }
            if(feffAMode()) {
                info=std::string(entry.label)+
                    ((state.generation==126 || state.generation==127) ? " / n="+std::to_string(int(std::round(state.alpha.real()))) : "")+
                    (state.generation==130 ? " / coupling scale="+num(state.alpha.real(),4) : "")+
                    (state.generation==131 ? " / kappa="+num(state.alpha.real(),4)+" / tau="+num(state.c.real(),4) : "")+
                    (state.generation==132 ? " / field amplitude="+num(state.c.real(),4) : "")+
                    (state.generation==135 ? " / c="+complexText(state.c)+" / lambda="+num(state.alpha.real(),4) : "")+
                    " / finite CPU classification";
            }
            if(jetExtraMode()) {
                const int model=state.generation-142;
                info=std::string(entry.label)+
                    (frk_extra::jet_extra_uses_c(model) ? " / parameter="+complexText(state.c) : "")+
                    (frk_extra::jet_extra_uses_lambda(model) ? " / scale="+num(state.alpha.real(),4) : "")+
                    " / finite CPU classification";
            }
            if(a48Mode()) {
                const int model=state.generation-173;
                info=std::string(entry.label)+
                    (frk_extra::a48_uses_c(model) ? " / c="+complexText(state.c) : "")+
                    (frk_extra::a48_uses_lambda(model) ? " / parameter="+num(state.alpha.real(),4) : "")+
                    (frk_extra::a48_uses_aux(model) ? std::string(" / ")+frk_extra::a48_aux_name(model)+"="+num(state.alpha.imag(),4) : "")+
                    " / finite CPU classification";
            }
            if(nseBTenMode()) {
                info=std::string(entry.label)+(state.plane==1 ? " / c="+complexText(state.c) : " / parameter c plane")+
                    " / coupling="+num(state.alpha.real(),4)+" / decay t="+num(state.alpha.imag(),4)+" / finite CPU classification";
            }
            if(gaugeMode()) {
                const int mode=state.generation-221;
                info=std::string(entry.label)+" / depth N="+std::to_string(int(state.alpha.imag()))+
                    (frk_extra::gauge_uses_lambda(mode) ? " / log10(B)="+num(state.alpha.real(),3) : " / normalized gauge-invariant model")+
                    " / finite CPU field";
            }
            if(borelTenMode()) {
                const int model=state.generation-163;
                info=std::string(entry.label)+
                    (borel_ten::uses_c(model) ? " / c="+complexText(state.c) : "")+
                    (borel_ten::uses_lambda(model) ? " / parameter="+num(state.alpha.real(),4) : "")+
                    (model==9 ? " / heat t="+num(state.alpha.imag(),4) : model==5 ? " / d="+std::to_string(int(state.alpha.imag())) : "")+
                    " / finite CPU classification";
            }
            if(aTenMode()) {
                const int model=state.generation-153;
                info=std::string(entry.label)+
                    (a_ten::uses_c(model) ? " / parameter="+complexText(state.c) : "")+
                    (a_ten::uses_lambda(model) ? " / tau="+num(state.alpha.real(),4) : "")+
                    " / finite CPU classification";
            }
            if(eightyMode()) {
                const int model=state.generation-91;
                info=std::string(entry.label)+(frk_extra::eighty_uses_c(model) ? " / selected c="+complexText(state.c) : "")+
                    (frk_extra::eighty_uses_lambda(model) ? " / lambda="+num(state.alpha.real(),4) : "")+
                    (model==7 ? " / parameter p plane / selected c is seed" : " / finite classification");
            }
            if(sixtyMode()) {
                const int model=state.generation-71;
                info=std::string(entry.label)+(frk_extra::sixty_uses_c(model) ? " / selected c="+complexText(state.c) : "")+
                    (frk_extra::sixty_uses_lambda(model) ? " / lambda="+num(state.alpha.real(),4) : "")+
                    (model==0 ? " / parameter w, fixed seed 0" : model==14 ? " / spectral E plane" : " / finite classification");
            }
            if(fortyMode()) {
                const int model=state.generation-51;
                info=std::string(entry.label)+(frk_extra::forty_uses_c(model) ? " / selected c="+complexText(state.c) : "")+
                    (frk_extra::forty_uses_lambda(model) ? " / lambda="+num(state.alpha.real(),4) : "")+
                    (model==0 ? " / parameter w, fixed seed 0" : model==14 ? " / spectral E plane" : " / finite classification");
            }
            if(twentyMode()) {
                const int model=state.generation-31;
                info=std::string(entry.label)+(frk_extra::twenty_uses_c(model) ? " / selected c="+complexText(state.c) : "")+
                    (frk_extra::twenty_uses_lambda(model) ? " / lambda="+num(state.alpha.real(),4) : "")+
                    (model==3 ? " / parameter w, one critical orbit" : model==10 || model==13 ? " / spectral E plane" : " / finite classification");
            }
            if(hilbertMode()) info=std::string(entry.label)+" / N=12 / R="+num(state.alpha.real(),4)+
                " / physical r="+num(200.*state.alpha.real(),2)+
                (state.generation==9?" / squared Hilbert overlap [0,1]":
                 state.generation==12?" / projective metric color g/(1+g)":" / finite Hilbert dynamics");
        }
        if(tripleMode()) {
            info=std::string(momenttriple::title(state.generation))+" / c="+complexText(state.c);
            if(diagnostic.tripleModel) {
                if(!diagnostic.tripleModel->validModel)info="MODEL UNAVAILABLE: "+diagnostic.tripleModel->statusText;
                else info+=state.generation==2 ? " / one step = two phases" : " / all finite critical orbits";
            } else info="MODEL UNAVAILABLE: missing three-way model";
        }
        if(masterMode()) {
            info=std::string(masterTitle(state.generation))+" / c="+complexText(state.c)+
                " / N="+std::to_string(8<<(state.spectralOrder-1))+" / lambda="+complexText(state.alpha)+
                " / "+rhmaster::mapName(state.rhExperiment.map)+" / "+rhmaster::chartName(state.rhExperiment.chart)+
                " / "+rhmaster::colouringName(state.rhExperiment.coloring)+
                " / R="+num(state.seed.real(),3)+" / level="+num(value(9),3)+
                " / h="+num(state.spectralD,3)+" / b="+num(state.seed.imag(),3);
            if(!diagnostic.masterModel || !diagnostic.masterModel->validModel)
                info="MODEL UNAVAILABLE: "+(diagnostic.masterModel ? diagnostic.masterModel->statusText : std::string("missing candidate model"));
        }
        if(directQqrhMode()) {
            info=std::string(qqrhTitle(state.generation))+" / direct / c="+complexText(state.c)+
                " / eta="+complexText(state.alpha)+" / N="+std::to_string(8<<state.method)+
                " / x="+(state.generation==1 || state.generation==6 ? std::string("unused") : num(state.seed.real(),3))+
                " / h="+num(state.spectralD,3)+" / b="+num(state.seed.imag(),3);
            if(state.generation==5)info+=" / m="+num(state.qqrhSlope,3);
            if(state.generation==6)info+=" / kappa="+num(state.qqrhScale,3);
            if(!diagnostic.qqrhDirectModel || !diagnostic.qqrhDirectModel->validModel)
                info="MODEL UNAVAILABLE: "+(diagnostic.qqrhDirectModel ? diagnostic.qqrhDirectModel->statusText : std::string("missing direct QQRH model"));
        }
        if(legacyLambdaMode()) {
            const auto settings=bkqrSettings(state);
            info=std::string(bkqrlambda::hostName(settings.host))+" / "+bkqrlambda::branchName(settings.branch)+
                " / "+bkqrlambda::couplingName(settings.coupling)+" / c="+complexText(state.c)+
                " / power="+std::to_string(settings.power)+" / metric="+legacyMetricTitle(settings.metric)+
                " / grid="+std::to_string(bkqrlambda::gridSize(settings))+" / seeds="+std::to_string(bkqrlambda::seedCount(settings));
        }
        if(connectedLambdaMode()) {
            const auto settings=bkqrSettings(state);
            info=std::string(connectedQqrhLambdaMode() ? qqrhTitle(state.generation) : masterTitle(state.generation))+" / inner eta="+complexText(state.alpha)+
                " / N="+std::to_string(8<<state.method)+" / "+bkqrlambda::branchName(state.orbitMode)+
                " / H="+bkqrlambda::couplingName(state.spectralOrder-1)+" / metric="+legacyMetricTitle(state.palette)+
                " / grid="+std::to_string(bkqrlambda::gridSize(settings))+" / seeds="+std::to_string(bkqrlambda::seedCount(settings));
            if(connectedQqrhLambdaMode() && state.generation==5)info+=" / m="+num(state.qqrhSlope,3);
        }
        text(dc, {sc(12), cy(28), std::max(sc(60),visualSoundFxButtonBox().x-sc(22)), sc(17)}, info, RGB(165, 184, 209));
        static const char *ampPresets[] = {"1  Fourfold", "2  Seventh", "3  Triplet", "4  Frontier"};
        static const char *gpPresets[] = {"1  Balanced", "2  Alternating", "3  Twisted", "4  Quartic branch"};
        static const char *percoPresets[] = {"1  Target 1/2", "2  Target 1/4", "3  Target 3/4",
                                             "4  Complex target"};
        static const char *crownPresets[] = {"1  Binary crown", "2  Spiral digits", "3  Folded crown",
                                             "4  Twisted step"};
        static const char *restartPresets[] = {"1  Complex feedback", "2  Markov return", "3  Phase reversal",
                                               "4  Twisted step"};
        static const char *cayleyPresets[] = {"1  Complex target", "2  Half transmission", "3  Halley branches", "4  Twisted step"};
        static const char *dirichletPresets[] = {"1  Newton zeros", "2  Halley zeros", "3  Complex level", "4  Twisted step"};
        static const char *grhCayleyPresets[] = {"1  Primitive zeros", "2  Halley basins", "3  Boundary zoom", "4  Twisted step"};
        static const char *pairPresets[] = {"1  Paired zeros", "2  Halley mirror", "3  Central weave", "4  Twisted pair"};
        static const char *observablePresets[] = {"1  Boundary zeros", "2  Wide domain", "3  Higher zeros", "4  Extreme boundary"};
        static const char *feedbackPresets[] = {"1  Flowing basins", "2  Eddy zoom", "3  Turbulent weave", "4  Halley feedback"};
        static const char *spectralPresets[] = {"1  Spectral lace", "2  Islands", "3  Filaments", "4  Quadratic control"};
        static const char *spectralGen2Presets[] = {"1  Triad", "2  Split branches", "3  Second jet", "4  Third jet"};
        static const char *quantumPresets[]={"1  Tetrahedron", "2  Octahedron", "3  Icosahedron", "4  Kicked dodecahedron"};
        static const char *apollonianPresets[]={"1  Symmetric gasket", "2  Conformal squeeze", "3  Dual hemispheres", "4  Gasket atlas"};
        static const char *schottkyPresets[]={"1  Dense dust", "2  Separated islands", "3  Sparse dust", "4  Tangency limit"};
        static const char *mcmullenPresets[]={"1  Published rings", "2  Fine rings", "3  Complex lambda", "4  Larger lambda"};
        static const char *spinPresets[]={"1  Published attractor", "2  Weak damping", "3  Strong twist", "4  Conservative control"};
        static const char *stretchPresets[]={"1  Published stretching", "2  Strong twist", "3  Damping control", "4  Area-preserving control"};
        static const char *spinAtlasPresets[]={"1  Broad atlas", "2  Fine structure", "3  Tilted atlas", "4  Strong twist"};
        static const char *triplePresets[]={"1  Critical atlas","2  c=0 Julia","3  Critical-fixed Julia","4  Complex Julia"};
        static const char *masterPresets[]={"1  Default Julia","2  Seeded parameter","3  Degree 8 Julia","4  Degree 32 Julia"};
        std::array<std::string,4> labPresetLabels;
        std::array<const char *,4> labPresets;
        for(int i=0;i<4;++i) {
            labPresetLabels[i]=std::to_string(i+1)+"  "+focus_presets::presetName(focusBank,i);
            labPresets[i]=labPresetLabels[i].c_str();
        }
        static const char *directQqrhPresets[]={"1  Selected Julia","2  Seeded parameter","3  Degree 8 Julia","4  Degree 32 Julia"};
        static const char *legacyPresets[]={"1  Raw greedy","2  Raw subtract","3  Selfdual greedy","4  Compact greedy"};
        const bool fixedExtra=extraMode() && frk_extra::seed_at_pixel(state.generation+17);
        const char *extraPresets[]={"1  Standard z-plane", fixedExtra ? "2  Reset parameters" : "2  Parameter c-plane",
            fixedExtra ? "3  Current parameters" : "3  Selected Julia/c", "4  Shifted palette"};
        if(nseNewMode() || feffAMode() || jetExtraMode() || aTenMode() || borelTenMode() || a48Mode() || gaugeMode() || nseBTenMode() || nseBNextMode() || torusCrossMode() || identity20Mode() || broadMode()) {
            extraPresets[0]="1  Default";extraPresets[1]="2  Close-up";
            extraPresets[2]="3  Wide view";extraPresets[3]="4  Shifted palette";
            if(gaugeMode()) {
                extraPresets[0]="1  Default depth";extraPresets[1]="2  Depth 3";
                extraPresets[2]="3  Depth 6";extraPresets[3]="4  Depth 9";
            }
            if(nseBTenMode() || (nseBNextMode() && nse_b_next::specs[state.generation-239].dual))extraPresets[1]="2  Parameter plane";
            if(broadMode() && frk_extra::broad_spec(state.generation-279).dual)extraPresets[1]="2  Parameter plane";
            if((cf2Mode() || cf3Mode()) && frk_extra::broad_spec(state.generation-279).dual &&
               frk_extra::broad_spec(state.generation-279).default_plane==0)extraPresets[1]="2  Starting-state plane";
            if(feffAMode() && state.generation==138)extraPresets[1]="2  Repeller deep";
            if(jetExtraMode() && (state.generation==143 || state.generation==147))extraPresets[1]="2  Fourier root";
            if(jetExtraMode() && state.generation==150)extraPresets[1]="2  Trace deep";
            if(jetExtraMode() && state.generation==152)extraPresets[1]="2  Cantor edge";
            if((aTenMode() || borelTenMode()) && !fixedExtra)extraPresets[1]="2  Parameter plane";
            if(a48Mode() && !fixedExtra) {
                if(frk_extra::a48_default_plane(state.generation-173)==0) {
                    extraPresets[0]="1  Parameter plane";extraPresets[1]="2  Starting-state plane";
                } else {extraPresets[0]="1  Starting-state plane";extraPresets[1]="2  Parameter plane";}
            }
            if(borelTenMode() && (state.generation==165 || state.generation==166 || state.generation==168 || state.generation==170)) {
                extraPresets[0]="1  Parameter plane";extraPresets[1]="2  Julia plane";
            }
            if(aTenMode() && (state.generation==155 || state.generation==159 || state.generation==160))extraPresets[1]="2  Repeller close-up";
        } else if(eightyMode()) {
            const int i=state.generation-91;
            extraPresets[0]="1  Default";
            extraPresets[1]=frk_extra::eighty_uses_lambda(i)?"2  Lambda 0.15":frk_extra::eighty_uses_c(i)?"2  Alternate c":"2  Close-up";
            extraPresets[2]=frk_extra::eighty_uses_lambda(i)?"3  Lambda 0.50":frk_extra::eighty_uses_c(i)?"3  Alternate c":"3  Wide view";
            extraPresets[3]="4  Shifted palette";
        } else if(sixtyMode()) {
            const int i=state.generation-71;
            extraPresets[0]="1  Default";
            extraPresets[1]=frk_extra::sixty_uses_lambda(i)?"2  Lambda 0.15":frk_extra::sixty_uses_c(i)?"2  Alternate c":"2  Close-up";
            extraPresets[2]=frk_extra::sixty_uses_lambda(i)?"3  Lambda 0.50":frk_extra::sixty_uses_c(i)?"3  Alternate c":"3  Wide view";
            extraPresets[3]="4  Shifted palette";
        } else if(fortyMode()) {
            const int i=state.generation-51;
            extraPresets[0]="1  Default";
            extraPresets[1]=frk_extra::forty_uses_lambda(i)?"2  Lambda 0.15":frk_extra::forty_uses_c(i)?"2  Alternate c":"2  Close-up";
            extraPresets[2]=frk_extra::forty_uses_lambda(i)?"3  Lambda 0.50":frk_extra::forty_uses_c(i)?"3  Alternate c":"3  Wide view";
            extraPresets[3]="4  Shifted palette";
        } else if(twentyMode()) {
            const int i=state.generation-31;
            extraPresets[0]="1  Default";
            extraPresets[1]=frk_extra::twenty_uses_lambda(i)?"2  Lambda 0.15":frk_extra::twenty_uses_c(i)?"2  Alternate c":"2  Close-up";
            extraPresets[2]=frk_extra::twenty_uses_lambda(i)?"3  Lambda 0.50":frk_extra::twenty_uses_c(i)?"3  Alternate c":"3  Wide view";
            extraPresets[3]="4  Shifted palette";
        } else if(structuralMode()) {
            const int i=state.generation-25;
            extraPresets[0]="1  Default";
            extraPresets[1]=(i==1 || i==2 || i==4)?"2  Lambda 0.15":i==5?"2  Close-up":"2  Alternate c";
            extraPresets[2]=(i==1 || i==2 || i==4)?"3  Lambda 0.50":i==5?"3  Wide view":"3  Alternate c";
            extraPresets[3]=i==5?"4  Shifted palette":"4  Alternate c / palette";
        } else if(newTenMode()) {
            extraPresets[0]="1  Default";extraPresets[1]="2  Lambda 0.15";
            extraPresets[2]="3  Lambda 0.50";extraPresets[3]="4  Alternate c / palette";
        }
        if(hilbertMode()) {
            extraPresets[0]="1  Default R=0.65";
            if(hilbertField()) {
                extraPresets[1]="2  Radius R=0.25";extraPresets[2]="3  Radius R=1.10";
                extraPresets[3]="4  z=1 close-up";
            } else if(fixedExtra) {
                extraPresets[1]="2  Radius R=0.35";extraPresets[2]="3  Radius R=1.10";
                extraPresets[3]="4  Boundary close-up";
            } else extraPresets[3]="4  Complex Julia R=0.85";
        }
        static const char *cubicPresets[]={"1  Critical atlas", "2  Symmetric Julia", "3  Critical-fixed Julia", "4  Complex Julia"};
        static const char *riemannPresets[7][4]={
            {"1  Three-node witness", "2  Node close-up", "3  Two-node H1", "4  Complex relaxation"},
            {"1  All cubic branches", "2  Canonical small branch", "3  Fold near x=1", "4  Halley branches"},
            {"1  Reciprocal atlas", "2  Inner cubic branches", "3  Outer sheets", "4  Complex relaxation"},
            {"1  Complex pencil", "2  Central detail", "3  Halley pencil", "4  Complex relaxation"},
            {"1  Mirrored kernel", "2  Central detail", "3  Halley kernel", "4  Complex relaxation"},
            {"1  Jacobi closure", "2  Central detail", "3  Halley spectrum", "4  Complex relaxation"},
            {"1  Joukowski sheets", "2  Unit-circle detail", "3  Halley sheets", "4  Complex relaxation"}};
        static const char *projectPresets[5][4]={
            {"1  Pole field", "2  Complex feedback", "3  Wider carrier", "4  Fine carrier"},
            {"1  64 terms", "2  32 terms", "3  128 terms", "4  Shifted block"},
            {"1  Six modes", "2  Young spectrum", "3  Damped spectrum", "4  Steeper spectrum"},
            {"1  Cycle basins", "2  Wide return field", "3  Left boundary", "4  Fine return field"},
            {"1  d=3 anchor", "2  d=4 anchor", "3  d=6 anchor", "4  Complex branches"}};
        for (int i = 0; i < 4; i++)
            button(dc, row(i, 4, 49),
                   (legacyLambdaMode() ? legacyPresets : directQqrhMode() ? directQqrhPresets : masterMode() ? (labControls ? labPresets.data() : masterPresets) : tripleMode() ? triplePresets : extraMode() ? extraPresets : directAtlasMode() ? cubicPresets : riemannMode() ? riemannPresets[std::clamp(state.generation,1,7)-1] : projectMode() ? projectPresets[std::clamp(state.generation,1,5)-1] : spinMode() ? (state.generation==1 ? spinPresets : state.generation==2 ? stretchPresets : spinAtlasPresets)
                    : sphereMode() ? (state.generation==1 ? apollonianPresets : state.generation==2 ? schottkyPresets : mcmullenPresets)
                    : quantumMode() ? quantumPresets : spectralGen2() ? spectralGen2Presets : state.family == 11 ? spectralPresets
                    : state.family == 10  ? feedbackPresets
                    : state.family == 9   ? observablePresets
                    : state.family == 8 ? pairPresets
                    : state.family == 7 ? grhCayleyPresets
                    : state.family == 6 ? dirichletPresets
                    : state.family == 5 ? cayleyPresets
                    : state.family == 1 ? gpPresets
                    : state.family == 4 ? restartPresets
                    : state.family == 3 ? crownPresets
                    : state.family == 2 ? percoPresets
                                        : ampPresets)[i],
                   masterMode() && labControls ? labPresetSelected(i) : state.preset == i);
        if (!state.family) {
            static const char *modes[] = {"Plane: z-start", "Plane: c",   "Plane: alpha", "Both critical",
                                          "+ critical",     "- critical", "Seed"};
            for (int i = 0; i < 7; i++)
                button(dc, row(i, 7, 81), modes[i], i < 3 ? state.plane == i : state.orbitMode == i - 3,
                       i < 3 || state.plane != 0);
        } else if(directQqrhMode()) {
            const char *modes[]={"Seeded c plane [C/B]","Julia plane [J]","Cycle Taylor N [K]",
                qqrhTitle(state.generation),"Direct Q iteration","Formula / Help"};
            for(int i=0;i<6;++i)button(dc,row(i,6,81),modes[i],(i<2 && state.plane==i) || (i==5 && help),i<3 || i==5);
        } else if(connectedLambdaMode()) {
            const char *modes[]={"Outer lambda plane [A]",connectedQqrhLambdaMode() ? qqrhTitle(state.generation) : state.generation==1 ? "Master RH host" : state.generation==2 ? "Sub_1 RH host" : "Sub_2 RH host",
                "Branch [B]","H coordinates [C]","Cycle Taylor N [K]","Formula / Help"};
            for(int i=0;i<6;++i)button(dc,row(i,6,81),modes[i],i==0 || (i==5 && help),i!=1);
        } else if(legacyLambdaMode()) {
            const char *modes[]={"Lambda plane [A]","Cycle host [F]","Branch [B]","Coordinates [C]","Metric [P/M]","Formula / Help"};
            for(int i=0;i<6;++i)button(dc,row(i,6,81),modes[i],i==0 || (i==5 && help));
        } else if(masterMode()) {
            if(labControls) {
                const std::string mapLabel=std::string(rhmaster::mapName(state.rhExperiment.map))+" [F]";
                const std::string chartLabel=std::string(rhmaster::chartName(state.rhExperiment.chart))+" [D]";
                const std::string colorLabel=std::string(rhmaster::colouringName(state.rhExperiment.coloring))+" [I]";
                const std::string bankLabel=std::string(focus_presets::bankName(focusBank))+" [T]";
                const char *modes[]={mapLabel.c_str(),chartLabel.c_str(),colorLabel.c_str(),
                    bankLabel.c_str(),"Main controls [V]","Formula / Help"};
                for(int i=0;i<6;++i)button(dc,row(i,6,81),modes[i],i==4 || (i==5 && help));
            } else {
                const char *modes[]={"Seeded c plane [C/B]", "Julia plane [J]", "Lambda plane [A]",
                    "Cycle degree [K]", "Lab controls [V]", "Formula / Help"};
                for(int i=0;i<6;++i)button(dc,row(i,6,81),modes[i],(i<3 && state.plane==i) || (i==5 && help));
            }
        } else if(extraMode()) {
            const bool seed=frk_extra::seed_at_pixel(state.generation+17);
            const char *modes[]={state.generation==153 ? "Complex tau [C/B]" : a48Mode() && !frk_extra::a48_uses_c(state.generation-173) ? "Complex parameter [C/B]" : "Parameter c-plane [C/B]", state.generation==157 ? "Parameter c-plane" : eightyMode() && state.generation==98 ? "Parameter p-plane" : sixtyMode() && state.generation==71 ? "Parameter w-plane" : sixtyMode() && state.generation==85 ? "Spectral E-plane" : fortyMode() && state.generation==51 ? "Parameter w-plane" : fortyMode() && state.generation==65 ? "Spectral E-plane" : twentyMode() && state.generation==34 ? "Parameter w-plane" : twentyMode() && (state.generation==41 || state.generation==44) ? "Spectral E-plane" : "Starting z-plane [J]",
                hilbertField() ? (state.generation==12 ? "Projective metric g" : "Hilbert overlap [0,1]") : (structuralMode() || twentyMode() || fortyMode() || sixtyMode() || eightyMode() || nseNewMode() || feffAMode() || jetExtraMode() || aTenMode() || borelTenMode() || a48Mode() || nseBTenMode()) ? "Finite structural portrait" : newTenMode() ? (new_ten::is_newton(state.generation-15) ? "Newton basins" : "Finite threshold portrait") : seed ? "Fixed root iteration" : "Finite escape portrait",
                frk_extra::extra_catalogue[state.generation-1].label,
                hilbertMode() ? "Finite Hardy model N=12" : "Direct numerical dynamics", "Formula / Help"};
            if(gaugeMode()) {
                modes[0]="Single direct field";
                modes[1]="Gauge optics field";
                modes[2]="Finite gauge model";
                modes[4]="Direct finite model";
            }
            if(identity20Mode()) {
                modes[0]="No c parameter plane";
                modes[1]="Initial (x,y) plane";
                modes[2]="Finite orbit field";
                modes[4]=state.generation<269 ? "Equal-kick diagnostics" : "Synthetic shear dynamics";
            }
            if(broadMode() && state.generation==296) {modes[0]="Complex lambda atlas";modes[1]="Selected c / fixed seed";}
            if(aDaggerFiveMode()) {modes[0]="Gamma plane [C/B]";modes[2]="Finite A_DAGGER portrait";}
            for(int i=0;i<6;++i)
                button(dc,row(i,6,81),modes[i],(i<2&&state.plane==i)||(i==5&&help),
                       (i==0&&!seed)||i==1||i==5);
        } else if(directAtlasMode()) {
            const char *modes[]={"Critical atlas [C/B]", "Julia plane [J]", "Both critical orbits",
                tripleMode() ? "Direct moment iteration" : quotientMode() ? "Direct rational iteration" : "Direct cubic iteration", "Fixed RH moments", "Formula / Help"};
            for(int i=0;i<6;++i) button(dc,row(i,6,81),modes[i],(i<2 && state.plane==i) || (i==5 && help),i<2 || i==5);
        } else if(riemannMode()) {
            const char *modes[]={"Initial-state plane [J]", state.generation>=4 ? "Five fixed H2 moments" : "Finite witness nodes",
                state.generation>=4 ? "Fixed moment polynomial" : "Polynomial pullback",
                "Method: Newton", "Method: Halley", "Formula / Help"};
            for(int i=0;i<6;++i) button(dc,row(i,6,81),modes[i],i==0 || (i==3 && state.method==0) ||
                (i==4 && state.method==1) || (i==5 && help),i==0 || i>=3);
        } else if(projectMode()) {
            const char *modes[]={"Initial-state plane [J]", "Fixed update rule", "No parameter plane",
                state.generation==1 || state.generation==4 ? "Direct iteration" : "Newton iteration", "Project controls below", "Formula / Help"};
            for(int i=0;i<6;++i) button(dc,row(i,6,81),modes[i],i==0 || (i==5 && help),i==0 || i==5);
        } else if (spinMode()) {
            const char *modes[]={state.generation==3 ? "Parameter atlas [J]" : "Sphere [J]",
                state.generation==3 ? "Selected sphere [C]" : "Equal-area atlas [C]",
                state.generation==3 ? "Selected atlas [A]" : "Front / back [A]",
                spinAtlas() ? "Atlas guides" : "Sphere guides", "New initial points [N]", "Formula / Help"};
            for(int i=0;i<6;++i) button(dc,row(i,6,81),modes[i],i<3 ? state.plane==i : i==3 ? state.method==1 : i==5 && help);
        } else if (sphereMode()) {
            static const char *modes[]={"Sphere [J]", "Equal-area atlas [C]", "Front / back [A]", "Sphere guides", "New sample [N]", "Formula / Help"};
            for(int i=0;i<6;++i) button(dc,row(i,6,81),modes[i],i<3 ? state.plane==i : i==3 ? state.method==1 : i==5 && help);
        } else if (quantumMode()) {
            static const char *modes[]={"Sphere [J]", "Equal-area atlas [C]", "Mean / histories [A]", "Sphere guides", "New history [N]", "Formula / Help"};
            for(int i=0;i<6;++i) button(dc,row(i,6,81),modes[i],i<3 ? state.plane==i : i==3 ? state.method==1 : i==5 && help);
        } else if (state.family == 11) {
            std::array<std::string,6> modes = {"Plane: x-start", "Plane: c", "Plane: eta",
                                              spectralGen2() ? "Atom guides" : "Pole markers", "Seed = 0", "Formula / Help"};
            for (int i=0;i<6;i++)
                button(dc,row(i,6,81),modes[i], i<3 ? state.plane==i : i==3 ? state.method==1 : i==5 && help);
        } else if (state.family == 9) {
            std::array<std::string, 6> modes = {"Shared theorem plane", "LEFT: Theta phase", "MID: log derivative",
                                                "RIGHT: observable", "No Newton step", "Formula / Help"};
            for (int i = 0; i < 6; i++)
                button(dc, row(i, 6, 81), modes[i], i == 0 || (i == 5 && help), i == 0 || i == 5);
        } else {
            std::array<std::string, 6> modes = {"Plane: z-start",
                                                state.family == 1   ? "Plane: a"
                                                : state.family == 4 ? "Plane: feedback"
                                                : state.family == 3 ? "Plane: q"
                                                : state.family == 10 ? "Plane: phase feedback"
                                                                    : "Plane: target",
                                                state.family == 1 ? "Plane: b" : "Plane: relaxation",
                                                "Method: Newton",
                                                "Method: Halley",
                                                "Formula / Help"};
            for (int i = 0; i < 6; i++)
                button(dc, row(i, 6, 81), modes[i],
                       i < 3   ? state.plane == i
                       : i < 5 ? state.method == i - 3
                               : help);
        }
        static const char *ampPalettes[] = {"Basins / period bands", "Mean stretch", "Pole orbit trap"};
        static const char *gardenPalettes[] = {"Root phase / basins", "Iteration bands", "Relative residual"};
        static const char *crownPalettes[] = {"Cylinder basins", "Iteration bands", "Nearest-root distance"};
        static const char *dirichletPalettes[] = {"Root / level basins", "Iteration bands", "Absolute residual"};
        static const char *observablePalettes[] = {"Balanced contrast", "Boundary boost", "Signed-field boost"};
        static const char *feedbackPalettes[] = {"Flow basins / ribbons", "Iteration bands", "Residual structure"};
        static const char *spectralPalettes[] = {"Smooth escape", "Pole orbit trap", "Orbit phase"};
        static const char *spectralGen2Palettes[] = {"Smooth escape", "Denominator trap", "Orbit phase"};
        static const char *quantumPalettes[]={"Visit density", "Measurement outcome", "Bloch height"};
        const char *spherePalettes[]={"Visit density", state.generation==3 ? "Inverse branch" : "Generating circle", "Sphere height"};
        const char *spinPalettes[]={spinAtlas() ? "Finite-time Lyapunov" : "Visit density",
            spinAtlas() ? "Mean log area change" : "Finite-time Lyapunov", spinAtlas() ? "Final spin height" : "Mean log area change"};
        const char *extraPalettes[]={"Basin / escape phase", "Shifted orbit colors", "Reversed orbit colors"};
        const char *cubicPalettes[]={state.plane==0 ? "Critical fates" : "Escape phase", "Escape time", "Finite orbit structure"};
        const char *masterPalettes[]={state.plane==2 ? "Finite period / orbit phase" : "Orbit phase", "Iteration bands", "Finite orbit structure"};
        const char *projectPalettes[]={"Basin / cycle phase", "Convergence / recurrence time", "Finite orbit structure"};
        const char *legacyMetrics[]={"Previous metric",legacyMetricTitle(state.palette),"Next metric [P/M]"};
        for (int i = 0; i < 3; i++)
            button(dc, row(i, 3, 113),
                   (legacyLambdaMode() ? legacyMetrics : (masterMode() || directQqrhMode()) ? masterPalettes : extraMode() ? extraPalettes : directAtlasMode() ? cubicPalettes : (projectMode() || riemannMode()) ? projectPalettes : spinMode() ? spinPalettes : sphereMode() ? spherePalettes : quantumMode() ? quantumPalettes : spectralGen2() ? spectralGen2Palettes : state.family == 11 ? spectralPalettes
                    : state.family == 10 ? feedbackPalettes
                    : state.family == 9 ? observablePalettes
                    : (state.family == 6 || state.family == 7 || state.family == 8) ? dirichletPalettes
                    : state.family == 3 ? crownPalettes
                    : state.family    ? gardenPalettes
                                      : ampPalettes)[i],
                   legacyLambdaMode() ? i==1 : state.palette == i);
        for (auto s : sliders())
            if (!extraMode() || enabled(s.id)) slider(dc, s);
        if(connectedRhLambdaMode()) {
            const auto b=row(2,3,281,38);
            text(dc,b,"Outer lambda = pixel; eta = host",RGB(165,184,209),DT_CENTER);
        }
        if(directQqrhMode()) {
            const auto b=row(1,3,281,38);
            text(dc,{b.x,b.y,width-b.x-sc(12),b.h},"Fixed eta / pixel c or z0 / direct Q iteration",RGB(165,184,209),DT_CENTER);
        }
        auto v = state.cameras[state.plane];
        text(dc, {sc(12), cy(325 + panelExtra()), width - sc(24), sc(20)},
             spinMode() ? (spinAtlas() ? "k=["+num(state.spin.kMin,4)+", "+num(state.spin.kMax,4)+"] / tau=["+
                 num(state.spin.tauMin,4)+", "+num(state.spin.tauMax,4)+"] / drag pans; right-click selects"
                 : "Deterministic trajectories / burn-in >= averaging window / tangent growth is a finite-time estimate") :
             sphereMode() ? (state.generation==3 ? "Inverse-branch sample / post-burn-in points / conformal display / drag rotates cached states"
                                             : "Reduced-word sample / post-burn-in points / conformal display / drag rotates cached states") :
             quantumMode() ? "Finite-history density / 256 chains / post-burn-in samples / drag rotates cached states" :
             "Centre " + complexText({v.x, v.y}) + "    span " + num(v.span, 7) + "    " +
                 (state.family == 9 ? "x=log2(a), y=logit(r) / literal completed-pair Cayley diagnostic"
                  : (hilbertField() ? std::string("Direct Hilbert field    ") : std::to_string(state.iterations) + " iterations    ") +
                    (state.family ? (extraMode() ? frk_extra::extra_catalogue[state.generation-1].label : directQqrhMode() ? qqrhTitle(state.generation) : connectedLambdaMode() ? "BKQR lambda wrapper / finite RH host" : legacyLambdaMode() ? "Original BKQR lambda / finite ensemble diagnostics" : masterMode() ? masterTitle(state.generation) : tripleMode() ? momenttriple::title(state.generation) : quotientMode() ? "RH Jacobi quotient / direct rational iteration" : cubicMode() ? "RH moment cubic / direct iteration" : riemannMode() ? "RH finite-witness polynomial iteration" : projectMode() ? "Project complex iteration" : state.family == 11 ? "Spectral jet / direct rational iteration" : state.family == 10 ? (state.method == 1 ? "Halley + phase feedback" : "Newton + phase feedback") : (state.method == 1 ? "Halley garden" : "Newton garden"))
                                  : "R = c + alpha F/F(1)")),
             RGB(172, 183, 205));
        text(dc, {sc(12), cy(348 + panelExtra()), width - sc(24), sc(19)}, message, RGB(228, 205, 150));
        SelectObject(dc, smallFont);
        text(dc, {sc(12), cy(368 + panelExtra()), width - sc(24), sc(17)},
             directQqrhMode() ? "Right-click: select c / trace   J: Julia   C/B: seeded c portrait   K: Taylor N   P: palette   [ / ]: hue   , / .: bands" :
             connectedQqrhLambdaMode() ? "Square: drag / wheel / right-click readout   B: branch   C: outer H   K: Taylor N   P/M: metric   R: reset   Tab: QQRH channel" :
             connectedRhLambdaMode() ? "Square: drag / wheel / right-click readout   B: branch   C: outer H   K: Taylor N   P/M: metric   R: reset   Tab: RH channel" :
             legacyLambdaMode() ? "Square: drag to pan / wheel to zoom / right-click readout   F: host   B: branch   C: coordinates   P/M: metric   R: reset   Tab: catalogue" :
             masterMode() ? "T: preset bank   1-4: presets   V: controls   F: map   D: chart   I: coloring   J: Julia   C/B: c   A: lambda   K: degree" :
             hilbertField() ? "Drag: pan   Wheel: zoom   Right-click: inspect   I: inspector   P: palette   R: reset   H: formulas   Tab: catalogue" :
             (structuralMode() || twentyMode() || fortyMode() || sixtyMode() || eightyMode() || nseNewMode() || feffAMode() || jetExtraMode() || aTenMode() || borelTenMode() || a48Mode() || gaugeMode() || nseBTenMode()) ? "Drag: pan   Wheel: zoom   Right-click: inspect   P: palette   R: reset   H: help   Tab: catalogue" :
             newTenMode() ? "Drag: pan   Wheel: zoom   Right-click: orbit   P: palette   R: reset   H: help   Tab: catalogue" :
             extraMode() ? "J: starting z   C/B: parameter c   P: palette   R: reset   Right-click: select c / orbit   Wheel: zoom   Tab: catalogue" :
             directAtlasMode() ? "Drag: pan   Wheel: zoom   Right-click: select c / trace   J: Julia   C/B: atlas   1-4: presets   H: help   Tab: catalogue" :
             (projectMode() || riemannMode()) ? "Drag: pan   Wheel: zoom   Right-click: orbit   1-4: presets   S: BMP   H: help   Tab: catalogue   F11: fullscreen" :
             spinMode() ? (spinAtlas() ? "Drag: pan   Wheel: zoom   Right-click: select k/tau   E: selected sphere   B: atlas   J/C/A: views   H: help"
                 : state.generation==3 ? "Drag: rotate   Wheel: zoom   B: parameter atlas   J/C/A: views   N: new initial points   H: help   Tab: catalogue"
                                      : "Drag: rotate   Wheel: zoom   J/C/A: views   N: new initial points   E/B: samples   H: help   Tab: catalogue") :
             sphereMode() ? "Drag: rotate   Wheel: zoom   J/C/A: views   N: new sample   E/B: sample budget   S: BMP   H: help   Tab: catalogue" :
             quantumMode() ? "Drag: rotate   Wheel: zoom   J/C/A: views   N: new history   E/B: sample budget   S: BMP   H: help   Tab: catalogue" :
             state.family == 9
                 ? "Drag: synchronized pan   Wheel: synchronized zoom   Right-click: inspect a,r,C   S: BMP   H: help   Tab: renderers   F11: fullscreen"
                 : "Drag: pan   Wheel: zoom   Right-click: orbit   J/C/A: planes   E: explore   B: back   S: BMP   H: help   Tab: renderers   F11: fullscreen",
             RGB(127, 136, 160));
        if(audioPanel)paintAudioPanel(dc);
        SelectObject(dc, oldFont);
        presentPaint(target,dc);
    }
    int visibleEntries() const { return std::max(1, (height - sc(230)) / sc(64)); }
    Box catalogueRow(int i) const {
        return {sc(24), sc(120) + (i - catalogueScroll) * sc(64), width * 55 / 100 - sc(40), sc(57)};
    }
    Box previewBox() const {
        int x = width * 55 / 100 + sc(10), w = width - x - sc(26);
        return {x, sc(120), w, std::min(w * 3 / 4, std::max(sc(100), height - sc(485)))};
    }
    Box qualityTrigger() const { return {width-sc(250),sc(55),sc(224),sc(29)}; }
    Box renderModeBox() const {
        if(inCatalogue)return {width-sc(447),sc(55),sc(188),sc(29)};
        return {width-sc(qftFieldMode()?366:496),cy(4),sc(188),sc(23)};
    }
    Box visualSoundBox() const {
        if(inCatalogue)return {width-sc(600),sc(55),sc(145),sc(29)};
        return {width-sc(qftFieldMode()?518:648),cy(4),sc(145),sc(23)};
    }
    // Dedicated, spaced sample button, present in the catalogue, QFT and all
    // other renderer workspaces. Reuses F6's native waveOut test path.
    Box visualSoundSampleBox() const {
        const auto sound=visualSoundBox();
        return {sound.x-sc(166),sound.y,sc(156),sound.h}; // 10 logical px separation
    }
    // A second-line slider avoids shifting any existing top-row buttons.
    // Catalogue: between the title and renderer-count badge. Other views:
    // to the right of the backend/status line, below the sample button.
    Box visualSoundVolumeBox() const {
        if(inCatalogue)return {width-sc(640),sc(17),sc(252),sc(30)};
        // Move left of the legacy audio side panel when that panel is open.
        // This also prevents hidden controls intercepting panel clicks.
        if(audioPanel && !qftFieldMode())return {width-sc(585),cy(29),sc(259),sc(19)};
        return {width-sc(285),cy(29),sc(259),sc(19)};
    }
    Box visualSoundVolumeTrackBox() const {
        const auto b=visualSoundVolumeBox();
        return {b.x+sc(101),b.y+std::max(0,(b.h-sc(15))/2),
                std::max(sc(30),b.w-sc(111)),sc(15)};
    }
    // Always-visible Sound FX button. The sliders open in a temporary
    // footer popover, leaving every existing render control in its position.
    Box visualSoundFxButtonBox() const {
        const auto vol=visualSoundVolumeBox();
        return {vol.x-sc(127),vol.y,sc(120),vol.h};
    }
    Box visualSoundFxPanelBox() const {
        const int w=sc(462),h=sc(253);
        const int x=std::clamp(visualSoundFxButtonBox().x-sc(10),sc(12),std::max(sc(12),width-w-sc(12)));
        return {x,inCatalogue?sc(100):cy(54),w,h};
    }
    Box visualSoundFxTabBox(int page) const {
        const auto p=visualSoundFxPanelBox();
        return {p.x+sc(9+page*55),p.y+sc(7),sc(52),sc(29)};
    }
    Box visualSoundFxRowBox(int i) const {
        const auto p=visualSoundFxPanelBox();
        return {p.x+sc(12),p.y+sc(42+i*47),p.w-sc(24),sc(38)};
    }
    Box visualSoundFxTrackBox(int i) const {
        const auto r=visualSoundFxRowBox(i);
        return {r.x+sc(161),r.y+sc(11),r.w-sc(173),sc(17)};
    }
    void paintVisualSoundFxPanel(HDC dc) {
        const auto p=visualSoundFxPanelBox();
        fill(dc,p,RGB(20,22,33));border(dc,p,RGB(156,117,220));
        button(dc,visualSoundFxTabBox(0),"Output",visualSoundFxPage==0);
        button(dc,visualSoundFxTabBox(1),"Input",visualSoundFxPage==1);
        button(dc,visualSoundFxTabBox(2),"Dyn",visualSoundFxPage==2);
        button(dc,visualSoundFxTabBox(3),"Spatial",visualSoundFxPage==3);
        button(dc,visualSoundFxTabBox(4),"Local",visualSoundFxPage==4);
        button(dc,visualSoundFxTabBox(5),"Detail",visualSoundFxPage==5);
        button(dc,visualSoundFxTabBox(6),"Effects",visualSoundFxPage==6);
        button(dc,visualSoundFxTabBox(7),"Cuts",visualSoundFxPage==7);
        static constexpr const char* outputNames[]{"Sensitivity","Pitch","Texture","Sustain"};
        static constexpr const char* inputNames[]{"RGB change","Brightness","Color change","Edge motion"};
        static constexpr const char* dynamicNames[]{"Noise Gate","Impact Curve","Attack","Pitch Kick"};
        static constexpr const char* spatialNames[]{"Local Focus","Stereo Split","Height Pitch","Local Hits"};
        static constexpr const char* microNames[]{"Cell Voices","Hotspot Bias","Edge Spark","Pitch Spread"};
        static constexpr const char* detailNames[]{"Subcell Focus","Flow Pitch","Sharp Attack","Flow Stereo"};
        static constexpr const char* effectsNames[]{"Ping Echo","Wide Chorus","Warm Drive","Rhythm Pulse"};
        static constexpr const char* cutsNames[]{"Fast Gate","Edge Snap","Bit Crush","Sample Hold"};
        const bool inputPage=visualSoundFxPage==1,dynamicsPage=visualSoundFxPage==2,
                   spatialPage=visualSoundFxPage==3,microPage=visualSoundFxPage==4,
                   detailPage=visualSoundFxPage==5,effectsPage=visualSoundFxPage==6,
                   cutsPage=visualSoundFxPage==7;
        for(int i=0;i<4;++i){
            const auto r=visualSoundFxRowBox(i),track=visualSoundFxTrackBox(i);
            const double u=visualSoundPageUnits()[static_cast<std::size_t>(i)];
            fill(dc,r,RGB(31,34,49));
            std::string value;
            if(dynamicsPage && i==0)value=" x"+num(visual_sonification::gateMultiplier(u),2);
            else if(dynamicsPage && i==1)value=" ^"+num(visual_sonification::snapPower(u),2);
            else if(dynamicsPage || spatialPage || microPage || detailPage || effectsPage || cutsPage)value=" "+std::to_string(int(std::lround(u*100)))+"%";
            else if(inputPage)value=" x"+num(2.*u,2);
            else if(i==0)value=" x"+num(visual_sonification::sensitivityGain(u),2);
            else if(i==1)value=" x"+num(visual_sonification::pitchMultiplier(u),2);
            else value=" "+std::to_string(int(std::lround(u*100)))+"%";
            const char* name=cutsPage?cutsNames[i]:
                (effectsPage?effectsNames[i]:
                (detailPage?detailNames[i]:
                (microPage?microNames[i]:
                 (spatialPage?spatialNames[i]:
                  (dynamicsPage?dynamicNames[i]:(inputPage?inputNames[i]:outputNames[i]))))));
            text(dc,{r.x+sc(6),r.y+sc(8),sc(161),sc(22)},
                 std::string(name)+value,RGB(229,222,242));
            const int left=track.x+sc(5),span=std::max(1,track.w-sc(10));
            const int knob=left+int(std::lround(span*u));
            fill(dc,{left,track.y+track.h/2-sc(2),span,sc(4)},RGB(64,72,92));
            if(knob>left)fill(dc,{left,track.y+track.h/2-sc(2),knob-left,sc(4)},RGB(182,148,248));
            fill(dc,{knob-sc(4),track.y+sc(1),sc(9),track.h-sc(2)},
                 visualSoundFxDragging==i?RGB(255,223,148):RGB(229,214,252));
        }
        text(dc,{p.x+sc(13),p.y+sc(235),p.w-sc(24),sc(16)},
             cutsPage?"Crisp gating / edges / digital cuts. Zero = legacy audio.":
             (effectsPage?"Audio-thread FX: echo / chorus / drive / pulse.":
             (detailPage?"144 subcells -> 24 directional voices; motion only.":
             (microPage?"24 positioned voices; Stereo Split controls localization.":
             (spatialPage?"Localized changes -> independent stereo voices.":
              (dynamicsPage?"Gate / snap / attacks respond to visible motion.":
               (inputPage?"Frame differences -> sound; unchanged = silent.":
                "Adjust output, then Play sample [F6].")))))),RGB(171,182,205));
    }
    const std::array<float,4>& visualSoundPageUnits() const noexcept {
        switch(visualSoundFxPage){
        case 1:return visualSoundInput;
        case 2:return visualSoundDynamics;
        case 3:return visualSoundSpatial;
        case 4:return visualSoundMicro;
        case 5:return visualSoundPrecision;
        case 6:return visualSoundEffects;
        case 7:return visualSoundCuts;
        default:return visualSoundFx;
        }
    }
    void setVisualSoundFx(int i,double v) {
        if(i<0||i>=4)return;
        const float next=float(std::round(std::clamp(v,0.,1.)*100.)/100.);
        if(visualSoundFxPage==7){
            if(visualSoundCuts[static_cast<std::size_t>(i)]==next)return;
            visualSoundCuts[static_cast<std::size_t>(i)]=next;
            visualSoundOutput.setCuts(visualSoundCuts);
        }else if(visualSoundFxPage==6){
            if(visualSoundEffects[static_cast<std::size_t>(i)]==next)return;
            visualSoundEffects[static_cast<std::size_t>(i)]=next;
            visualSoundOutput.setEffects(visualSoundEffects);
        }else if(visualSoundFxPage==5){
            if(visualSoundPrecision[static_cast<std::size_t>(i)]==next)return;
            visualSoundPrecision[static_cast<std::size_t>(i)]=next;
        }else if(visualSoundFxPage==4){
            if(visualSoundMicro[static_cast<std::size_t>(i)]==next)return;
            visualSoundMicro[static_cast<std::size_t>(i)]=next;
        }else if(visualSoundFxPage==3){
            if(visualSoundSpatial[static_cast<std::size_t>(i)]==next)return;
            visualSoundSpatial[static_cast<std::size_t>(i)]=next;
        }else if(visualSoundFxPage==2){
            if(visualSoundDynamics[static_cast<std::size_t>(i)]==next)return;
            visualSoundDynamics[static_cast<std::size_t>(i)]=next;
            // Pure analysis shaping; the next presented-frame difference uses it.
        }else if(visualSoundFxPage==1){
            if(visualSoundInput[static_cast<std::size_t>(i)]==next)return;
            visualSoundInput[static_cast<std::size_t>(i)]=next;
            // Existing image baselines remain unchanged; no re-render needed.
        }else{
            if(visualSoundFx[static_cast<std::size_t>(i)]==next)return;
            visualSoundFx[static_cast<std::size_t>(i)]=next;
            visualSoundOutput.setShape(visualSoundFx[1],visualSoundFx[2],visualSoundFx[3]);
        }
        InvalidateRect(window,nullptr,FALSE);
    }
    void visualSoundFxAt(int i,int x) {
        const auto b=visualSoundFxTrackBox(i);
        setVisualSoundFx(i,double(x-b.x-sc(5))/std::max(1,b.w-sc(10)));
    }
    void paintVisualSound(HDC dc) {
        button(dc,visualSoundBox(),visualSoundEnabled?"Sound: ON [F10]":"Sound: OFF [F10]",visualSoundEnabled);
        button(dc,visualSoundSampleBox(),"Play sample [F6]");
        button(dc,visualSoundFxButtonBox(),"Sound FX",visualSoundFxOpen);
        const auto b=visualSoundVolumeBox(),track=visualSoundVolumeTrackBox();
        fill(dc,b,RGB(25,28,40));border(dc,b,RGB(68,79,102));
        text(dc,{b.x+sc(5),b.y+sc(1),sc(92),b.h-sc(2)},
             "Vol "+std::to_string(int(std::lround(100.*visualSoundVolume)))+"%",RGB(231,224,244));
        const int left=track.x+sc(6),span=std::max(1,track.w-sc(12));
        const int knob=left+int(std::lround(span*visualSoundVolume));
        fill(dc,{left,track.y+track.h/2-sc(2),span,sc(4)},RGB(62,70,89));
        if(knob>left)fill(dc,{left,track.y+track.h/2-sc(2),knob-left,sc(4)},RGB(179,143,244));
        fill(dc,{knob-sc(4),track.y+sc(1),sc(9),track.h-sc(2)},
             visualSoundVolumeDragging?RGB(255,221,138):RGB(230,218,250));
    }
    void setVisualSoundVolume(double v) {
        const float next=float(std::round(std::clamp(v,0.,1.)*100.)/100.);
        if(next==visualSoundVolume)return;
        visualSoundVolume=next;
        visualSoundOutput.setVolume(next); // reacts even during a playing sample
        InvalidateRect(window,nullptr,FALSE); // no rendering or cache invalidation
    }
    void visualSoundVolumeAt(int x) {
        const auto track=visualSoundVolumeTrackBox();
        setVisualSoundVolume(double(x-track.x-sc(6))/std::max(1,track.w-sc(12)));
    }
    void toggleVisualSound() {
        if(visualSoundEnabled){
            visualSoundOutput.stop();visualSoundEnabled=false;
            notice("Visual sound OFF. Rendering and prerender caches unchanged.");
        }else if(visualSoundOutput.start()){
            visualSoundOutput.setVolume(visualSoundVolume);
            visualSoundOutput.setShape(visualSoundFx[1],visualSoundFx[2],visualSoundFx[3]);
            visualSoundOutput.setEffects(visualSoundEffects);
            visualSoundOutput.setCuts(visualSoundCuts);
            visualSoundEnabled=true;
            visualSoundSampleUntil=Clock::now()+std::chrono::milliseconds(900);
            visualSoundOutput.testTone();
            notice("Visual sound ON: audible test tone; F6 repeats test; image changes control sound.");
        }else notice("Visual sound unavailable: Windows output device could not be opened.");
        visualSoundTracker.reset();visualSoundLastFrame=nullptr;visualSoundLastRevision=0;
        InvalidateRect(window,nullptr,FALSE);
    }
    void testVisualSound() {
        if(!visualSoundEnabled){
            if(!visualSoundOutput.start()) {
                notice("Sound test failed: no Windows audio output device.");return;
            }
            visualSoundOutput.setVolume(visualSoundVolume);
            visualSoundOutput.setShape(visualSoundFx[1],visualSoundFx[2],visualSoundFx[3]);
            visualSoundOutput.setEffects(visualSoundEffects);
            visualSoundOutput.setCuts(visualSoundCuts);
            visualSoundEnabled=true;
            visualSoundTracker.reset();visualSoundLastFrame=nullptr;visualSoundLastRevision=0;
        }
        if(!visualSoundOutput.healthy()){
            visualSoundOutput.stop();visualSoundEnabled=false;
            notice("Sound test failed: PCM output worker unavailable.");return;
        }
        visualSoundSampleUntil=Clock::now()+std::chrono::milliseconds(900);
        visualSoundOutput.testTone();
        notice("Sound test: 392 Hz confirmation. If inaudible, verify Windows sound output/mixer.");
        InvalidateRect(window,nullptr,FALSE);
    }
    void paintRenderMode(HDC dc) {
        const bool maximum=renderMode==render_profile::Mode::Max;
        button(dc,renderModeBox(),maximum?"Max render: ON [F9]":"Max render: OFF [F9]",maximum);
    }
    void toggleRenderMode() {
        renderMode=renderMode==render_profile::Mode::Max?
            render_profile::Mode::Responsive:render_profile::Mode::Max;
        system_resources::setFullUtilization(renderMode==render_profile::Mode::Max);
        // Policy is independent of image identity. Retain immutable full-frame
        // caches and queued QFT Play; an in-flight job keeps its own snapshot.
        // A parallel batch keeps its already partitioned worker budget.
        const bool deferred=hqBusy||qftCacheBuilding||audioCacheBuilding;
        if(!deferred && !qftCache.size() && !audioCache.size())request();
        const auto limits=render_profile::cpuLimits(renderMode,options.threads,
            system_resources::logicalProcessors(),false);
        notice(renderMode==render_profile::Mode::Max?
            "Max render ON: full-resolution frames / CPU budget "+std::to_string(limits.cpuRenderer)+
                (deferred?". Applies after current job; active batch keeps its budget.":". Compare frame ms; F9 restores Responsive."):
            "Max render OFF: Responsive previews restored."+
                std::string(deferred?" Applies after current job; active batch keeps its budget.":""));
        InvalidateRect(window,nullptr,FALSE);
    }
    Box qualityPanel() const {
        int w=std::min(width-sc(48),sc(620)), h=sc(338);
        return {(width-w)/2,std::max(sc(96),(height-h)/2),w,h};
    }
    Box qualityArrow(int row,bool next) const {
        const auto b=qualityPanel();
        return {next ? b.x+b.w-sc(68) : b.x+sc(20), b.y+sc(94+row*62),sc(48),sc(34)};
    }
    Box qualityReset() const {const auto b=qualityPanel();return {b.x+sc(20),b.y+b.h-sc(55),sc(165),sc(34)};}
    Box qualityClose() const {const auto b=qualityPanel();return {b.x+b.w-sc(185),b.y+b.h-sc(55),sc(165),sc(34)};}
    void changeQuality(int row,int direction) {
        if(row==0)outputQuality.widthIndex=(outputQuality.widthIndex+direction+5)%5;
        else outputQuality.samples=(outputQuality.samples-1+direction+3)%3+1;
        InvalidateRect(window,nullptr,FALSE);
    }
    void paintQualityMenu(HDC dc) {
        const auto b=qualityPanel();
        fill(dc,b,RGB(25,24,37)); border(dc,b,RGB(184,156,244));
        text(dc,{b.x+sc(20),b.y+sc(14),b.w-sc(40),sc(28)},"OUTPUT QUALITY",RGB(239,224,255));
        text(dc,{b.x+sc(20),b.y+sc(49),b.w-sc(40),sc(25)},"Shift+S: HQ export    |    S: current screen bitmap",RGB(178,188,209));
        for(int row=0;row<2;++row) {
            const int y=b.y+sc(94+row*62);
            button(dc,qualityArrow(row,false),"<");button(dc,qualityArrow(row,true),">");
            std::string label;
            if(row==0)label="HQ width: "+(outputQuality.widthIndex==0 ? std::string("Auto (at least 1920)") : std::to_string(output_quality::widthValue(outputQuality.widthIndex))+" px");
            else label="HQ sample grid: "+std::to_string(outputQuality.samples)+" x "+std::to_string(outputQuality.samples);
            text(dc,{b.x+sc(75),y,b.w-sc(150),sc(34)},label,
                 row==qualityFocus ? RGB(244,221,162) : RGB(235,231,245),DT_CENTER);
        }
        const auto size=output_quality::evaluate(outputQuality,width,canvasH);
        const std::string dimensions=size.ok ? "HQ output: "+std::to_string(size.width)+" x "+std::to_string(size.height)+" px" : std::string("HQ output: ")+size.error;
        text(dc,{b.x+sc(20),b.y+sc(224),b.w-sc(40),sc(20)},dimensions,RGB(166,180,204));
        text(dc,{b.x+sc(20),b.y+sc(246),b.w-sc(40),sc(20)},"Session only; sample behavior varies. HQ may be slow.",RGB(166,180,204));
        button(dc,qualityReset(),"Reset [R]");button(dc,qualityClose(),"Done [Enter]",true);
    }
    std::string entryDetail(const catalogue::Entry &e) const {
        if(e.family==26)return std::string(qftUiTitle(e.generation))+" / paired adaptive and echo fields / native CPU + admitted GPU";
        if (!e.family)
            return "Original rational map / direct iteration";
        if(e.family==24)return std::string(qqrhTitle(e.generation))+" / direct iteration / seeded c portrait and selected Julia";
        if(e.family==23)return std::string(qqrhTitle(e.generation))+" / original BKQR outer lambda / independent inner eta";
        if(e.family==22)return std::string(masterTitle(e.generation))+" / original BKQR outer lambda / independent inner eta";
        if(e.family==21)return "Original BKQR lambda map / five hosts / three coordinate maps / nine sampled metrics";
        if(e.family==20) return std::string(masterTitle(e.generation))+" / GPU + CPU precision fallback";
        if(e.family==25) return std::string(frk_extra::extra_catalogue[e.generation-1].label)+
            (e.generation>=15 ? " / parallel CPU double" : " / native D3D11 GPU + parallel CPU fallback");
        if(e.family==19) return std::string(momenttriple::title(e.generation))+" / all-critical atlas and selected Julia plane";
        if(e.family==18) return "Five RH moments / Jacobi rational quotient / critical escape and Julia planes";
        if(e.family==17) return "Five RH moments / direct cubic / both-critical atlas and Julia planes";
        if(e.family==16) return std::string(riemannTitle(e.generation))+
            (e.generation>=4 ? " / fixed H2 moments / Newton + Halley" : " / finite witness / Newton + Halley");
        if(e.family==15) return std::string(projectTitle(e.generation))+" / 2D dynamics / CPU double";
        if (e.family == 14) return e.generation==3 ? "Twist/damping scan / finite-time stability / selected sphere exploration"
                                     : e.generation==2 ? "Analytic tangent dynamics / finite-time stretching / sphere and atlas"
                                                       : "Deterministic kicked spin / dissipative trajectories / cached sphere cloud";
        if (e.family == 13) return e.generation==3 ? "Degree-six rational map / cached inverse-branch sampling / sphere and atlas"
                                     : e.generation==2 ? "Separated circle reflections / Schottky limit set / cached reduced words"
                                                       : "Tangent circle reflections / Apollonian gasket / cached reduced words";
        if (e.family == 12) return "Born-weighted weak measurements / cached parallel CPU histories / sphere and equal-area views";
        if (e.family == 11)
            return e.generation == 2 ? "Three positive atoms / adjustable jets 1-3 / GPU + CPU deep zoom"
                                     : "Two positive spectral atoms / direct rational map / GPU + CPU deep zoom";
        auto d = garden::data(e.family, e.generation);
        if (e.family == 9)
            return "Literal completed-pair Cayley observable / 3 synchronized panels / CPU double";
        if (e.family == 10)
            return "Primitive chi mod 5 / Cayley sheet 3 / bounded phase-feedback Newton + Halley / CPU double";
        if (e.family == 7)
            return "Primitive chi mod 5 / Cayley sheet k=" + std::to_string(e.generation) + " / CPU double / Newton + Halley";
        if (e.family == 8)
            return "Primitive chi5 x chibar5 / completed pair / CPU double / Newton + Halley";
        if (e.family == 6)
            return "Analytic L jets / CPU double / Newton + Halley";
        if (e.family == 5)
            return "Cayley depth " + std::to_string(e.generation) + " / max degree " + std::to_string(d->degree) + " / Newton + Halley";
        if (e.family == 4)
            return std::to_string(d->transfer.states) + " states / spectral degree " +
                   std::to_string(d->degree) + " / Newton + Halley";
        if (e.family == 3)
            return "Depth " + std::to_string(e.generation) + " / " + std::to_string(d->degree) +
                   " valuation words / Newton + Halley";
        if (e.family == 1)
            return "Generation " + std::to_string(e.generation) + " / degree " + std::to_string(d->degree) +
                   " / Newton + Halley";
        return std::to_string(e.generation) + " x 1 x 1 cells / " + std::to_string(d->degree) +
               " bonds / Newton + Halley";
    }
    void paragraph(HDC dc, Box b, const std::string &value, COLORREF colour) {
        SetTextColor(dc, colour);
        SetBkMode(dc, TRANSPARENT);
        RECT r = b.rect();
        auto s = wide(value);
        DrawTextW(dc, s.c_str(), int(s.size()), &r, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX);
    }
    void paintCatalogue(HDC dc) {
        fill(dc, {0, 0, width, height}, RGB(10, 11, 18));
        fill(dc, {0, 0, width, sc(94)}, RGB(20, 18, 30));
        auto old = SelectObject(dc, titleFont);
        text(dc, {sc(25), sc(20), width - sc(50), sc(32)}, "FRAKTALFAKTUR", RGB(239, 224, 255));
        SelectObject(dc, old);
        text(dc, {sc(26), sc(57),std::max(sc(70),visualSoundSampleBox().x-sc(32)),sc(22)},
             "Choose a renderer. Every generation has its own entry.", RGB(171, 180, 204));
        std::string badge = std::to_string(entries.size()) + " RENDERERS  /  NATIVE WINDOWS";
        text(dc, {width - sc(360), sc(27), sc(334), sc(22)}, badge, RGB(185, 153, 241), DT_RIGHT);
        button(dc,qualityTrigger(),"Output quality [Q]",qualityMenu);
        paintRenderMode(dc);
        paintVisualSound(dc);
        for (int i = catalogueScroll; i < int(entries.size()) && i < catalogueScroll + visibleEntries();
             i++) {
            auto b = catalogueRow(i);
            bool selected = i == selectedEntry;
            fill(dc, b, selected ? RGB(63, 44, 94) : RGB(24, 25, 36));
            border(dc, b, selected ? RGB(186, 155, 246) : RGB(56, 58, 76));
            text(dc, {b.x + sc(12), b.y + sc(8), sc(32), sc(34)}, (i < 9 ? "0" : "") + std::to_string(i + 1),
                 selected ? RGB(234, 218, 255) : RGB(133, 142, 166));
            text(dc, {b.x + sc(54), b.y + sc(6), b.w - sc(68), sc(22)}, entries[i].title, RGB(235, 231, 245));
            text(dc, {b.x + sc(54), b.y + sc(29), b.w - sc(68), sc(18)}, entryDetail(entries[i]),
                 selected ? RGB(198, 182, 224) : RGB(145, 155, 178));
        }
        auto box = previewBox();
        fill(dc, box, RGB(5, 6, 12));
        border(dc, box, RGB(104, 79, 135));
        if (currentFrame()) {
            BITMAPINFO bi{};
            bi.bmiHeader.biSize = 40;
            bi.bmiHeader.biWidth = frame->w;
            bi.bmiHeader.biHeight = -frame->h;
            bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 32;
            StretchDIBits(dc, box.x + 1, box.y + 1, box.w - 2, box.h - 2, 0, 0, frame->w, frame->h,
                          frame->pixels.data(), &bi, DIB_RGB_COLORS, SRCCOPY);
        } else
            text(dc, box, "Rendering preview...", RGB(179, 159, 213), DT_CENTER);
        int y = box.y + box.h + sc(16);
        auto &e = entries[selectedEntry];
        text(dc, {box.x, y, box.w, sc(24)}, e.title, RGB(240, 226, 255));
        y += sc(33);
        paragraph(dc, {box.x, y, box.w, sc(62)}, e.description, RGB(178, 188, 209));
        y += sc(68);
        paragraph(dc, {box.x, y, box.w, sc(62)}, formula(state), RGB(198, 166, 241));
        y += sc(66);
        if(e.family==26)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                "Finite encode-kick-decode rational QFT map. 65 fields across 13 banks: dynamics, quantum geometry, and 20 finite-map subcritical diagnostics (487-506). Paired Adaptive/Echo; CPU binary64 diagnostics.",RGB(163,171,194));
        else if(e.family==24)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                "Direct QQRH iteration with fixed complex eta. Scan c from seed zero, then select a parameter to explore its Julia plane and finite orbit traces.",RGB(163,171,194));
        else if(e.family==23)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                "Five QQRH hosts inside the original BKQR lambda wrapper. Inner eta and outer lambda are independent. Real positivity statements do not certify complex orbits.",RGB(163,171,194));
        else if(e.family==22)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                "The RH channel is the host inside the original BKQR lambda wrapper. Outer lambda scans the square; inner eta, Taylor degree and RH controls stay independent.",RGB(163,171,194));
        else if(e.family==21)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                "The original lambda-only ensemble map, with host, branch policy, coordinate map and all nine sampled metrics. Pan and zoom the square domain.",RGB(163,171,194));
        else if(e.family==25 && e.generation>=229)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                "Periodic-shear Fourier data with constructed complex iteration. CPU parallel double; magenta marks poles; dark pixels remain unresolved.",RGB(163,171,194));
        else if(e.family==25 && e.generation>=15)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                "Finite moment, spectral and arithmetic dynamics. CPU parallel double; magenta marks singularities, dark pixels remain unresolved.",RGB(163,171,194));
        else if(e.family==25 && e.generation>=9)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                "Finite QQRH Hardy geometry: normalized coefficient vectors, shift correlations and angular derivative. N=12; radius R controls r=200R. H opens the formulas.",RGB(163,171,194));
        else if(e.family==25)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                "New mathematical dynamics, integrated with the original v1.8 GPU renderer and zoom controls. Finite trajectories are numerical pictures, not RH/Collatz proof.",RGB(163,171,194));
        else if(e.family==20)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                "Eighteen RH spectral maps. New entries 14-18: finite spectral echo, Laguerre determinant, dyadic holonomy, antipodal current and projective Schwarzian.",RGB(163,171,194));
        else if(e.family==19)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                "Three mechanisms from the moment data: conjugation, alternating phases, and pole feedback. Right-click a parameter to explore its Julia plane.",RGB(163,171,194));
        else if(e.family==18)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                "Iterate the quotient of two consecutive orthogonal polynomials. Scan both critical orbits, then right-click to explore the infinity basin boundary.",RGB(163,171,194));
        else if(e.family==17)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                "Scan both critical orbits of a cubic built from the finite RH Jacobi model. Right-click a parameter to open its Julia plane.",RGB(163,171,194));
        else if(e.family==16)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                e.generation>=4 ? "Explore Newton/Halley basins from five fixed RH-branch moments: orthogonal pencils, mirrored kernels, a finite Jacobi closure and Joukowski sheets."
                                : "Build a finite moment witness and explore its complex Newton/Halley basins. Compare direct nodes, the cubic pullback and reciprocal sheets.",RGB(163,171,194));
        else if(e.family==15)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                "One complex iteration per project. Explore finite root/cycle diagnostics, pan and zoom the boundary, and right-click to inspect an orbit.",RGB(163,171,194));
        else if (e.family == 14)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                      e.generation==3 ? "Scan twist and damping at fixed tilt. Select any parameter with a right-click and explore its trajectories on the sphere."
                                      : "Tilt, shear and damp a unit spin. Compare trajectory density with analytic tangent growth and local area change.",RGB(163,171,194));
        else if (e.family == 13)
            paragraph(dc,{box.x,y,box.w,sc(50)},
                      e.generation==3 ? "Explore backward orbits of z^3+lambda/z^3 on the Riemann sphere. Adjust complex lambda; compare the sphere, atlas and both hemispheres."
                                      : "Explore a reflection-group limit set directly on the sphere. Adjust the conformal display and inspect both hemispheres; Schottky adds circle separation.",RGB(163,171,194));
        else if (e.family == 12)
            paragraph(dc, {box.x,y,box.w,sc(50)},
                      "Explore conditioned measurement histories on a sphere. Compare their density with the decay of the ensemble mean; rotate without resampling.", RGB(163,171,194));
        else if (e.family == 11)
            paragraph(dc, {box.x,y,box.w,sc(50)},
                      e.generation == 2
                         ? "Three-atom spectral dynamics. Adjust the middle weight and choose the first, second or third jet to reshape the rational map."
                         : "Explore the rational dynamics of a spectral jet determinant. Change c, eta and atom separation d; compare with the eta=0 quadratic control.", RGB(163,171,194));
        else if (e.family == 9)
            paragraph(dc, {box.x, y, box.w, sc(50)},
                      "Literal completed-pair GRH closure observable specialized to primitive chi mod 5. Compare Theta phase, its logarithmic derivative, and C_chi(a,r) on one shared theorem-parameter plane.",
                      RGB(163, 171, 194));
        else if (e.family == 10)
            paragraph(dc, {box.x, y, box.w, sc(50)},
                      "Exact completed-L Cayley Newton/Halley jets plus a bounded vanishing residual-phase kick. Zeros stay fixed; only the surrounding basin dynamics are deformed.", RGB(163,171,194));
        else if (e.family == 2)
            paragraph(dc, {box.x, y, box.w, sc(50)},
                      "Finite graph connectivity; this is not an estimate of the "
                      "infinite-lattice threshold.",
                      RGB(163, 171, 194));
        else if (e.family == 8)
            paragraph(dc, {box.x, y, box.w, sc(50)},
                      "Target zero renders the completed chi5 x chibar5 pair. The two primitive zero families are combined into one mirror-coupled Newton/Halley garden.", RGB(163,171,194));
        else if (e.family == 7)
            paragraph(dc, {box.x, y, box.w, sc(50)},
                      "The critical line maps to Re(w)=0. Target zero renders the completed primitive L zero basins on one Cayley sheet; the vertical carrier is drawn in the canvas.", RGB(163,171,194));
        else if (e.family == 6)
            paragraph(dc, {box.x, y, box.w, sc(50)},
                      "Explore actual L-function zeros and complex level sets. The numerical window is bounded; these images are not RH/GRH certificates.", RGB(163,171,194));
        else if (e.family == 5)
            paragraph(dc, {box.x, y, box.w, sc(50)},
                      "The exact Cayley transmission kernel becomes a branching preimage tree. Move target or switch to Halley to reshape its basins.", RGB(163,171,194));
        else if (e.family == 4)
            paragraph(dc, {box.x, y, box.w, sc(50)},
                      "Complex feedback moves the eigenvalues of a finite restart operator. The fixed zero "
                      "factor is removed.",
                      RGB(163, 171, 194));
        else if (e.family == 3)
            paragraph(dc, {box.x, y, box.w, sc(50)},
                      "Move the complex embedding q to reshape the cylinder roots. "
                      "Colour follows the reached word.",
                      RGB(163, 171, 194));
        else if (e.family == 1)
            paragraph(dc, {box.x, y, box.w, sc(50)},
                      "Change complex branch weights a and b, or switch between "
                      "Newton and Halley.",
                      RGB(163, 171, 194));
        else
            paragraph(dc, {box.x, y, box.w, sc(50)},
                      "The original AMP renderer and its presets. Your version-1 "
                      ".view files still open.",
                      RGB(163, 171, 194));
        line(dc, sc(24), height - sc(102), width - sc(24), height - sc(102), RGB(59, 51, 77));
        button(dc, {sc(24), height - sc(83), sc(220), sc(36)}, "Open renderer [Enter]", true);
        button(dc, {sc(254), height - sc(83), sc(160), sc(36)}, "Load saved view");
        button(dc, {sc(424), height - sc(83), sc(90), sc(36)}, "Quit");
        text(dc, {sc(24), height - sc(37), width - sc(48), sc(20)},
             catalogueNotice ? message
                             : "Click to select / Enter or double-click to open / "
                               "Up and Down to browse / "
                               "Tab returns here",
             RGB(150, 159, 182));
        text(dc, {sc(530), height - sc(80), width - sc(556), sc(30)},
             hqBusy
                 ? "HQ export is rendering..."
                 : (currentFrame() ? frame->backend : "Preparing preview"),
             RGB(148, 162, 190), DT_RIGHT);
        if(qualityMenu)paintQualityMenu(dc);
    }
    void selectEntry(int i) {
        qftPause(false);
        i = std::clamp(i, 0, int(entries.size()) - 1);
        selectedEntry = i;
        catalogueNotice = false;
        if (i < catalogueScroll)
            catalogueScroll = i;
        if (i >= catalogueScroll + visibleEntries())
            catalogueScroll = i - visibleEntries() + 1;
        state = entryStates[i];
        orbitVisible = false;
        help = false;
        refresh();
        request();
    }
    void openEntry() {
        inCatalogue = false;
        activeEntry = selectedEntry;
        backValid = false;
        orbitVisible = false;
        help = false;
        frame.reset();
        refresh();
        request();
        SetWindowTextW(window, wide("FRAKTALFAKTUR / " + entries[activeEntry].title).c_str());
        notice("Tab / Renderers returns to the catalogue. Settings are remembered "
               "while this window is open.");
    }
    void showCatalogue() {
        if (inCatalogue)
            return;
        qftPause(false);
        if (activeEntry >= 0 && activeEntry < int(entryStates.size()))
            entryStates[activeEntry] = state;
        inCatalogue = true;
        selectedEntry = std::max(0, activeEntry);
        help = false;
        orbitVisible = false;
        dragging = false;
        active = -1;
        ReleaseCapture();
        SetWindowTextW(window, title);
        selectEntry(selectedEntry);
    }
    void identifyState() {
        activeEntry = -1;
        for (size_t i = 0; i < entries.size(); i++)
            if (entries[i].family == state.family && entries[i].generation == state.generation) {
                activeEntry = int(i);
                entryStates[i] = state;
                selectedEntry = int(i);
                break;
            }
    }
    void catalogueClick(int x, int y, bool doubleClick = false) {
        if(qualityMenu) {
            if(qualityArrow(0,false).has(x,y)){qualityFocus=0;changeQuality(0,-1);}
            else if(qualityArrow(0,true).has(x,y)){qualityFocus=0;changeQuality(0,1);}
            else if(qualityArrow(1,false).has(x,y)){qualityFocus=1;changeQuality(1,-1);}
            else if(qualityArrow(1,true).has(x,y)){qualityFocus=1;changeQuality(1,1);}
            else if(qualityReset().has(x,y)){outputQuality=output_quality::Settings{};InvalidateRect(window,nullptr,FALSE);}
            else if(qualityClose().has(x,y)){qualityMenu=false;qualitySuppressDouble=true;InvalidateRect(window,nullptr,FALSE);}
            return;
        }
        if(qualityTrigger().has(x,y)) {
            qualityMenu=true;qualityFocus=0;InvalidateRect(window,nullptr,FALSE);return;
        }
        for (int i = catalogueScroll; i < int(entries.size()) && i < catalogueScroll + visibleEntries(); i++)
            if (catalogueRow(i).has(x, y)) {
                selectEntry(i);
                if (doubleClick)
                    openEntry();
                return;
            }
        if (Box{sc(24), height - sc(83), sc(220), sc(36)}.has(x, y))
            openEntry();
        else if (Box{sc(254), height - sc(83), sc(160), sc(36)}.has(x, y))
            viewDialog(false);
        else if (Box{sc(424), height - sc(83), sc(90), sc(36)}.has(x, y))
            SendMessageW(window, WM_CLOSE, 0, 0);
    }
    void resetLabJuliaCamera() {
        state.cameras[1]=Camera{0,0,state.rhExperiment.chart==2 ? 12. : 4.};
    }
    C masterPhysicalPicked() const {
        return state.plane==1 ? rhmaster::chartForward(picked,state.rhExperiment.chart) : picked;
    }
    void cycleLab(int control) {
        auto &e=state.rhExperiment;
        if(control==0)e.map=(e.map+1)%rhmaster::MapCount;
        else if(control==1) {e.chart=(e.chart+1)%rhmaster::ChartCount;resetLabJuliaCamera();orbitVisible=false;}
        else e.coloring=(e.coloring+1)%rhmaster::ColouringCount;
        state.preset=-1;refresh();request();
        notice(std::string("Map: ")+rhmaster::mapName(e.map)+" / chart: "+rhmaster::chartName(e.chart)+
            " / color: "+rhmaster::colouringName(e.coloring)+". V toggles the lab sliders.");
    }
    void toggleLabControls() {
        if(audioCache.size())audioCacheClear(true);
        labControls=!labControls;
        notice(labControls ? std::string("Lab bank: ")+focus_presets::bankName(focusBank)+". T switches banks; 1..4 select presets; V opens main controls."
                           : "Main controls. F map; D chart; I coloring; T bank; V returns to lab sliders.");
        InvalidateRect(window,nullptr,FALSE);
    }
    void cycleFocusBank() {
        focusBank=(focusBank+1)%focus_presets::BankCount;
        // Selecting a bank only changes its available presets; retain the current image.
        state.preset=-1;
        notice(std::string("Preset bank: ")+focus_presets::bankName(focusBank)+". Press 1..4 in Lab controls to explore; T changes bank.");
        InvalidateRect(window,nullptr,FALSE);
    }
    void applyLabPreset(int index) {
        focus_presets::apply(state,focusBank,index);
        orbitVisible=false;refresh();request();
        notice(std::string(focus_presets::bankName(focusBank))+": "+focus_presets::presetName(focusBank,index)+
            " / "+rhmaster::colouringName(state.rhExperiment.coloring)+". T changes preset bank.");
    }
    bool labPresetSelected(int index) const {
        if(state.preset!=index)return false;
        auto candidate=state;
        focus_presets::apply(candidate,focusBank,index);
        return candidate.c==state.c && candidate.alpha==state.alpha &&
            rhmaster::sameExperiment(candidate.rhExperiment,state.rhExperiment);
    }
    void changePlane(int p) {
        if(qftFieldMode())return;
        if(legacyLambdaMode() && p!=2)return;
        if(extraMode() && (p<0 || p>1))return;
        if(extraMode() && p==0 && frk_extra::seed_at_pixel(state.generation+17)) {
            notice("This root-map or entire-map field has no variable c-plane.");return;
        }
        if(masterMode() && (p<0 || p>2)) return;
        if(directAtlasMode() && !masterMode() && (p<0 || p>1)) return;
        if((projectMode() || riemannMode()) && p!=0) return;
        if (p == state.plane)
            return;
        state.plane = p;
        orbitVisible = false;
        refresh();
        request();
    }
    Box spinPlotBox() const {
        int w=width,h=canvasH;
        if (frame && frame->state.family==14 && frame->state.generation==3 && frame->state.plane==0) {
            w=frame->w;h=frame->h;
        }
        const auto b=spin::AtlasRenderer::plotRect(w,h);
        const int left=int(std::lround(double(b.x)*width/std::max(1,w)));
        const int top=int(std::lround(double(b.y)*canvasH/std::max(1,h)));
        const int right=int(std::lround(double(b.x+b.width)*width/std::max(1,w)));
        const int bottom=int(std::lround(double(b.y+b.height)*canvasH/std::max(1,h)));
        return {left,top,std::max(1,right-left),std::max(1,bottom-top)};
    }
    static void shiftRange(double &lo, double &hi, double delta, double maximum) {
        const double span=std::clamp(hi-lo,1.000001e-6,maximum);
        lo=std::clamp(lo+delta,0.,maximum-span);
        hi=lo+span;
    }
    void panSpinAtlas(double dx, double dy) {
        shiftRange(state.spin.kMin,state.spin.kMax,dx,20);
        shiftRange(state.spin.tauMin,state.spin.tauMax,dy,2);
        request();
    }
    void resetCamera() {
        if(masterMode() && state.plane==1) {resetLabJuliaCamera();request();return;}
        if (spinAtlas()) {
            const auto t=defaults(14,3).spin;
            state.spin.kMin=t.kMin;state.spin.kMax=t.kMax;
            state.spin.tauMin=t.tauMin;state.spin.tauMax=t.tauMax;
            request();return;
        }
        if (sampleMode()) {
            state.quantum.yaw=.4; state.quantum.pitch=.2; state.quantum.zoom=1;
            request(); return;
        }
        state.cameras[state.plane] = defaults(state.family, state.generation).cameras[state.plane];
        request();
    }
    void explore() {
        if(qftFieldMode())return;
        if(legacyLambdaMode())return;
        if(extraMode()) {changePlane(1);notice(twentyMode() && state.generation==34 ? "Parameter w plane / one critical orbit" : "Starting-state plane / selected c="+complexText(state.c));return;}
        if(directQqrhMode()) {changePlane(1);notice("Selected c="+complexText(state.c)+", eta="+complexText(state.alpha)+". C / B returns to the seeded c portrait.");return;}
        if(masterMode()) {changePlane(1);notice("Selected c="+complexText(state.c)+", lambda="+complexText(state.alpha)+". C / B: c portrait; A: lambda plane.");return;}
        if(directAtlasMode()) {changePlane(1);notice(std::string(tripleMode() ? "Selected moment c=" : quotientMode() ? "Selected quotient c=" : "Selected cubic c=")+complexText(state.c)+". C / B returns to the atlas.");return;}
        if (spinMode() && state.generation==3) {
            changePlane(1);
            notice("Selected spin parameters: k="+num(state.spin.twist,5)+", tau="+num(state.spin.damping,5)+". B returns to the atlas.");
            return;
        }
        if (sampleMode()) { setValue(2,state.quantum.samplePower+1); return; }
        if (state.plane == 0)
            return;
        back = state;
        backValid = true;
        state.plane = 0;
        orbitVisible = false;
        refresh();
        request();
        notice("Exploring the selected parameter. B / Back restores the atlas.");
    }
    void goBack() {
        if(qftFieldMode())return;
        if(legacyLambdaMode())return;
        if(directAtlasMode()) {changePlane(0);return;}
        if (spinMode() && state.generation==3) {changePlane(0);return;}
        if (sampleMode()) { setValue(2,state.quantum.samplePower-1); return; }
        if (!backValid)
            return;
        state = back;
        backValid = false;
        orbitVisible = false;
        refresh();
        request();
    }
    fs::path output(const wchar_t *ext) {
        fs::create_directories(root / L"renders");
        return root / L"renders" /
               (wide("fraktal_" + std::to_string(state.family) + "_g" + std::to_string(state.generation) +
                     "_" + stamp()) +
                ext);
    }
    void saveBmp() {
        if(qftFieldMode()) {
            if(qftCacheBuilding)qftCacheClear(true);
            qftPause();
            if(hqBusy){notice("Wait for the current image export to finish.");return;}
            if(!currentFrame()||!qft_prerender::exactFrame(*frame,state,width,canvasH)) {
                // Playback previews are intentionally coarse. Export the frozen
                // timestamp at canvas resolution without requiring another click.
                Job j;j.generation=++exportGeneration;j.state=state;j.renderMode=renderMode;
                j.w=width;j.h=canvasH;j.samples=1;j.output=output(L".bmp");
                {std::lock_guard<std::mutex> lock(mutex);exportJob=j;hqPending=true;}
                hqBusy=true;cv.notify_one();
                notice("Saving full-resolution BMP at frozen t="+num(state.qftTime,6));return;
            }
        }
        if (!currentFrame() || frame->stride != 1 ||
            (masterMode() && !samePaintScene(frame->state,state))) {
            notice("Wait for FULL RES before saving, or press Shift+S for HQ.");
            return;
        }
        if(!gpuReadCurrent()) {notice("GPU frame readback failed; BMP not saved.");return;}
        auto p = output(L".bmp");
        writeBmp(p, frame->pixels, frame->w, frame->h);
        State saved = frame->state;
        if(saved.family==qftmain::Family) {
            // Playback rate/preset metadata may change while the immutable image
            // snapshot remains reusable. The accepted image time is unchanged.
            saved.qftTimeRate=state.qftTimeRate;saved.preset=state.preset;
        }
        if (saved.family == 11) {
            // Seed and guide toggles do not alter pixels in the x-start plane.
            saved.seed = state.seed;
            saved.method = state.method;
        }
        metadata(p, saved, frame->w, frame->h, 1, frame->backend, &frame->quantumStats, &frame->sphereStats, &frame->spinStats, frame->projectModel.get(), frame->riemannModel.get(), frame->cubicModel.get(), frame->quotientModel.get(), frame->tripleModel.get(), frame->masterModel.get(), frame->qqrhDirectModel.get());
        notice("BMP saved: " + utf8(p.filename().wstring()));
    }
    void saveHQ() {
        if(qftFieldMode()) {if(qftCacheBuilding)qftCacheClear(true);qftPause();}
        if (hqBusy)
            return;
        if(audioCacheBuilding) {notice("Wait for or cancel audio pre-render before HQ export.");return;}
        const auto quality=output_quality::evaluate(outputQuality,width,canvasH);
        if(!quality.ok) {notice(std::string("Error: HQ quality: ")+quality.error);return;}
        Job j;
        j.renderMode=renderMode;
        j.generation = ++exportGeneration;
        j.state = state;
        j.w = quality.width;
        j.h = quality.height;
        j.samples = quality.samples;
        j.output = output(L"_HQ.bmp");
        {
            std::lock_guard<std::mutex> lock(mutex);
            exportJob = j;
            hqPending = true;
        }
        hqBusy = true;
        cv.notify_one();
        notice("Rendering HQ at " + std::to_string(j.w) + " x " + std::to_string(j.h) +
               (legacyLambdaMode() ? ", same grid/seed settings. Esc cancels." : spinAtlas() ? ", parameter-grid quality; Esc cancels." : sampleMode() ? ", sample quality depends on renderer; Esc cancels." : ", "+std::to_string(j.samples)+" x "+std::to_string(j.samples)+" samples. Esc cancels."));
    }
    void newSampleHistory() {
        state.quantum.randomSeed = state.quantum.randomSeed==0xffffffffu ? 1u : state.quantum.randomSeed+1u;
        state.preset=-1;
        request();
        notice(std::string(spinMode() ? "New initial points; deterministic map unchanged. Seed = " : sphereMode() ? "New spherical sample; replay seed = " : "New measurement history; replay seed = ")+std::to_string(state.quantum.randomSeed));
    }
    void saveOrbit() {
        if(qftFieldMode()) {notice("Finite QFT field: image metadata and .view contain the complete field parameters.");return;}
        if(legacyLambdaMode()) {notice("This lambda-only map exports ensemble settings with each image; no single orbit is selected.");return;}
        if (sampleMode()) {
            if (!currentFrame() || frame->stride!=1) {
                notice("Wait for the completed sample before saving statistics."); return;
            }
            const auto p=output(L"_stats");
            metadata(p,frame->state,frame->w,frame->h,1,frame->backend,&frame->quantumStats,&frame->sphereStats,&frame->spinStats);
            notice("Statistics saved: "+utf8(p.filename().wstring())+".txt");
            return;
        }
        if (!orbitVisible) {
            notice("Right-click the canvas to trace an orbit first.");
            return;
        }
        auto p = output(L"_orbit.csv");
        std::ofstream f(p);
        if (!f)
            throw std::runtime_error("Cannot write orbit CSV");
        f << "orbit,step,z_real,z_imag,is_infinity,X_real,X_imag,Y_real,Y_imag\n" << std::setprecision(17);
        auto save = [&](const std::vector<Q> &trail, const char *name) {
            for (size_t i = 0; i < trail.size(); i++) {
                Q q = trail[i];
                C z;
                bool finite = affine(q, z);
                f << name << ',' << i << ',';
                if (finite)
                    f << z.real();
                f << ',';
                if (finite)
                    f << z.imag();
                f << ',' << (finite ? 0 : 1) << ',' << q.x.real() << ',' << q.x.imag() << ',' << q.y.real()
                  << ',' << q.y.imag() << '\n';
            }
        };
        save(trailA, (directAtlasMode() || state.plane == 0)         ? "picked_z"
                     : (state.family || state.orbitMode == 3) ? "custom_seed"
                                                              : "critical_plus");
        save(trailB, "critical_minus");
        f.close();
        if (!f)
            throw std::runtime_error("Orbit write failed");
        writeView(p.wstring() + L".view", state);
        std::ofstream info(fs::path(p.wstring() + L".txt"));
        info << std::setprecision(17) << "FRAKTALFAKTUR orbit: " << formula(state)
             << "\nImage exposure: " << state.displayExposure
             << "\nFamily: " << familyName(state.family) << "\nGeneration: " << state.generation
             << "\nc = " << state.c;
        if(!directQqrhMode())info << "\nalpha = " << state.alpha << "\nSpectral d = " << state.spectralD
            << "\nMiddle weight = " << state.spectralWeight << "\nJet order = " << state.spectralOrder;
        info << "\nPicked z = " << picked << (directQqrhMode()
                 ? "\nFinite direct-Q orbit prefix; iteration limits and numerical limits remain unresolved.\n"
                 : masterMode()
                 ? "\nFinite rational-feedback orbit prefix; iteration limits and numerical limits remain unresolved.\n"
                 : tripleMode()
                 ? "\nFinite map-orbit prefix; a return step contains two quadratic phases in generation 2. Homogeneous endpoint recorded separately.\n"
                 : quotientMode()
                 ? "\nFinite direct-rational orbit prefix; stops before infinity. The homogeneous endpoint is recorded separately.\n"
                 : cubicMode()
                 ? "\nFinite direct-cubic orbit prefix; budget-limited orbits remain unresolved.\n"
                 : (projectMode() || riemannMode())
                 ? "\nFinite orbit prefix only; poles and numerical cutoffs end the trace. No infinite tail or escape is inferred.\n"
                 : state.family == 11
                 ? "\nFinite orbit prefix only; infinity after a pole/escape is not appended.\n"
                 : "\nInfinity is explicitly flagged; homogeneous coordinates preserve the point.\n");
        if(directQqrhMode() && diagnostic.qqrhDirectModel) {
            const auto result=diagnostic.qqrhDirectModel->orbit(picked,state.c,state.iterations);
            info << "Plane: initial state z / selected c / fixed complex eta\n";
            directQqrhModelMetadata(info,diagnostic.qqrhDirectModel.get(),state.c);
            info << "Orbit status: " << qqrhdirect::statusName(result.status)
                 << "\nIteration budget: " << state.iterations
                 << "\nExecuted steps: " << result.iterations << "\nEndpoint: " << result.endpoint
                 << "\nDetected finite-tail near-period: " << result.detectedPeriod
                 << "\nAdjacent block comparisons: " << result.periodRepeats
                 << "\nRelative period residual: " << result.periodResidual
                 << "\nDetection tests periods up to 16 using four full adjacent-block comparisons across five stored blocks, at relative residual <=1e-7."
                 << "\nPeriod zero means no near-period detected; a detected near-period is not a certified stable cycle.\n";
        }
        if(riemannMode()) {
            info << "Moment order: H" << state.riemann.order
                 << (state.generation>=4 ? "\nH2 anchor (witness diagnostics only): " : "\nH2 anchor: ") << state.riemann.anchor
                 << "\nMethod: " << (state.method ? "Halley" : "Newton") << '\n';
            riemannModelMetadata(info,diagnostic.riemannModel.get());
        }
        if(cubicMode() && diagnostic.cubicModel) {
            const auto result=diagnostic.cubicModel->orbit(picked,state.c,state.iterations);
            info << "Plane: initial state z / selected c\nIteration: z <- z^3-A*z+c\nA: " << diagnostic.cubicModel->A << "\nCritical points: +/- " << diagnostic.cubicModel->critical
                 << "\nSelected-c escape radius: " << diagnostic.cubicModel->escapeRadius(state.c)
                 << "\nOrbit status: " << momentcubic::statusName(result.status)
                 << "\nExecuted steps: " << result.iterations << "\nEndpoint: " << result.endpoint << '\n';
            info << "BEGIN FIXED MOMENT SOURCE (not the iterated map)\n";
            riemannModelMetadata(info,diagnostic.cubicModel->source.get());
            info << "END FIXED MOMENT SOURCE\n";
        }
        if(masterMode() && diagnostic.masterModel) {
            const auto result=diagnostic.masterModel->orbitAtLambda(masterPhysicalPicked(),state.c,state.alpha,state.iterations);
            info << "Plane: Julia chart / selected c and complex lambda\n"
                 << "Picked chart coordinate: " << picked << "\nPicked physical state: " << masterPhysicalPicked()
                 << "\nCSV z and homogeneous coordinates record the displayed chart trace; the reported orbit endpoint is physical.\n";
            masterModelMetadata(info,diagnostic.masterModel.get(),state.c);
            info << "Orbit status: " << rhmaster::statusName(result.status)
                 << "\nExecuted steps: " << result.iterations << "\nEndpoint: " << result.endpoint
                 << "\nDetected finite-tail near-period: " << result.detectedPeriod
                 << "\nAdjacent block comparisons: " << result.periodRepeats
                 << "\nRelative period residual: " << result.periodResidual
                 << "\nDetection tests periods up to 16 using four full adjacent-block comparisons across five stored blocks, at relative residual <=1e-7."
                 << "\nPeriod zero means no near-period detected; a detected near-period is not a certified stable cycle.\n";
        }
        if(tripleMode() && diagnostic.tripleModel) {
            const auto result=diagnostic.tripleModel->orbit(picked,state.c,state.iterations);
            info << "Plane: initial state z / selected c\n";
            tripleModelMetadata(info,diagnostic.tripleModel.get(),state.c);
            info << "Orbit status: " << momenttriple::statusName(result.status)
                 << "\nExecuted steps: " << result.iterations
                 << "\nEndpoint is infinity: " << (result.atInfinity ? "yes" : "no")
                 << "\nEndpoint affine representable: " << (result.endpointRepresentable ? "yes" : "no")
                 << "\nHomogeneous endpoint [Z:W]: [" << result.endpointZ << ':' << result.endpointW << "]\n";
            if(result.atInfinity) info << "Endpoint: infinity\n";
            else if(result.endpointRepresentable) info << "Endpoint: " << result.endpoint << '\n';
            else info << "Endpoint: finite projective point; affine double is not representable\n";
            info << "Finite nonescape within the iteration budget remains unresolved.\n";
        }
        if(quotientMode() && diagnostic.quotientModel) {
            const auto result=diagnostic.quotientModel->orbit(picked,state.c,state.iterations);
            info << "Plane: initial state z / selected c\n";
            quotientModelMetadata(info,diagnostic.quotientModel.get(),state.c);
            info << "Orbit status: " << momentquotient::statusName(result.status)
                 << "\nExecuted steps: " << result.iterations
                 << "\nEndpoint is infinity: " << (result.atInfinity ? "yes" : "no")
                 << "\nEndpoint affine representable: " << (result.endpointRepresentable ? "yes" : "no")
                 << "\nHomogeneous endpoint [Z:W]: [" << result.endpointZ << ':' << result.endpointW << "]\n";
            if(result.atInfinity) info << "Endpoint: infinity\n";
            else if(result.endpointRepresentable) info << "Endpoint: " << result.endpoint << '\n';
            else info << "Endpoint: finite projective point; affine double is not representable\n";
            info << "Finite nonescape within the iteration budget remains unresolved.\n";
        }
        if(!info) throw std::runtime_error("Orbit metadata write failed");
        notice("Orbit saved: " + utf8(p.filename().wstring()));
    }
    void viewDialog(bool save) {
        if(qftFieldMode()) {if(qftCacheBuilding)qftCacheClear(true);qftPause();}
        fs::create_directories(root / L"views");
        wchar_t path[32768]{};
        auto initial = (root / L"views").wstring();
        if (save)
            lstrcpyW(path, L"my_fraktal_view.view");
        OPENFILENAMEW o{};
        o.lStructSize = sizeof(o);
        o.hwndOwner = window;
        o.lpstrFilter = L"Fraktalfaktur view (*.view)\0*.view\0\0";
        o.lpstrFile = path;
        o.nMaxFile = 32768;
        o.lpstrInitialDir = initial.c_str();
        o.lpstrDefExt = L"view";
        o.Flags = OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
        o.lpstrTitle = save ? L"Save renderer view" : L"Load renderer view";
        if (save ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o)) {
            if (save) {
                writeView(path, state);
                notice("View saved.");
            } else {
                State loaded = readView(path);
                if (!inCatalogue && activeEntry >= 0)
                    entryStates[activeEntry] = state;
                state = loaded;
                identifyState();
                inCatalogue = false;
                frame.reset();
                SetWindowTextW(window, wide("FRAKTALFAKTUR / " + familyName(state.family)).c_str());
                backValid = false;
                orbitVisible = false;
                refresh();
                request();
                notice("View loaded: " + utf8(fs::path(path).filename().wstring()));
            }
        }
    }
    void toggleFullscreen() {
        if (!full) {
            oldStyle = GetWindowLongW(window, GWL_STYLE);
            placement.length = sizeof(placement);
            GetWindowPlacement(window, &placement);
            MONITORINFO m{};
            m.cbSize = sizeof(m);
            GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &m);
            SetWindowLongW(window, GWL_STYLE, oldStyle & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(window, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top,
                         m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top,
                         SWP_FRAMECHANGED);
            full = true;
        } else {
            SetWindowLongW(window, GWL_STYLE, oldStyle);
            SetWindowPlacement(window, &placement);
            SetWindowPos(window, nullptr, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
            full = false;
        }
    }
    void click(int x, int y) {
        if(!(inCatalogue&&qualityMenu) && renderModeBox().has(x,y)) {toggleRenderMode();return;}
        if(visualSoundBox().has(x,y)){toggleVisualSound();return;}
        if(visualSoundSampleBox().has(x,y)){testVisualSound();return;}
        if(visualSoundFxButtonBox().has(x,y)){
            visualSoundFxOpen=!visualSoundFxOpen;
            InvalidateRect(window,nullptr,FALSE);return;
        }
        if(visualSoundFxOpen){
            for(int page=0;page<8;++page)if(visualSoundFxTabBox(page).has(x,y)){
                visualSoundFxPage=page;
                InvalidateRect(window,nullptr,FALSE);return;
            }
            for(int i=0;i<4;++i)if(visualSoundFxTrackBox(i).has(x,y)){
                visualSoundFxDragging=i;SetCapture(window);
                visualSoundFxAt(i,x);InvalidateRect(window,nullptr,FALSE);return;
            }
            // The floating panel blocks click-through into renderer controls.
            if(visualSoundFxPanelBox().has(x,y))return;
            visualSoundFxOpen=false;InvalidateRect(window,nullptr,FALSE);
            return;
        }
        if(visualSoundVolumeTrackBox().has(x,y)){
            visualSoundVolumeDragging=true;SetCapture(window);
            visualSoundVolumeAt(x);InvalidateRect(window,nullptr,FALSE);return;
        }
        if (inCatalogue) {
            catalogueClick(x, y);
            return;
        }
        if(qftFieldMode()){qftClick(x,y);return;}
        if(audioPanel && audioPanelBox().has(x,y)) {
            if(audioCloseBox().has(x,y))audioPanel=false;
            else if(audioPageBox().has(x,y)) {audioCirclePage=!audioCirclePage;audioDrag=-1;}
            else if(audioCirclePage && circleModeBox().has(x,y)) {
                if(circle.running())circleStop("Circle stopped: mode changed.");
                if(audioCache.size())audioCacheClear(true);
                circleSliderMode=!circleSliderMode;
                if(circleSliderMode){circleSliderAutoSelect();notice("Slider circle: automatic X/Y selected where available. CENTER moves values.");}
                else notice("Selected-c circle mode.");
            }
            else if(audioButton(0).has(x,y))audioStartStop();
            else if(audioButton(1).has(x,y)) {
                if(audioCirclePage)circleToggle();
                else {if(audioCache.size())audioCacheClear(true);audioTarget=-1;audioLastValue=audioLastActual=std::numeric_limits<double>::quiet_NaN();notice("Audio target cleared.");}
            }
            else if(audioButton(2).has(x,y)) {
                if(audioCirclePage && circleSliderMode)circleSliderCenter();
                else if(audioOn)audio_bridge_retry();
            }
            else if(audioButton(3).has(x,y)) audioCacheStartStop();
            else for(int i=0;i<(audioCirclePage?3:11);++i)if(audioControlBox(i).has(x,y)) {
                const auto b=audioControlBox(i),track=audioTrackBox(i);
                if(b.h>=sc(33)||x>=track.x-sc(5)) {audioDrag=audioCirclePage?i+11:i;SetCapture(window);audioControlAt(audioDrag,x);}break;
            }
            InvalidateRect(window,nullptr,FALSE);return;
        }
        if(audioToggleBox().has(x,y)) {audioPanel=!audioPanel;InvalidateRect(window,nullptr,FALSE);return;}
        if(circleSliderMode && GetKeyState(VK_CONTROL)<0 && GetKeyState(VK_SHIFT)<0 && y>=canvasH) {
            for(const auto& s:sliders())if(s.box.has(x,y)) {circleSliderChoose(s.id);return;}
        }
        if(GetKeyState(VK_SHIFT)<0 && y>=canvasH) {
            for(const auto& s:sliders())if(s.box.has(x,y)&&enabled(s.id)) {audioChooseSlider(x,y);return;}
        }
        if (Box{width - sc(165), cy(4), sc(153), sc(23)}.has(x, y)) {
            showCatalogue();
            return;
        }
        if (y < canvasH) {
            if (help) {
                help = false;
                InvalidateRect(window, nullptr, FALSE);
                return;
            }
            if(legacyLambdaMode() && !legacyLambdaBox().has(x,y))return;
            if (spinAtlas()) {
                dragSpinPlot=spinPlotBox();
                if (!dragSpinPlot.has(x,y)) return;
                dragSpin=state.spin;
            }
            dragging = true;
            dragX = x;
            dragY = y;
            dragCamera = sampleMode() ? Camera{state.quantum.yaw,state.quantum.pitch,state.quantum.zoom} : state.cameras[state.plane];
            SetCapture(window);
            return;
        }
        for (int i = 0; i < 4; i++)
            if (row(i, 4, 49).has(x, y)) {
                if(masterMode() && labControls) {applyLabPreset(i);return;}
                preset(state, i);
                orbitVisible = false;
                refresh();
                request();
                return;
            }
        if (!state.family) {
            for (int i = 0; i < 7; i++)
                if (row(i, 7, 81).has(x, y)) {
                    if (i < 3)
                        changePlane(i);
                    else if (state.plane != 0) {
                        state.orbitMode = i - 3;
                        refresh();
                        request();
                    }
                    return;
                }
        } else {
            for (int i = 0; i < 6; i++)
                if (row(i, 6, 81).has(x, y)) {
                    if(directQqrhMode()) {
                        if(i<2)changePlane(i);
                        else if(i==2) {state.method=(state.method+1)%3;state.preset=-1;refresh();request();}
                        else if(i==5) {help=!help;InvalidateRect(window,nullptr,FALSE);}
                    } else if(connectedLambdaMode()) {
                        if(i==2)state.orbitMode=(state.orbitMode+1)%3;
                        else if(i==3)state.spectralOrder=state.spectralOrder%3+1;
                        else if(i==4)state.method=(state.method+1)%3;
                        else if(i==5) {help=!help;InvalidateRect(window,nullptr,FALSE);}
                        if(i>=2 && i<=4) {state.preset=-1;refresh();request();}
                    } else if(legacyLambdaMode()) {
                        if(i==1)setValue(4,(state.method+1)%5);
                        else if(i==2)setValue(5,(state.orbitMode+1)%3);
                        else if(i==3)setValue(6,state.spectralOrder%3);
                        else if(i==4) {state.palette=(state.palette+1)%9;request();}
                        else if(i==5) {help=!help;InvalidateRect(window,nullptr,FALSE);}
                    } else if(masterMode()) {
                        if(i==4)toggleLabControls();
                        else if(labControls && i<3)cycleLab(i);
                        else if(i<3)changePlane(i);
                        else if(i==3 && labControls)cycleFocusBank();
                        else if(i==3) {state.spectralOrder=state.spectralOrder%3+1;state.preset=-1;refresh();request();}
                        else if(i==5) {help=!help;InvalidateRect(window,nullptr,FALSE);}
                    } else if(directAtlasMode()) {
                        if(i<2) changePlane(i);
                        else if(i==5) {help=!help;InvalidateRect(window,nullptr,FALSE);}
                    } else if(riemannMode()) {
                        if(i==0) changePlane(0);
                        else if(i==3 || i==4) {state.method=i-3;state.preset=-1;refresh();request();}
                        else if(i==5) {help=!help;InvalidateRect(window,nullptr,FALSE);}
                    } else if(projectMode()) {
                        if(i==0) changePlane(0);
                        else if(i==5) {help=!help;InvalidateRect(window,nullptr,FALSE);}
                    } else if (sampleMode()) {
                        if(i<3) changePlane(i);
                        else if(i==3) {state.method=1-state.method;request();}
                        else if(i==4) newSampleHistory();
                        else {help=!help;InvalidateRect(window,nullptr,FALSE);}
                    } else if (state.family == 9) {
                        if (i == 5) { help = !help; InvalidateRect(window, nullptr, FALSE); }
                    } else if (state.family == 11) {
                        if (i < 3) changePlane(i);
                        else if (i == 3) { state.method = 1-state.method; InvalidateRect(window,nullptr,FALSE); }
                        else if (i == 4) { state.seed = C(0,0); refresh(); request(); notice("Parameter seed reset to zero."); }
                        else { help = !help; InvalidateRect(window,nullptr,FALSE); }
                    } else if (i < 3)
                        changePlane(i);
                    else if (i < 5) {
                        state.method = i - 3;
                        refresh();
                        request();
                    } else {
                        help = !help;
                        InvalidateRect(window, nullptr, FALSE);
                    }
                    return;
                }
        }
        for (int i = 0; i < 3; i++)
            if (row(i, 3, 113).has(x, y)) {
                state.palette = legacyLambdaMode() ? (state.palette+(i==0 ? 8 : 1))%9 : i;
                request(true);
                return;
            }
        for (auto s : sliders())
            if (s.box.has(x, y) && enabled(s.id)) {
                active = s.id;
                SetCapture(window);
                moveSlider(x);
                return;
            }
    }
    void zoom(int x, int y, double factor) {
        if(qftFieldMode()) {
            auto&v=state.cameras[0];
            const C before=qftmain::world(v,x+.5,y+.5,width,canvasH);
            v.span=std::clamp(v.span*factor,1e-10,1e5);
            const C after=qftmain::world(v,x+.5,y+.5,width,canvasH);
            v.x+=before.real()-after.real();v.y+=before.imag()-after.imag();
            request();return;
        }
        if(legacyLambdaMode()) {
            const auto b=legacyLambdaBox();
            if(!b.has(x,y))return;
            auto &v=state.cameras[2];
            const C before=legacyLambdaWorld(x,y);
            v.span=std::clamp(v.span*factor,1e-10,1e5);
            const C after=legacyLambdaWorld(x,y);
            v.x+=before.real()-after.real();v.y+=before.imag()-after.imag();
            request();return;
        }
        if (spinAtlas()) {
            const auto b=spinPlotBox();
            if (!b.has(x,y)) return;
            const double fx=std::clamp(double(x-b.x)/b.w,0.,1.);
            const double fy=std::clamp(double(y-b.y)/b.h,0.,1.);
            auto &t=state.spin;
            const double k=t.kMin+fx*(t.kMax-t.kMin),tau=t.tauMax-fy*(t.tauMax-t.tauMin);
            const double ks=std::clamp((t.kMax-t.kMin)*factor,1.000001e-6,20.);
            const double ts=std::clamp((t.tauMax-t.tauMin)*factor,1.000001e-6,2.);
            t.kMin=std::clamp(k-fx*ks,0.,20-ks);t.kMax=t.kMin+ks;
            t.tauMin=std::clamp(tau-(1-fy)*ts,0.,2-ts);t.tauMax=t.tauMin+ts;
            request();return;
        }
        if (sampleMode()) {state.quantum.zoom=std::clamp(state.quantum.zoom/factor,.4,8.0);request();return;}
        auto &v = state.cameras[state.plane];
        int mapW = state.family == 9 ? std::max(1, width / 3) : width;
        int mapX = state.family == 9 ? (x % mapW) : x;
        C before = world(v, mapX, y, mapW, canvasH);
        v.span = std::clamp(v.span * factor, 1e-10, 1e5);
        C after = world(v, mapX, y, mapW, canvasH);
        v.x += before.real() - after.real();
        v.y += before.imag() - after.imag();
        if (state.family == 9) state.cameras[1] = state.cameras[2] = v;
        request();
    }
    // WORKFLOW[WF04]: FeffA order controls now advance by one integer per notch;
    // native_control_updates_tests covers stepping and canonical no-ops (WF08).
    // General descriptor-driven steps/transforms remain pending.
    void wheel(int x, int y, int delta) {
        if (inCatalogue) {
            if(qualityMenu)return;
            selectEntry(selectedEntry - (delta > 0 ? 1 : -1));
            return;
        }
        if (y < canvasH) {
            zoom(x, y, std::pow(.8, delta / double(WHEEL_DELTA)));
            return;
        }
        for (auto s : sliders())
            if (s.box.has(x, y) && enabled(s.id)) {
                double step = s.id==100 ? .025 : directQqrhMode() ? (s.id==2 ? 16 : s.id==8 ? 1 : s.id==9 ? (state.generation==6 ? .025 : .1) : s.id==6 ? .005 : (s.id==3 || s.id==4) ? .025 : .01) :
                    connectedLambdaMode() ? (s.id==2 ? 16 : s.id==11 ? .1 : s.id>=8 ? 1 : s.id==6 ? .005 : (s.id==3 || s.id==4) ? .025 : .01) :
                    legacyLambdaMode() ? (s.id==2 ? 16 : s.id>=3 ? 1 : .01) :
                    masterMode() && labControls ? (s.id==0 ? 1 : s.id==2 ? 16 : s.id==6 ? .05 : s.id==8 ? .1 : .025) :
                    masterMode() ? (s.id==2 ? 16 : s.id==8 ? 1 : s.id==6 ? .005 : (s.id==3 || s.id==4) ? .025 : .01) :
                    riemannMode() ? (s.id==0 ? 1 : s.id==1 ? .02 : s.id==2 ? 16 :
                    s.id==5 ? .005 : s.id==8 ? .025 : .01) : projectMode() ? (s.id==2 ? 16 : s.id==5 ? .005 : s.id==8 ? .025 :
                    state.generation==1 && s.id==6 ? 2 : state.generation==1 && s.id==7 ? .25 :
                    state.generation==2 || (state.generation==3 && s.id==0) ? 1 :
                    state.generation==3 && s.id==1 ? .00001 : state.generation==5 ? .001 : .01) : spinMode() ? (s.id==2 || s.id==4 || s.id==10 || s.id==11 ? 1 :
                    s.id==9 ? .1 : s.id==8 ? .05 : s.id==3 ? .005 : .01) : sphereMode() ? (s.id==2 || s.id==11 ? 1 : s.id==8 ? .1 : s.id==7 ? .05 : s.id==0 ? .001 : .01) :
                    quantumMode() ? (s.id==2 || s.id==10 || s.id==11 ? 1 : s.id==9 ? .1 : s.id==8 ? .05 : .01) :
                    s.id == 10 ? 1 : s.id == 2 ? 16 : s.id == 5 ? .005 : s.id == 8 ? .025 : .01;
                if(qftFieldMode())step=s.id==2?1.:s.id==10?state.seed.imag():s.id==11?.05:s.id==100?.025:
                    s.id==6?.5:s.id==8?.05:s.id==9?.05:s.id==5?.002:s.id==7?.005:
                    s.id==12?.05:s.id==13?.05:s.id==14?.02:s.id==15?.05:.01;
                if((borelTenMode() && state.generation==168 && s.id==4) || (a48Mode() && s.id==4 && frk_extra::a48_aux_integer(state.generation-173)) || (gaugeMode() && s.id==4))step=1.;
                if(broadMode() && s.id==4 && frk_extra::broad_spec(state.generation-279).aux_integer)step=1.;
                if(feffAMode())step=native_control_updates::feff_wheel_step(state.generation,s.id,step);
                setValue(s.id, value(s.id) + delta / double(WHEEL_DELTA) * step);
                return;
            }
    }
    void rightClick(int x, int y) {
        if (inCatalogue)
            return;
        if (y >= canvasH || help)
            return;
        if(audioCacheBuilding) {notice("Wait for or cancel audio pre-render before inspecting.");return;}
        // A coalesced preview may depict the preceding input while a newer
        // state is pending. Never interpret that image using new coordinates.
        if (!currentFrame()) {
            notice("Wait for the current preview before selecting a point.");
            return;
        }
        if(qftFieldMode()) {
            if(!qft_prerender::sameScene(frame->state,state)) {
                notice("Wait for the current QFT field before selecting a point.");return;
            }
            const auto& shown=frame->state;
            const int mode=x>=width/2?1:0;
            const C label=qftmain::world(shown.cameras[0],x+.5,y+.5,width,canvasH);
            const auto sample=qft::portrait(label,mode,qftUiSettings(shown),shown.generation==5);
            orbitVisible=false;trailA.clear();trailB.clear();
            notice(std::string(mode?"ECHO":"ADAPTIVE")+(shown.qftTimeEnabled?" / shown t="+num(shown.qftTime,6):" / static")+" / label="+complexText(label)+" / endpoint="+complexText(sample.z)+
                " / |m_end|="+num(std::abs(sample.m),6)+" / min|den|="+num(sample.minDenominator,6)+
                " / exit="+(sample.escaped<0?std::string("none"):std::to_string(sample.escaped))+
                (shown.generation==5?" / sensitivity="+num(sample.logSensitivity,6):std::string{}));
            return;
        }
        // Cached visuals include the old picked point and trail. Invalidate
        // before any right-click inspection can change either one.
        if(audioCache.size())audioCacheClear(false);
        if(legacyLambdaMode()) {
            if(!legacyLambdaBox().has(x,y))return;
            const C lambda=legacyLambdaWorld(x,y);
            notice(std::string(connectedLambdaMode() ? "outer lambda=" : "lambda=")+complexText(lambda)+
                (connectedLambdaMode() ? " / inner eta="+complexText(state.alpha) : std::string{})+" / "+bkqrlambda::branchName(state.orbitMode)+
                " / "+bkqrlambda::couplingName(state.spectralOrder-1)+" / "+legacyMetricTitle(state.palette)+". The lambda map remains active.");
            return;
        }
        if(extraMode()) {
            if(!currentFrame() || frame->state.family!=25 ||
               frame->state.generation!=state.generation || frame->state.plane!=state.plane) {
                notice("Wait for the new fractal preview to finish before selecting an orbit.");return;
            }
            const C clicked=world(state.cameras[state.plane],x,y,width,canvasH);
            if(gaugeMode()) {
                picked=clicked;orbitVisible=false;refresh();
                const int mode=state.generation-221;
                const int depth=int(std::round(state.alpha.imag()));
                if(mode<=2) {
                    double logIntensity=0., opticalPhase=0.;
                    double a=2.,b=3.;
                    if(!gauge_new::branch_amplitudes(state.c,a,b)) {
                        notice("Invalid encoded branch amplitudes; optical field is indeterminate.");return;
                    }
                    if(gauge_new::optical(clicked,depth,logIntensity,opticalPhase,a,b,state.seed)) {
                        if(mode==1)logIntensity+=std::log(10.)*state.alpha.real()-std::log(4.)*depth;
                        notice(std::string(mode==1 ? "Raw" : "Normalized")+" ln(intensity)="+num(logIntensity,6)+
                            " / optical phase="+num(opticalPhase,5)+" rad / N="+std::to_string(depth));
                    } else {
                        notice("Optical product is zero or numerically indeterminate at this point; phase undefined.");
                    }
                } else {
                    frk_extra::Params q;q.lambda=state.alpha.real();q.auxiliary=state.alpha.imag();
                    q.gauge_controls=true;q.julia_c=state.c;q.gauge_phase=state.seed;
                    q.iterations=state.iterations;q.julia=true;
                    const auto result=frk_extra::evaluate(state.generation+17,clicked,q);
                    std::string detail=result.cutoff ? std::string("numerically indeterminate") :
                        result.pole ? std::string("undefined") :
                        std::string("field score=")+num(result.value,6);
                    if(!result.cutoff && !result.pole && mode==5)
                        detail+=result.trap>0. ? " / log10(cylinder mass q)="+num(std::log10(result.trap),6) : " / q=0 outside support";
                    if(!result.cutoff && !result.pole && (mode==6 || mode==7))
                        detail+=" / retained depth="+std::to_string(result.iterations);
                    notice("Finite N="+std::to_string(depth)+" / "+detail);
                }
                return;
            }
            if(hilbertField()) {
                hilbertPicked=clicked;hilbertInspectorVisible=true;picked=clicked;orbitVisible=false;refresh();
                const auto& model=qqrh_hilbert::cached(state.alpha.real());
                notice("z="+complexText(clicked)+" / overlap="+num(model.coherence(clicked),7)+
                    " / angle="+num(model.projective_distance(clicked),5)+" rad / g="+
                    num(model.projective_metric(clicked),6));return;
            }
            if(state.plane==0 && state.generation==153) {
                picked=clicked;orbitVisible=false;refresh();
                frk_extra::Params q;q.lambda=state.alpha.real();q.auxiliary=((state.generation==168 || state.generation==172 || a48Mode()) ? state.alpha.imag() : .1);q.julia_c=state.c;
                q.julia=false;q.iterations=state.iterations;
                const auto orbit=frk_extra::evaluate(state.generation+17,picked,q);
                notice("Complex tau="+complexText(clicked)+" / steps="+std::to_string(orbit.iterations)+
                    " / real tau slider selects the dynamical plane.");
            } else if(a48Mode() && state.plane==0 && frk_extra::a48_dual(state.generation-173) && !frk_extra::a48_uses_c(state.generation-173)) {
                picked=clicked;orbitVisible=false;refresh();
                frk_extra::Params q;q.lambda=state.alpha.real();q.auxiliary=state.alpha.imag();q.julia_c=state.c;
                q.julia=false;q.iterations=state.iterations;
                const auto orbit=frk_extra::evaluate(state.generation+17,picked,q);
                notice("Complex model parameter="+complexText(clicked)+" / steps="+std::to_string(orbit.iterations)+
                    " / select the real parameter slider for the starting-state view.");
            } else if(state.plane==0 && !frk_extra::seed_at_pixel(state.generation+17)) {
                state.c=clicked;state.preset=-1;changePlane(1);
                notice("Selected c="+complexText(state.c)+" / opening Julia basin.");
            } else {
                picked=clicked;orbitVisible=!(twentyMode() || fortyMode() || sixtyMode() || eightyMode() || nseNewMode() || feffAMode() || jetExtraMode() || aTenMode() || borelTenMode() || a48Mode() || nseBTenMode() || nseBNextMode() || torusCrossMode() || identity20Mode() || broadMode());refresh();
                frk_extra::Params q;q.lambda=state.alpha.real();q.auxiliary=((state.generation==168 || state.generation==172 || a48Mode() || nseBTenMode() || nseBNextMode() || torusCrossMode() || identity20Mode() || broadMode()) ? state.alpha.imag() : .1);q.julia_c=state.c;q.gauge_phase=state.seed;
                q.julia=(state.plane==1);q.iterations=state.iterations;
                const auto orbit=frk_extra::evaluate(state.generation+17,picked,q);
                if(twentyMode() || fortyMode() || sixtyMode() || eightyMode() || nseNewMode() || feffAMode() || jetExtraMode() || aTenMode() || borelTenMode() || a48Mode() || nseBTenMode() || nseBNextMode() || torusCrossMode() || identity20Mode() || broadMode()) {
                    notice("Finite evaluation: steps="+std::to_string(orbit.iterations)+
                        " / "+(orbit.pole?"singular or undefined":orbit.cutoff?"numerical cutoff / indeterminate":orbit.field?"finite itinerary field":orbit.converged?(broadMode()?"finite near-return or numerical convergence":"numerical convergence"):orbit.escaped?"finite threshold crossed":"unresolved")+
                        " / trajectory hidden: full-state trace unavailable");
                } else if(structuralMode()) {
                    const bool noTrace=state.generation-25<4;
                    notice("Finite evaluation: steps="+std::to_string(orbit.iterations)+
                        " / "+(orbit.pole?"singular or undefined":orbit.converged?"numerical convergence":orbit.escaped?"finite threshold crossed":"unresolved")+
                        (noTrace?" / trajectory hidden: full state required":" / stateless orbit displayed"));
                } else notice("Orbit start="+complexText(picked)+" / steps="+std::to_string(orbit.iterations)+
                       " / "+(orbit.pole?"singular or undefined":orbit.converged?"approximate root reached":orbit.escaped?"finite threshold crossed":"unresolved")+
                       " / endpoint="+complexText(orbit.final_z));
            }
            return;
        }
        if(directQqrhMode()) {
            if(!diagnostic.qqrhDirectModel || !diagnostic.qqrhDirectModel->validModel) {
                notice("Model unavailable: "+(diagnostic.qqrhDirectModel ? diagnostic.qqrhDirectModel->statusText : std::string("missing model")));
                return;
            }
            if(!currentFrame() || frame->state.family!=24 || frame->state.generation!=state.generation || frame->state.plane!=state.plane) {
                notice("Wait for the current direct QQRH preview before selecting a parameter or orbit.");return;
            }
            const C clicked=world(state.cameras[state.plane],x,y,width,canvasH);
            if(state.plane==0) {
                if(!std::isfinite(clicked.real()) || !std::isfinite(clicked.imag()) || std::abs(clicked)>1e6) {
                    notice("Choose a finite parameter with |c| <= 1000000.");return;
                }
                state.c=clicked;state.preset=-1;changePlane(1);
                notice("Selected c="+complexText(state.c)+"; fixed eta="+complexText(state.alpha)+". Julia opened; C / B returns to the seeded c portrait.");
            } else {
                picked=clicked;orbitVisible=true;refresh();
                const auto result=diagnostic.qqrhDirectModel->orbit(picked,state.c,state.iterations);
                notice("z="+complexText(picked)+" / "+masterOrbitSummary(result)+
                    " / steps="+std::to_string(result.iterations)+" / endpoint="+complexText(result.endpoint)+". Save orbit exports the finite trace.");
            }
            return;
        }
        if(masterMode()) {
            if(!diagnostic.masterModel || !diagnostic.masterModel->validModel) {
                notice("Model unavailable: "+(diagnostic.masterModel ? diagnostic.masterModel->statusText : std::string("missing model")));
                return;
            }
            if(!currentFrame() || frame->state.family!=20 || frame->state.generation!=state.generation || frame->state.plane!=state.plane) {
                notice("Wait for the current candidate preview before selecting a parameter or orbit.");return;
            }
            const C clicked=world(state.cameras[state.plane],x,y,width,canvasH);
            if(state.plane==0) {
                if(!std::isfinite(clicked.real()) || !std::isfinite(clicked.imag()) || std::abs(clicked)>1e6) {
                    notice("Choose a finite parameter with |c| <= 1000000.");return;
                }
                state.c=clicked;state.preset=-1;
                changePlane(1);
                notice("Selected c="+complexText(state.c)+". Julia opened; C / B: c portrait; A: lambda plane.");
            } else if(state.plane==2) {
                if(!std::isfinite(clicked.real()) || !std::isfinite(clicked.imag()) || std::abs(clicked)>1e6) {
                    notice("Choose a finite complex lambda with |lambda| <= 1000000.");return;
                }
                state.alpha=clicked;state.preset=-1;
                changePlane(1);
                const auto result=diagnostic.masterModel->orbitAtLambda(C{},state.c,state.alpha,state.iterations);
                notice("Selected lambda="+complexText(state.alpha)+"; c="+complexText(state.c)+" / seed 0: "+masterOrbitSummary(result)+". A: lambda plane.");
            } else {
                picked=clicked;orbitVisible=true;refresh();
                const auto result=diagnostic.masterModel->orbitAtLambda(masterPhysicalPicked(),state.c,state.alpha,state.iterations);
                notice("chart="+complexText(picked)+" / z="+complexText(masterPhysicalPicked())+" / "+masterOrbitSummary(result)+
                    " / steps="+std::to_string(result.iterations)+" / endpoint="+complexText(result.endpoint)+". Save orbit exports the finite trace.");
            }
            return;
        }
        if(tripleMode()) {
            if(!diagnostic.tripleModel || !diagnostic.tripleModel->validModel) {
                notice("Model unavailable: "+(diagnostic.tripleModel ? diagnostic.tripleModel->statusText : std::string("missing model")));
                return;
            }
            if(!currentFrame() || frame->state.family!=19 || frame->state.generation!=state.generation || frame->state.plane!=state.plane) {
                notice("Wait for the current moment preview before selecting a parameter or orbit.");return;
            }
            const C clicked=world(state.cameras[state.plane],x,y,width,canvasH);
            if(state.plane==0) {
                if(!std::isfinite(clicked.real()) || !std::isfinite(clicked.imag()) || std::abs(clicked)>1e6) {
                    notice("Choose a finite moment parameter with |c| <= 1000000.");return;
                }
                state.c=clicked;state.preset=-1;
                changePlane(1);
                notice("Selected c="+complexText(state.c)+". Julia plane opened; C / B returns to the atlas.");
            } else {
                picked=clicked;orbitVisible=true;refresh();
                const auto result=diagnostic.tripleModel->orbit(picked,state.c,state.iterations);
                const std::string endpoint=result.atInfinity ? "infinity" : result.endpointRepresentable ? complexText(result.endpoint) : "finite projective point";
                notice("z="+complexText(picked)+" / "+momenttriple::statusName(result.status)+
                    " / steps="+std::to_string(result.iterations)+" / endpoint="+endpoint+". Save orbit exports the finite trace.");
            }
            return;
        }
        if(quotientMode()) {
            if(!diagnostic.quotientModel || !diagnostic.quotientModel->validModel) {
                notice("Model unavailable: "+(diagnostic.quotientModel ? diagnostic.quotientModel->statusText : std::string("missing model")));
                return;
            }
            if(!currentFrame() || frame->state.family!=18 || frame->state.plane!=state.plane) {
                notice("Wait for the current quotient preview before selecting a parameter or orbit.");return;
            }
            const C clicked=world(state.cameras[state.plane],x,y,width,canvasH);
            if(state.plane==0) {
                if(!std::isfinite(clicked.real()) || !std::isfinite(clicked.imag()) || std::abs(clicked)>1e6) {
                    notice("Choose a finite quotient parameter with |c| <= 1000000.");return;
                }
                state.c=clicked;state.preset=-1;
                changePlane(1);
                notice("Selected c="+complexText(state.c)+". Julia plane opened; C / B returns to the atlas.");
            } else {
                picked=clicked;orbitVisible=true;refresh();
                const auto result=diagnostic.quotientModel->orbit(picked,state.c,state.iterations);
                const std::string endpoint=result.atInfinity ? "infinity" : result.endpointRepresentable ? complexText(result.endpoint) : "finite projective point";
                notice("z="+complexText(picked)+" / "+momentquotient::statusName(result.status)+
                    " / steps="+std::to_string(result.iterations)+" / endpoint="+endpoint+". Save orbit exports the finite trace.");
            }
            return;
        }
        if(cubicMode()) {
            if(!diagnostic.cubicModel || !diagnostic.cubicModel->validModel) {
                notice("Model unavailable: "+(diagnostic.cubicModel ? diagnostic.cubicModel->statusText : std::string("missing model")));
                return;
            }
            if(!currentFrame() || frame->state.family!=17 || frame->state.plane!=state.plane) {
                notice("Wait for the current cubic preview before selecting a parameter or orbit.");return;
            }
            const C clicked=world(state.cameras[state.plane],x,y,width,canvasH);
            if(state.plane==0) {
                if(!std::isfinite(clicked.real()) || !std::isfinite(clicked.imag()) || std::abs(clicked)>1e6) {
                    notice("Choose a finite cubic parameter with |c| <= 1000000.");return;
                }
                state.c=clicked;state.preset=-1;
                changePlane(1);
                notice("Selected c="+complexText(state.c)+". Julia plane opened; C / B returns to the atlas.");
            } else {
                picked=clicked;orbitVisible=true;refresh();
                const auto result=diagnostic.cubicModel->orbit(picked,state.c,state.iterations);
                notice("z="+complexText(picked)+" / "+momentcubic::statusName(result.status)+
                    " / steps="+std::to_string(result.iterations)+". Save orbit exports this finite trace.");
            }
            return;
        }
        if(riemannMode() && (!diagnostic.riemannModel || !diagnostic.riemannModel->validModel)) {
            notice("Model unavailable: "+(diagnostic.riemannModel ? diagnostic.riemannModel->statusText : std::string("missing model")));
            return;
        }
        if(projectMode() && (!diagnostic.projectModel || !diagnostic.projectModel->validModel)) {
            notice("Model unavailable: "+(diagnostic.projectModel ? diagnostic.projectModel->statusText : std::string("missing model")));
            return;
        }
        if (spinMode()) {
            if (spinAtlas()) {
                if (!currentFrame()) {
                    notice("Wait for the current atlas preview before selecting a parameter.");return;
                }
                const auto b=spinPlotBox();
                if (!b.has(x,y)) return;
                state.spin.twist=state.spin.kMin+std::clamp(double(x-b.x)/b.w,0.,1.)*(state.spin.kMax-state.spin.kMin);
                state.spin.damping=state.spin.tauMax-std::clamp(double(y-b.y)/b.h,0.,1.)*(state.spin.tauMax-state.spin.tauMin);
                state.preset=-1;
                refresh();request();
                notice("Selected k="+num(state.spin.twist,6)+", tau="+num(state.spin.damping,6)+". E explores its sphere; B returns here.");
            } else notice(state.generation==3 ? "Drag rotates trajectories. B returns to the parameter atlas; N changes initial points."
                                               : "Drag rotates trajectories. E/B adjusts sample count; N changes initial points.");
            return;
        }
        if (sphereMode()) {notice("Drag rotates the cached sample; N draws a new reproducible sample. A shows both hemispheres.");return;}
        if (quantumMode()) {notice("Drag rotates the histories; N draws a new reproducible sample. A compares the ensemble mean.");return;}
        if (state.family == 9) {
            int pw = std::max(1, width / 3), local = x % pw;
            picked = world(state.cameras[0], local, y, pw, canvasH);
            auto e = grh_observable::evaluate(picked.real(), picked.imag());
            if (e.valid)
                notice("a=" + num(e.a, 6) + "   r=" + num(e.r, 9) + "   C=" + complexText(e.observable) +
                       "   symmetry error=" + num(e.symmetryError, 3));
            else
                notice("Observable outside validated numerical window at x=" + num(picked.real(), 4) +
                       ", y=" + num(picked.imag(), 4));
            return;
        }
        picked = world(state.cameras[state.plane], x, y, width, canvasH);
        if (state.family == 11 && state.plane == 0) {
            state.seed = picked;
            state.preset = -1;
        }
        if (state.plane == 1)
            state.c = picked;
        if (state.plane == 2)
            state.alpha = picked;
        if (state.plane)
            state.preset = -1;
        orbitVisible = true;
        refresh();
        if (state.plane)
            request();
        else
            InvalidateRect(window, nullptr, FALSE);
        if (state.family == 11 && state.plane == 0) {
            notice("Orbit traced; parameter seed = " + complexText(picked) + ". C / A opens its parameter slice.");
            return;
        }
        notice(state.plane ? "Parameter selected. E / Explore point opens its dynamical plane."
                           : "Orbit traced from z = " + complexText(picked) +
                                 ". Save orbit exports homogeneous coordinates.");
    }
    void key(WPARAM k) {
        bool ctrl = GetKeyState(VK_CONTROL) < 0;
        if(k==VK_F9){toggleRenderMode();return;}
        if(k==VK_F10){toggleVisualSound();return;}
        if(k==VK_F6){testVisualSound();return;}
        if (inCatalogue) {
            if(qualityMenu) {
                if(k==VK_ESCAPE || k==VK_RETURN || k=='Q')qualityMenu=false;
                else if(k==VK_UP || k==VK_DOWN)qualityFocus=1-qualityFocus;
                else if(k==VK_LEFT)changeQuality(qualityFocus,-1);
                else if(k==VK_RIGHT)changeQuality(qualityFocus,1);
                else if(k=='R')outputQuality=output_quality::Settings{};
                InvalidateRect(window,nullptr,FALSE);return;
            }
            if(k=='Q' && !ctrl){qualityMenu=true;qualityFocus=0;InvalidateRect(window,nullptr,FALSE);return;}
            if (k == VK_UP)
                selectEntry(selectedEntry - 1);
            else if (k == VK_DOWN)
                selectEntry(selectedEntry + 1);
            else if (k == VK_HOME)
                selectEntry(0);
            else if (k == VK_END)
                selectEntry(int(entries.size()) - 1);
            else if (k == VK_PRIOR)
                selectEntry(selectedEntry - visibleEntries());
            else if (k == VK_NEXT)
                selectEntry(selectedEntry + visibleEntries());
            else if (k == VK_RETURN)
                openEntry();
            else if (k == 'O' && ctrl)
                viewDialog(false);
            else if (k == VK_F11)
                toggleFullscreen();
            else if (k == VK_ESCAPE && full)
                toggleFullscreen();
            return;
        }
        if(qftFieldMode()){qftKey(k,ctrl);return;}
        if(k=='U' && !ctrl) {audioPanel=!audioPanel;InvalidateRect(window,nullptr,FALSE);return;}
        if (k == VK_TAB) {
            showCatalogue();
            return;
        }
        if (k >= '1' && k <= '4') {
            if(masterMode() && labControls) {applyLabPreset(int(k-'1'));return;}
            preset(state, int(k - '1'));
            orbitVisible = false;
            refresh();
            request();
            return;
        }
        if(connectedLambdaMode()) {
            if(k=='F')return;
            if(k=='B' || k=='C' || k=='K') {
                if(k=='B')state.orbitMode=(state.orbitMode+1)%3;
                else if(k=='C')state.spectralOrder=state.spectralOrder%3+1;
                else state.method=(state.method+1)%3;
                state.preset=-1;refresh();request();return;
            }
        }
        if(legacyLambdaMode()) {
            if(k=='F') {setValue(4,(state.method+1)%5);return;}
            if(k=='B') {setValue(5,(state.orbitMode+1)%3);return;}
            if(k=='C') {setValue(6,state.spectralOrder%3);return;}
            if(k=='P' || k=='M') {state.palette=(state.palette+1)%9;request();return;}
            if(k=='A' || k=='J' || k=='E')return;
        }
        if (sampleMode()) {
            if (k=='N') {newSampleHistory();return;}
            if (k==VK_LEFT || k==VK_RIGHT || k==VK_UP || k==VK_DOWN) {
                if (spinAtlas()) {
                    const double dx=(k==VK_LEFT ? -.08 : k==VK_RIGHT ? .08 : 0)*(state.spin.kMax-state.spin.kMin);
                    const double dy=(k==VK_DOWN ? -.08 : k==VK_UP ? .08 : 0)*(state.spin.tauMax-state.spin.tauMin);
                    panSpinAtlas(dx,dy);return;
                }
                if(k==VK_LEFT || k==VK_RIGHT) state.quantum.yaw=std::remainder(state.quantum.yaw+(k==VK_LEFT ? -.1:.1),2*pi);
                else state.quantum.pitch=std::clamp(state.quantum.pitch+(k==VK_UP ? .1:-.1),-pi/2,pi/2);
                request();return;
            }
        }
        if(directQqrhMode()) {
            if(k=='A' || k=='F' || k=='M')return;
            if(k=='K') {state.method=(state.method+1)%3;state.preset=-1;refresh();request();return;}
        }
        if(extraMode() && k=='P') {
            state.palette=(state.palette+1)%3;state.preset=-1;request();return;
        }
        if(hilbertField() && k=='I') {
            hilbertInspectorVisible=!hilbertInspectorVisible;
            InvalidateRect(window,nullptr,FALSE);return;
        }
        if(masterMode()) {
            if(k=='V') {toggleLabControls();return;}
            if(k=='T') {cycleFocusBank();return;}
            if(k=='F') {cycleLab(0);return;}
            if(k=='D') {cycleLab(1);return;}
            if(k=='I') {cycleLab(2);return;}
        }
        if(masterMode() || directQqrhMode()) {
            if(k=='K') {state.spectralOrder=state.spectralOrder%3+1;state.preset=-1;refresh();request();return;}
            if(k=='P') {state.palette=(state.palette+1)%3;request(true);return;}
            if(k==VK_OEM_4 || k==VK_OEM_6) {
                state.hue=std::fmod(state.hue+(k==VK_OEM_4 ? -.025 : .025)+1.,1.);
                request(true);return;
            }
            if(k==VK_OEM_COMMA || k==VK_OEM_PERIOD) {
                state.bands=std::clamp(state.bands+(k==VK_OEM_COMMA ? -.05 : .05),.2,3.);
                request(true);notice("Band frequency="+num(state.bands,2)+". Comma / period adjusts the colour bands.");return;
            }
        }
        if((aTenMode() || borelTenMode() || a48Mode() || nseBTenMode() || nseBNextMode()) && (k=='J' || k=='C')) {
            changePlane(k=='J' ? 1 : 0);return;
        }
        if((aTenMode() || borelTenMode() || a48Mode() || nseBTenMode() || nseBNextMode()) && k=='B' && !frk_extra::seed_at_pixel(state.generation+17)) {
            changePlane(0);return;
        }
        switch (k) {
        case 'J':
            if(directAtlasMode()) changePlane(1);
            else if (state.family != 9) changePlane(0);
            break;
        case 'C':
            if(directAtlasMode()) changePlane(0);
            else if (state.family != 9) changePlane(1);
            break;
        case 'A':
            if (state.family != 9) changePlane(2);
            break;
        case 'E':
            explore();
            break;
        case 'B':
            goBack();
            break;
        case 'R':
            if (GetKeyState(VK_SHIFT) < 0) {
                state = defaults(state.family, state.generation);
                orbitVisible = false; backValid = false; refresh(); request();
            } else resetCamera();
            break;
        case 'H':
            help = !help;
            InvalidateRect(window, nullptr, FALSE);
            break;
        case 'S':
            if (ctrl)
                viewDialog(true);
            else if (GetKeyState(VK_SHIFT) < 0)
                saveHQ();
            else
                saveBmp();
            break;
        case 'O':
            if (ctrl)
                viewDialog(false);
            else if (GetKeyState(VK_SHIFT) < 0)
                saveOrbit();
            break;
        case VK_F11:
            toggleFullscreen();
            break;
        case VK_ESCAPE:
            if (hqBusy) {
                ++exportGeneration;
                notice("Cancelling HQ...");
            } else if (help) {
                help = false;
                InvalidateRect(window, nullptr, FALSE);
            } else if (full)
                toggleFullscreen();
            else
                showCatalogue();
            break;
        case VK_ADD:
        case VK_OEM_PLUS:
            zoom(width / 2, canvasH / 2, .8);
            break;
        case VK_SUBTRACT:
        case VK_OEM_MINUS:
            zoom(width / 2, canvasH / 2, 1.25);
            break;
        case VK_LEFT:
            state.cameras[state.plane].x -= state.cameras[state.plane].span * .08;
            request();
            break;
        case VK_RIGHT:
            state.cameras[state.plane].x += state.cameras[state.plane].span * .08;
            request();
            break;
        case VK_UP:
            state.cameras[state.plane].y += state.cameras[state.plane].span * .08;
            request();
            break;
        case VK_DOWN:
            state.cameras[state.plane].y -= state.cameras[state.plane].span * .08;
            request();
            break;
        case VK_HOME:
            resetCamera();
            break;
        }
    }
    void captureClient(const fs::path &path) {
        HDC dc = GetDC(window), mem = CreateCompatibleDC(dc);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = 40;
        bi.bmiHeader.biWidth = width;
        bi.bmiHeader.biHeight = -height;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        void *pixels = nullptr;
        HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &pixels, nullptr, 0);
        auto old = SelectObject(mem, b);
        gpuPaintCapture=true;
        paint(mem);
        gpuPaintCapture=false;
        GdiFlush();
        std::vector<uint32_t> data(size_t(width) * height);
        std::memcpy(data.data(), pixels, data.size() * 4);
        writeBmp(path, data, width, height);
        SelectObject(mem, old);
        DeleteObject(b);
        DeleteDC(mem);
        ReleaseDC(window, dc);
        if(audioCacheGpu)InvalidateRect(window,nullptr,FALSE);
    }
    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT p;
            HDC dc = BeginPaint(window, &p);
            paint(dc);
            EndPaint(window, &p);
            return 0;
        }
        case WM_SIZE:
            if (wp != SIZE_MINIMIZED) {
                width = LOWORD(lp);
                height = HIWORD(lp);
                canvasH = std::max(sc(120), height - sc(390 + panelExtra()));
                if (inCatalogue) {
                    catalogueScroll =
                        std::clamp(catalogueScroll, 0, std::max(0, int(entries.size()) - visibleEntries()));
                    if (selectedEntry >= catalogueScroll + visibleEntries())
                        catalogueScroll = selectedEntry - visibleEntries() + 1;
                }
                request();
            }
            return 0;
        case WM_GETMINMAXINFO: {
            auto p = reinterpret_cast<MINMAXINFO *>(lp);
            p->ptMinTrackSize = {sc(1000), sc(qftFieldMode()?730:645)};
            return 0;
        }
        case WM_LBUTTONDBLCLK:
            if(qualitySuppressDouble){qualitySuppressDouble=false;return 0;}
            if (inCatalogue)
                catalogueClick(GET_X_LPARAM(lp), GET_Y_LPARAM(lp), true);
            return 0;
        case WM_LBUTTONDOWN:
            qualitySuppressDouble=false;
            click(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
            return 0;
        case WM_MOUSEMOVE:
            if(visualSoundFxDragging>=0)visualSoundFxAt(visualSoundFxDragging,GET_X_LPARAM(lp));
            else if(visualSoundVolumeDragging)visualSoundVolumeAt(GET_X_LPARAM(lp));
            else if(audioDrag>=0)audioControlAt(audioDrag,GET_X_LPARAM(lp));
            else if (active >= 0)
                moveSlider(GET_X_LPARAM(lp));
            else if (dragging) {
                if (spinAtlas()) {
                    state.spin.kMin=dragSpin.kMin;state.spin.kMax=dragSpin.kMax;
                    state.spin.tauMin=dragSpin.tauMin;state.spin.tauMax=dragSpin.tauMax;
                    panSpinAtlas(-(GET_X_LPARAM(lp)-dragX)*(dragSpin.kMax-dragSpin.kMin)/dragSpinPlot.w,
                                  (GET_Y_LPARAM(lp)-dragY)*(dragSpin.tauMax-dragSpin.tauMin)/dragSpinPlot.h);
                    return 0;
                }
                if(legacyLambdaMode()) {
                    const auto b=legacyLambdaBox();
                    auto &cam=state.cameras[2];
                    cam.x=dragCamera.x-(GET_X_LPARAM(lp)-dragX)*dragCamera.span/b.w;
                    cam.y=dragCamera.y+(GET_Y_LPARAM(lp)-dragY)*dragCamera.span/b.h;
                    request();return 0;
                }
                if (sampleMode()) {
                    state.quantum.yaw=std::remainder(dragCamera.x+(GET_X_LPARAM(lp)-dragX)*pi/std::max(100,width),2*pi);
                    state.quantum.pitch=std::clamp(dragCamera.y+(GET_Y_LPARAM(lp)-dragY)*pi/std::max(100,canvasH),-pi/2,pi/2);
                    request();return 0;
                }
                auto &c = state.cameras[state.plane];
                int mapW = qftFieldMode()?std::max(1,width/2):state.family == 9 ? std::max(1, width / 3) : width;
                c.x = dragCamera.x - (GET_X_LPARAM(lp) - dragX) * dragCamera.span / mapW;
                c.y = dragCamera.y + (GET_Y_LPARAM(lp) - dragY) * dragCamera.span / mapW;
                if (state.family == 9) state.cameras[1] = state.cameras[2] = c;
                request();
            }
            return 0;
        case WM_LBUTTONUP:
            visualSoundFxDragging=-1;
            visualSoundVolumeDragging=false;
            audioDrag=-1;
            active = -1;
            dragging = false;
            ReleaseCapture();
            finishInteraction();
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        case WM_CAPTURECHANGED: {
            const bool wasInteracting=active>=0 || dragging;
            visualSoundFxDragging=-1;
            visualSoundVolumeDragging=false;
            audioDrag=-1;
            active = -1;
            dragging = false;
            if(wasInteracting)finishInteraction();
            return 0;
        }
        case WM_RBUTTONDOWN:
            if(!inCatalogue && audioPanel && audioPanelBox().has(GET_X_LPARAM(lp),GET_Y_LPARAM(lp)))return 0;
            rightClick(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
            return 0;
        case WM_MOUSEWHEEL: {
            POINT p{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            ScreenToClient(window, &p);
            if(visualSoundFxOpen && visualSoundFxPanelBox().has(p.x,p.y)){
                const int ticks=GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA;
                for(int i=0;i<4;++i)if(visualSoundFxRowBox(i).has(p.x,p.y)){
                    if(ticks){
                        const auto& controls=visualSoundPageUnits();
                        setVisualSoundFx(i,double(controls[static_cast<std::size_t>(i)])+.04*ticks);
                    }
                    break;
                }
                return 0;
            }
            if(visualSoundVolumeBox().has(p.x,p.y)){
                const int ticks=GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA;
                if(ticks)setVisualSoundVolume(double(visualSoundVolume)+.05*ticks);
                return 0;
            }
            if(!inCatalogue && audioPanel && audioPanelBox().has(p.x,p.y))return 0;
            wheelInput=true;
            try {wheel(p.x, p.y, GET_WHEEL_DELTA_WPARAM(wp));}
            catch(...) {wheelInput=false;throw;}
            wheelInput=false;
            return 0;
        }
        case WM_TIMER:
            if(wp==QFT_TIME_TIMER) {qftTimeTick();return 0;}
            if(wp==INTERACTION_TIMER) {interactionTick();return 0;}
            if(wp==AUDIO_TIMER) {audioTick();return 0;}
            if(wp==BATCH_TIMER) {
                try {batchPoll();}
                catch(...) {audioCacheClear(true);notice("Parallel prerender failed; returned to CPU rendering.");}
                return 0;
            }
            break;
        case WM_SYSKEYDOWN:
            // Windows treats F10 as a system key on some keyboard layouts.
            if(wp==VK_F10){if(!(lp&(LPARAM(1)<<30)))toggleVisualSound();return 0;}
            break;
        case WM_SYSKEYUP:
            if(wp==VK_F10)return 0;
            break;
        case WM_KEYDOWN:
            if((wp==VK_F9 || wp==VK_F10) && (lp&(LPARAM(1)<<30)))return 0;
            key(wp);
            return 0;
        case FRAME: {
            std::unique_ptr<Frame> f(reinterpret_cast<Frame *>(lp));
            if(qftCacheBuilding && f->generation==qftCacheExpectedGeneration) {
                qftCacheAccept(std::move(f));return 0;
            }
            if (f->generation == generation.load()) {
                if(audioCacheBuilding && f->generation==audioCacheExpectedGeneration &&
                   f->stateRevision==audioCacheExpectedRevision && f->stride==1) {
                    const bool gpu=f->backend.rfind("Direct3D 11",0)==0;
                    if(audioCacheBackendSet && gpu!=audioCacheBackendGpu) {
                        audioCacheClear(true);notice("Audio cache cancelled: rendering backend changed.");return 0;
                    }
                    audioCacheBackendSet=true;audioCacheBackendGpu=gpu;
                    // Publish the completed worker frame by shared ownership.
                    // The cache and view share immutable pixels while the UI
                    // alone updates presentation revision/timing metadata.
                    std::shared_ptr<Frame> shown;
                    try {shown=std::shared_ptr<Frame>(std::move(f));}
                    catch(const std::bad_alloc&) {
                        audioCacheClear(true);notice("Audio cache cancelled: insufficient memory.");return 0;
                    }
                    const auto i=audioCacheNext;
                    if(audioCacheGpu)shown->sonicSignature=visual_sonification::capture(shown->pixels,shown->w,shown->h);
                    const bool accepted=audioCacheGpu ?
                        audioCache.putMetadata(i,shown,audioCacheExpectedGeneration,audioCacheExpectedRevision) :
                        audioCache.put(i,shown,audioCacheExpectedGeneration,audioCacheExpectedRevision);
                    if(!accepted) {
                        audioCacheClear(true);notice("Audio cache cancelled: frame or memory limit mismatch.");return 0;
                    }
                    if(audioCacheGpu && !gpuFrameCache.upload(i,shown->pixels.data())) {
                        audioCacheClear(true);notice("GPU cache upload failed; returned to CPU rendering.");return 0;
                    }
                    if(audioCacheGpu && frame && frame!=shown)std::vector<std::uint32_t>().swap(frame->pixels);
                    backend=shown->backend;frame=std::move(shown);audioCacheDisplayed=i;
                    ++audioCacheNext;
                    if(audioCacheNext==audioCache.size()) {
                        audioCacheBuilding=false;audioRenderOutstanding=false;
                        if(audioCacheGpu && !gpuFrameCache.show(i)) {
                            audioCacheClear(false);request();notice("GPU cache presentation failed; returned to CPU rendering.");return 0;
                        }
                        if(audioCacheGpu)SetTimer(window,AUDIO_TIMER,16,nullptr);
                        notice(std::string(audioCacheGpu?"GPU":"Audio")+" cache ready: "+std::to_string(audioCache.size())+" frames. Press UNLOCK to clear.");
                    } else {
                        audioCacheSchedule();
                        if(audioCacheBuilding)notice("Building audio frames "+std::to_string(audioCacheNext)+" / "+std::to_string(audioCache.size())+".");
                    }
                    InvalidateRect(window,nullptr,FALSE);return 0;
                }
                backend = f->backend;
                frame = std::move(f);
                if(currentFrame() && frame->stride==1 && frame->state.family==20) {
                    fullOrbitState=frame->state;
                    fullOrbitWidth=frame->targetW;fullOrbitHeight=frame->targetH;
                }
                InvalidateRect(window, nullptr, FALSE);
                if (!options.uiSmoke.empty() && currentFrame() && frame->stride == 1) {
                    UpdateWindow(window);
                    captureClient(options.uiSmoke);
                    std::cout << "UI_SMOKE_PASS=" << utf8(options.uiSmoke.wstring()) << std::endl;
                    PostMessageW(window, WM_CLOSE, 0, 0);
                }
            }
            return 0;
        }
        case RENDER_DONE:
            if(static_cast<uint64_t>(wp)==generation.load())audioRenderOutstanding=false;
            if(qftCacheBuilding && static_cast<uint64_t>(wp)==qftCacheExpectedGeneration) {
                qftCacheClear(true);
                notice("QFT prerender cancelled: a full frame did not complete.");
            }
            if(audioCacheBuilding && !audioCacheBatch && static_cast<uint64_t>(wp)==audioCacheExpectedGeneration) {
                audioCacheClear(true);
                notice("Audio cache cancelled: a full frame did not complete.");
            }
            if(previewInFlight && previewGeneration==static_cast<uint64_t>(wp)) {
                previewInFlight=false;
                interactionTick();
            }
            return 0;
        case GPU_READY:
            notice(wp?"GPU shaders ready. The selected backend can now use them.":
                "GPU preparation failed. CPU rendering remains available.");
            if(wp&&!options.cpu&&!rhPreferCpu(options,state)&&!inCatalogue&&!audioCacheBuilding&&!qftCache.size())request();
            return 0;
        case NSE_B_GPU_READY:
            // Compilation is serialized. On a stale completion request the
            // current candidate so its own compilation can start, unless a
            // prerender is active. Never replace an in-progress cache.
            if(nseBTenMode() && !inCatalogue) {
                const bool matching=int(wp)==state.generation-228;
                if(matching)notice(lp?"NSE-B shader compiled; experimental preview checks enabled.":
                    "NSE-B shader compile failed; CPU rendering remains available.");
                if(!audioCacheBuilding && !audioCache.size() && state.generation<237 && (!matching || lp))request();
            }
            return 0;
        case NOTICE: {
            std::unique_ptr<std::string> s(reinterpret_cast<std::string *>(lp));
            if (wp == 1)
                hqBusy = false;
            notice(*s);
            return 0;
        }
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY: {
            visualSoundOutput.stop();visualSoundEnabled=false;
            KillTimer(window,QFT_TIME_TIMER);qftPlaying=false;
            qftCacheClear();
            if(audioCacheBatch) {++generation;batchPool.stop();audioCacheBatch=false;}
            KillTimer(window,BATCH_TIMER);
            gpuFrameCache.destroy();gpuCanvasVisible=false;audioCacheGpu=false;
            KillTimer(window,INTERACTION_TIMER);
            KillTimer(window,AUDIO_TIMER);
            if(audioOn){audio_bridge_stop();audioOn=false;}
            releasePaintBuffer();
            std::lock_guard<std::mutex> lock(mutex);
            closing = true;
            ++generation;
            ++exportGeneration;
            cv.notify_one();
            PostQuitMessage(0);
            return 0;
        }
        }
        return DefWindowProcW(window, msg, wp, lp);
    }
    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
        App *app = reinterpret_cast<App *>(GetWindowLongPtrW(h, GWLP_USERDATA));
        if (m == WM_NCCREATE) {
            app = static_cast<App *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
            app->window = h;
            SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
        }
        if (app) {
            try {
                return app->handle(m, w, l);
            } catch (const std::exception &e) {
                app->notice("Error: " + std::string(e.what()));
                return 0;
            }
        }
        return DefWindowProcW(h, m, w, l);
    }

  public:
    App(Options o, fs::path p) : options(std::move(o)), root(std::move(p)) {
        renderMode=configuredRenderMode(options);
        system_resources::setFullUtilization(renderMode==render_profile::Mode::Max);
        std::vector<std::string> warnings;
        entries = catalogue::load(root / L"renderers", &warnings);
        for (auto &warning : warnings)
            std::cerr << "CATALOGUE_WARNING=" << warning << std::endl;
        for (auto &e : entries) {
            auto initial=defaults(e.family,e.generation);
            if(e.family==20)focus_presets::apply(initial,1,0);
            entryStates.push_back(initial);
        }
        state = entryStates[0];
        if(options.renderer.empty()&&options.view.empty()&&entries.size()>std::size_t(rhfresh::OriginalCandidateCount)) {
            auto firstNew=std::find_if(entries.begin(),entries.end(),[](const catalogue::Entry &e){return e.family==26&&e.generation==1;});
            if(firstNew==entries.end())firstNew=std::find_if(entries.begin(),entries.end(),[](const catalogue::Entry &e){return e.id=="extra_88";});
            selectedEntry=firstNew==entries.end() ? rhfresh::CandidateCount : int(firstNew-entries.begin());
            catalogueScroll=std::min(selectedEntry,std::max(0,int(entries.size())-visibleEntries()));
            state=entryStates[selectedEntry];
        }
        if (!options.renderer.empty()) {
            auto found = std::find_if(entries.begin(), entries.end(),
                                      [&](const catalogue::Entry &e) { return e.id == options.renderer; });
            if (found == entries.end())
                throw std::runtime_error("Unknown renderer ID: " + options.renderer);
            selectedEntry = activeEntry = int(found - entries.begin());
            state = entryStates[selectedEntry];
            inCatalogue = false;
        }
        if (!options.view.empty()) {
            state = readView(options.view);
            identifyState();
            inCatalogue = false;
        }
        refresh();
    }
    int run() {
        SetProcessDPIAware();
        HDC screen = GetDC(nullptr);
        dpiScale = GetDeviceCaps(screen, LOGPIXELSX) / 96.f;
        ReleaseDC(nullptr, screen);
        font =
            CreateFontW(-sc(13), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
        smallFont =
            CreateFontW(-sc(12), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
        titleFont = CreateFontW(-sc(25), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                FIXED_PITCH | FF_MODERN, L"Consolas");
        WNDCLASSW wc{};
        wc.style = CS_DBLCLKS;
        wc.lpfnWndProc = proc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
        wc.lpszClassName = L"AmpNativeWindow";
        RegisterClassW(&wc);
        RECT work;
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
        int w = std::min(sc(1280), int(work.right - work.left) - sc(28)),
            h = std::min(sc(976), int(work.bottom - work.top) - sc(38));
        window = CreateWindowExW(0, wc.lpszClassName, title, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT,
                                 CW_USEDEFAULT, w, h, nullptr, nullptr, wc.hInstance, this);
        if (!window)
            throw std::runtime_error("Cannot create native window");
        HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
        if (dwm) {
            using DwmAttr = HRESULT(WINAPI *)(HWND, DWORD, LPCVOID, DWORD);
            auto fn = reinterpret_cast<DwmAttr>(GetProcAddress(dwm, "DwmSetWindowAttribute"));
            BOOL dark = TRUE;
            if (fn)
                fn(window, 20, &dark, sizeof(dark));
            FreeLibrary(dwm);
        }
        ShowWindow(window, SW_SHOWNORMAL);
        UpdateWindow(window);
        // Requested experimental sonification starts enabled. A short native
        // PCM confirmation makes output-device failures distinguishable from
        // the mathematically correct silence of an unchanged fractal image.
        toggleVisualSound();
        worker = std::thread([this] { workerLoop(); });
        request();
        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        int exitCode = int(msg.wParam);
        if (worker.joinable())
            worker.join();
        while (PeekMessageW(&msg, nullptr, FRAME, RENDER_DONE, PM_REMOVE)) {
            if (msg.message == FRAME)
                delete reinterpret_cast<Frame *>(msg.lParam);
            if (msg.message == NOTICE)
                delete reinterpret_cast<std::string *>(msg.lParam);
        }
        releasePaintBuffer();
        DeleteObject(font);
        DeleteObject(smallFont);
        DeleteObject(titleFont);
        return exitCode;
    }
};

static int compareBackends() {
    Renderer gpu, cpu;
    cpu.init(true);
    if (!gpu.init(false))
        throw std::runtime_error("GPU comparison unavailable: " + gpu.diagnostic);
    std::cout << "COMPARE_BACKEND=" << gpu.backend << std::endl;
    std::vector<State> cases;
    for (int plane = 0; plane < 3; plane++)
        for (int palette = 0; palette < 3; palette++) {
            State s;
            s.plane = plane;
            s.palette = palette;
            s.iterations = 96;
            cases.push_back(s);
        }
    for (int family = 1; family <= 5; family++)
        for (int gen = 1; gen <= 4; gen++)
            for (int method = 0; method < 2; method++) {
                auto s = defaults(family, gen);
                s.method = method;
                s.iterations = 96;
                cases.push_back(s);
                if (gen == 2)
                    for (int plane = 1; plane < 3; plane++) {
                        auto p = s;
                        p.plane = plane;
                        cases.push_back(p);
                    }
            }
    for (int method = 0; method < 2; method++) {
        for (int palette = 1; palette <= 2; palette++) {
            auto s = defaults(3, 3);
            s.method = method;
            s.palette = palette;
            s.iterations = 96;
            cases.push_back(s);
        }
        auto s = defaults(3, 4);
        s.c = {0, 0};
        s.method = method;
        s.iterations = 96;
        cases.push_back(s);
    }
    for (int presetIndex = 1; presetIndex <= 2; presetIndex++) {
        auto s = defaults(3, 2);
        preset(s, presetIndex);
        s.iterations = 96;
        cases.push_back(s);
    }
    for (int method = 0; method < 2; method++) {
        for (int palette = 1; palette <= 2; palette++) {
            auto s = defaults(4, 3);
            s.method = method;
            s.palette = palette;
            s.iterations = 96;
            cases.push_back(s);
        }
        auto s = defaults(4, 1);
        s.c = {0, 0};
        s.method = method;
        s.iterations = 256;
        cases.push_back(s);
    }
    for (int p = 1; p <= 2; p++) {
        auto s = defaults(4, 2);
        preset(s, p);
        s.iterations = 96;
        cases.push_back(s);
    }
    int passed = 0;
    for (const auto &s : cases) {
        auto r = scene(s);
        int w = s.family ? 96 : 160, h = s.family ? 64 : 96;
        std::vector<uint32_t> a, b;
        gpu.render(r, w, h, double(h) / w, 1, a);
        if (!gpu.gpu)
            throw std::runtime_error("Unexpected GPU fallback: " + gpu.diagnostic);
        cpu.render(r, w, h, double(h) / w, 1, b);
        double sum = 0;
        int severe = 0;
        for (size_t i = 0; i < a.size(); i++) {
            int largest = 0;
            for (int k = 0; k < 3; k++) {
                int d = std::abs(int((a[i] >> (8 * k)) & 255) - int((b[i] >> (8 * k)) & 255));
                sum += d;
                largest = std::max(largest, d);
            }
            if (largest > 30)
                severe++;
        }
        double mean = sum / (3 * a.size()), fraction = severe / double(a.size());
        std::cout << "family=" << s.family << " generation=" << s.generation << " method=" << s.method
                  << " plane=" << s.plane << " palette=" << s.palette << " mean_channel_error=" << mean
                  << " large_difference_fraction=" << fraction << std::endl;
        if (mean > 12 || fraction > .15)
            throw std::runtime_error("CPU/GPU comparison outside tolerance");
        passed++;
    }
    std::cout << "PASS: " << passed << " CPU / compute shader image comparisons\n";
    return 0;
}

// Batch rendering runs only in the user's native executable.
// The DIB owns a top-down contact sheet so GDI labels and renderer pixels share coordinates.
struct FiveSheet {
    HDC dc=nullptr;
    HBITMAP bitmap=nullptr;
    HFONT heading=nullptr,body=nullptr;
    HGDIOBJ previousBitmap=nullptr,previousFont=nullptr;
    uint32_t *pixels=nullptr;
    int width=0,height=0;
    FiveSheet(int w,int h,int fontSize):width(w),height(h) {
        dc=CreateCompatibleDC(nullptr);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;
        bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
        bi.bmiHeader.biCompression=BI_RGB;
        void *bits=nullptr;
        if(dc) bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
        if(!dc || !bitmap || !bits) {release();throw std::runtime_error("Cannot allocate five-map contact sheet");}
        pixels=static_cast<uint32_t*>(bits);
        previousBitmap=SelectObject(dc,bitmap);
        heading=CreateFontW(-fontSize,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        body=CreateFontW(-std::max(12,fontSize*3/4),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        if(!heading || !body) {release();throw std::runtime_error("Cannot create contact-sheet fonts");}
        previousFont=SelectObject(dc,heading);
        std::fill(pixels,pixels+size_t(w)*h,0x080b14u);
        SetBkMode(dc,TRANSPARENT);
    }
    FiveSheet(const FiveSheet&)=delete;
    FiveSheet &operator=(const FiveSheet&)=delete;
    ~FiveSheet(){release();}
    void release() {
        if(dc && previousFont) SelectObject(dc,previousFont);
        if(dc && previousBitmap) SelectObject(dc,previousBitmap);
        if(heading) DeleteObject(heading);
        if(body) DeleteObject(body);
        if(bitmap) DeleteObject(bitmap);
        if(dc) DeleteDC(dc);
        dc=nullptr;bitmap=nullptr;heading=nullptr;body=nullptr;pixels=nullptr;
    }
    void text(int x,int y,int w,int h,const std::string &s,bool large=false) {
        SelectObject(dc,large?heading:body);
        SetTextColor(dc,large?RGB(239,229,255):RGB(190,205,229));
        RECT box{x,y,x+w,y+h};const auto value=wide(s);
        DrawTextW(dc,value.c_str(),int(value.size()),&box,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX);
        GdiFlush();
    }
    void copy(int x,int y,int w,int h,const std::vector<uint32_t>&data) {
        GdiFlush();
        for(int row=0;row<h;++row)
            std::copy_n(data.data()+size_t(row)*w,w,pixels+size_t(y+row)*width+x);
    }
    std::vector<uint32_t> data() {GdiFlush();return {pixels,pixels+size_t(width)*height};}
};
static int plotFive(const Options &o) {
    // Keep the overview readable even for small individual images, and bound allocations.
    const int tileW=std::max(o.width,480),imageH=o.height;
    const int gap=16,titleH=58,footerH=38,topH=82;
    const int sheetW=3*tileW+4*gap;
    const int tileH=std::max(titleH+imageH+footerH,512);
    const int sheetH=topH+2*tileH+3*gap;
    if(uint64_t(sheetW)*sheetH>80000000ULL)
        throw std::runtime_error("--plot-five contact sheet exceeds 80 million pixels; reduce --width or --height");
    fs::create_directories(o.plotFive);
    const std::wstring prefix=L"five_projects_"+wide(stamp());
    fs::path folder=o.plotFive/prefix;
    for(unsigned attempt=1;fs::exists(folder);++attempt)
        folder=o.plotFive/(prefix+L"_"+std::to_wstring(attempt));
    if(!fs::create_directory(folder)) throw std::runtime_error("Cannot create batch output folder");
    std::ofstream index(folder/L"INDEX.txt");
    if(!index) throw std::runtime_error("Cannot create five-map index");
    index << "FRAKTALFAKTUR 0.24.0 / five project maps\nIndividual images: " << o.width << 'x' << o.height
          << "\nOne sampled complex start per pixel; palette 0; initial preset of each project.\n"
          << "The GRH picture uses a finite polynomial approximation, not the exact completed-L dynamics.\n"
          << "Dark or cutoff pixels remain unresolved; no escape or conjecture proof follows from these plots.\n\n";
    FiveSheet sheet(sheetW,sheetH,std::clamp(tileW/36,18,32));
    sheet.text(gap,13,sheetW-2*gap,42,"FRAKTALFAKTUR / five project iterations",true);
    sheet.text(gap,53,sheetW-2*gap,28,"GRH    PI    NSE    COLLATZ    P_c(d,q)   |   complex initial-state planes / finite numerical diagnostics");
    static const char *tags[]={"GRH","PI","NSE","COLLATZ","PCD"};
    Renderer engine;engine.init(o.cpu,configuredRendererThreads(o));engine.setGpuTuning(o.gpuTuning);engine.setFullUtilization(o.maxRender);
    for(int i=0;i<5;++i) {
        State s=defaults(15,i+1);
        auto r=scene(s);
        if(!r.projectModel || !r.projectModel->validModel)
            throw std::runtime_error(std::string(tags[i])+" model is unavailable: "+(r.projectModel?r.projectModel->statusText:"missing model"));
        const auto filename=wide("0"+std::to_string(i+1)+"_"+tags[i]+".bmp");
        const auto path=folder/filename;
        const auto begin=Clock::now();
        std::cout << "PLOT=" << i+1 << "/5 PROJECT=" << tags[i] << " SIZE=" << o.width << 'x' << o.height
                  << " ITERATIONS=" << s.iterations << " BACKEND=" << engine.currentBackend(r,o.width) << std::endl;
        std::vector<uint32_t> data;
        if(!engine.render(r,o.width,o.height,double(o.height)/o.width,1,data))
            throw std::runtime_error(std::string(tags[i])+" batch render did not complete");
        writeBmp(path,data,o.width,o.height);
        metadata(path,s,o.width,o.height,1,engine.currentBackend(r,o.width),nullptr,nullptr,nullptr,r.projectModel.get());
        const int x=gap+(i%3)*(tileW+gap),y=topH+gap+(i/3)*(tileH+gap);
        sheet.text(x,y,tileW,titleH-4,projectTitle(i+1),true);
        sheet.copy(x+(tileW-o.width)/2,y+titleH,o.width,o.height,data);
        const auto &cam=s.cameras[0];
        const auto caption="centre "+complexText(C(cam.x,cam.y))+" | span "+num(cam.span,3)+" | steps "+std::to_string(s.iterations);
        sheet.text(x,y+titleH+imageH+7,tileW,footerH-7,caption);
        index << utf8(filename) << "\n" << r.projectModel->description << "\n" << caption << "\n\n";
        std::cout << "SAVED=" << utf8(fs::absolute(path).wstring()) << "\nPLOT_MS="
                  << std::chrono::duration<double,std::milli>(Clock::now()-begin).count() << std::endl;
    }
    const int lx=gap+2*(tileW+gap),ly=topH+gap+tileH+gap;
    sheet.text(lx,ly,tileW,titleH,"How to read these five fields",true);
    sheet.text(lx,ly+titleH,tileW,tileH-titleH,
        "GRH: rational dynamics of a finite Taylor model of the completed character pair.\n\n"
        "PI: Newton basins from actual binary pi pairs with the analytic drift removed.\n\n"
        "NSE: Newton basins of a diffusing finite spectral-energy polynomial.\n\n"
        "COLLATZ: two steps of the entire shortcut extension.\n\n"
        "P_c(d,q): Newton basins of the q=2 GP-4 critical-dimension quintic.\n\n"
        "Colours show detected roots or cycles and finite orbit structure. Numerical cutoffs remain unclassified.\n\n"
        "Each BMP has a .txt record and a reloadable .view file. Open the corresponding catalogue entry to pan, zoom and trace orbits.");
    const auto contact=folder/L"index.bmp";
    writeBmp(contact,sheet.data(),sheetW,sheetH);
    index << "Contact sheet: index.bmp\nNative user-side rendering completed.\n";
    if(!index) throw std::runtime_error("Five-map index write failed");
    index.close();
    std::cout << "PLOT_FIVE=PASS\nCONTACT_SHEET=" << utf8(fs::absolute(contact).wstring())
              << "\nOUTPUT_DIRECTORY=" << utf8(fs::absolute(folder).wstring()) << std::endl;
    const auto opened=ShellExecuteW(nullptr,L"open",fs::absolute(contact).c_str(),nullptr,nullptr,SW_SHOWNORMAL);
    if(reinterpret_cast<INT_PTR>(opened)<=32)
        std::cout << "OPEN_CONTACT_SHEET=MANUAL (open index.bmp in the output folder)" << std::endl;
    return 0;
}

int wmain(int argc, wchar_t **argv) {
    try {
        // QFT is an explicit workspace within the original CLOWN executable.
        // All original catalogue/CLI routes remain reachable with their options.
        for (int i=1;i<argc;++i) {
            const std::wstring qftArg=argv[i];
            if(qftArg==L"--qft-self-test") {
                wchar_t testExe[32768]{};
                const DWORD testLength=GetModuleFileNameW(nullptr,testExe,32768);
                if(!testLength||testLength>=32768)throw std::runtime_error("Cannot locate QFT test package");
                const bool w=qft::runWeylTests(std::cout);
                const bool p=qft::runPhaseTests(std::cout);
                const bool nf=qft::five::runTests(std::cout);
                const bool gr=qft::gravity::runTests(std::cout);
                const bool gr10=qft::gravity10::runTests(std::cout);
                const bool qg=qft::quantum_geometry::runTests(std::cout);
                const bool qgnew=qft::geometry_new_ten::runTests(std::cout);
                const bool sub=qft::subcritical_ten::runTests(std::cout);
                const bool subnext=qft::subcritical_next::runTests(std::cout);
                const bool f=qft::runFieldTests(std::cout);
                const bool m=qftmain::runMainTests(std::cout,fs::path(testExe).parent_path());
                const bool t=qft::runTimeTests(std::cout);
                const bool timeline=qft_prerender_tests::run(std::cout);
                std::cout << "QFT_SELF_TEST=" << (w&&p&&nf&&gr&&gr10&&qg&&qgnew&&sub&&subnext&&f&&m&&t&&timeline ? "PASS" : "FAIL") << '\n';
                return w&&p&&nf&&gr&&gr10&&qg&&qgnew&&sub&&subnext&&f&&m&&t&&timeline ? 0 : 1;
            }
            if(qftArg==L"--qft-gpu-self-test")return qft::runGpuSelfTest(std::cout);
        }
        Options o;
        wchar_t exe[32768];
        const DWORD exeLength=GetModuleFileNameW(nullptr,exe,32768);
        if(!exeLength || exeLength>=32768)throw std::runtime_error("Cannot locate executable directory");
        const fs::path root=fs::path(exe).parent_path();
        fs::path settingsPath=root/L"performance.cfg";
        bool useSettings=true, explicitSettings=false, testInvocation=false;
        std::vector<std::wstring> commandLine;
        for(int i=1;i<argc;++i) {
            const std::wstring a=argv[i];
            if(a==L"--self-test" || a==L"--gpu-self-test" || a==L"--help")testInvocation=true;
            if(a==L"--settings") {
                if(i+1>=argc)throw std::runtime_error("--settings requires a file path");
                settingsPath=fs::path(argv[++i]);useSettings=true;explicitSettings=true;
            } else if(a==L"--no-settings") {useSettings=false;explicitSettings=false;}
            else commandLine.push_back(a);
        }
        // Build-time mathematical/GPU self-tests are independent of any
        // user-edited settings file, including a malformed file.
        std::vector<std::wstring> arguments;
        bool loadedSettings=false;
        if(useSettings && !testInvocation) {
            if(explicitSettings || fs::exists(settingsPath)) {
                try { arguments=performance_config::readFile(settingsPath); }
                catch(const std::exception& e) {
                    throw std::runtime_error("Settings '"+utf8(settingsPath.wstring())+"': "+e.what());
                }
                loadedSettings=true;
            }
        }
        // Environment is an intermediate override for both run.cmd and
        // direct executable launches. Explicit command-line tokens follow it.
        if(!testInvocation) {
            const DWORD length=GetEnvironmentVariableW(L"FRAKTAL_THREADS",nullptr,0);
            if(length>128)throw std::runtime_error("FRAKTAL_THREADS must be auto or 1..256");
            if(length) {
                std::vector<wchar_t> buffer(length);
                const DWORD written=GetEnvironmentVariableW(L"FRAKTAL_THREADS",buffer.data(),length);
                if(!written || written>=length)throw std::runtime_error("Cannot read FRAKTAL_THREADS");
                const std::wstring value(buffer.data(),written);
                if(value==L"auto") arguments.push_back(L"--threads-auto");
                else {
                    if(!performance_config::isInteger(utf8(value),1,system_resources::MaxWorkers))
                        throw std::runtime_error("FRAKTAL_THREADS must be auto or 1..256");
                    arguments.push_back(L"--threads");arguments.push_back(value);
                }
            }
        }
        arguments.insert(arguments.end(),commandLine.begin(),commandLine.end());
        for (std::size_t i = 0; i < arguments.size(); i++) {
            std::wstring a = arguments[i];
            auto arg = [&]() -> std::wstring {
                if (i + 1 >= arguments.size())
                    throw std::runtime_error("Missing argument");
                return arguments[++i];
            };
            if (a == L"--cpu")
                o.cpu = true;
            else if (a == L"--auto-backend")
                o.cpu = false;
            else if (a == L"--max-render")
                o.maxRender = true;
            else if (a == L"--responsive-render")
                o.maxRender = false;
            else if (a == L"--qft")
                o.qftWorkspace = true;
            else if (a == L"--self-test")
                o.test = true;
            else if (a == L"--gpu-self-test")
                o.gpuTest = true;
            else if (a == L"--benchmark")
                o.benchmark = true;
            else if (a == L"--nse-gpu-benchmark")
                o.nseGpuBenchmark = true;
            else if (a == L"--engine-probe")
                o.engineProbe = true;
            else if (a == L"--probe-full") {
                o.engineProbe=true; o.probeOptions.full=true;
            } else if (a == L"--probe-repeats")
                o.probeOptions.repeats=std::stoi(arg());
            else if (a == L"--probe-seconds")
                o.probeOptions.maxSeconds=std::stod(arg());
            else if (a == L"--probe-iterations")
                o.probeOptions.iterations=std::stoi(arg());
            else if (a == L"--gpu-schedule") {
                const auto mode=arg();
                if(mode==L"legacy")o.gpuTuning.schedule=rhgpu::Schedule::Legacy;
                else if(mode==L"adaptive")o.gpuTuning.schedule=rhgpu::Schedule::Adaptive;
                else throw std::runtime_error("--gpu-schedule must be legacy or adaptive");
            } else if (a == L"--gpu-batch-ms") {
                const auto v=arg();
                if(!performance_config::isDecimal(utf8(v),0,100,true))throw std::runtime_error("--gpu-batch-ms must be greater than 0 and at most 100");
                o.gpuTuning.targetBatchMs=std::stod(v);
            }
            else if (a == L"--gpu-wait") {
                const auto mode=arg();
                if(mode==L"responsive")o.gpuTuning.waitPolicy=rhgpu::WaitPolicy::Responsive;
                else if(mode==L"legacy-sleep")o.gpuTuning.waitPolicy=rhgpu::WaitPolicy::LegacySleep;
                else throw std::runtime_error("--gpu-wait must be responsive or legacy-sleep");
            } else if (a == L"--gpu-wait-ms") {
                const auto v=arg();
                if(!performance_config::isDecimal(utf8(v),.25,.5,false))throw std::runtime_error("--gpu-wait-ms must be 0.25..0.5");
                o.gpuTuning.waitSliceMs=std::stod(v);
            } else if (a == L"--gpu-min-pixels") {
                const auto v=arg();
                if(!performance_config::isInteger(utf8(v),32,65536))throw std::runtime_error("--gpu-min-pixels must be 32..65536");
                o.gpuTuning.minimumBatchPixels=unsigned(std::stoul(v));
            } else if (a == L"--gpu-batch-pixels") {
                const auto v=arg();const auto s=utf8(v);
                if(s!="0"&&!performance_config::isInteger(s,32,65536))throw std::runtime_error("--gpu-batch-pixels must be 0 or 32..65536");
                o.gpuTuning.batchPixels=std::stoull(v);
            }
            else if (a == L"--stable-curvature")
                o.gpuTuning.stableCurvature=true;
            else if (a == L"--no-stable-curvature")
                o.gpuTuning.stableCurvature=false;
            else if (a == L"--rh-backend") {
                o.rhBackend=utf8(arg());
                if(o.rhBackend!="auto"&&o.rhBackend!="cpu"&&o.rhBackend!="gpu")
                    throw std::runtime_error("--rh-backend must be auto, cpu or gpu");
            }
            else if (a == L"--no-colour-cache")
                o.gpuTuning.metricCache=false;
            else if (a == L"--colour-cache")
                o.gpuTuning.metricCache=true;
            else if (a == L"--interaction") {
                o.interaction=utf8(arg());
                if(o.interaction!="coarse"&&o.interaction!="coalesced"&&o.interaction!="latest")
                    throw std::runtime_error("--interaction must be coarse, coalesced or latest");
            } else if (a == L"--preview-device") {
                o.previewDevice=utf8(arg());
                if(o.previewDevice!="auto"&&o.previewDevice!="cpu"&&o.previewDevice!="gpu")
                    throw std::runtime_error("--preview-device must be auto, cpu or gpu");
            }
            else if (a == L"--compare-backends")
                throw std::runtime_error("Use the registered RH candidate renderers.");
            else if (a == L"--list")
                o.list = true;
            else if (a == L"--renderer")
                o.renderer = utf8(arg());
            else if (a == L"--threads-auto")
                o.threads = 0;
            else if (a == L"--threads") {
                const auto token=arg();
                if (!performance_config::isInteger(utf8(token),1,system_resources::MaxWorkers))
                    throw std::runtime_error("--threads must be 1..256");
                o.threads = unsigned(std::stoi(token));
            } else if (a == L"--refine") {
                o.refine = utf8(arg());
                if (o.refine != "default" && o.refine != "fast" && o.refine != "direct")
                    throw std::runtime_error("--refine must be default, fast, or direct");
            } else if (a == L"--view")
                o.view = arg();
            else if (a == L"--plot-five")
                throw std::runtime_error("Use --renderer with a registered RH candidate ID.");
            else if (a == L"--render")
                o.render = arg();
            else if (a == L"--ui-smoke")
                o.uiSmoke = arg();
            else if (a == L"--width") {
                o.width = std::stoi(arg());o.probeOptions.width=o.width;
            } else if (a == L"--height") {
                o.height = std::stoi(arg());o.probeOptions.height=o.height;
            }
            else if (a == L"--help") {
                std::cout << "FRAKTALFAKTUR QFT Structure Native v0.3.36 / run.cmd [options]\n--list  "
                             "--renderer curvature  --cpu  --threads 32  "
                             "--refine default|fast|direct  --view file.view  --self-test  --gpu-self-test  --benchmark "
                             "\n--render file.bmp --width 1920 "
                             "--height 1080\n--ui-smoke "
                             "screenshot.bmp\n--engine-probe [--probe-full] [--probe-repeats 3] [--probe-seconds 90]\n"
                             "--gpu-schedule legacy|adaptive --gpu-batch-ms 4 --gpu-min-pixels 2048\n"
                             "--gpu-wait responsive|legacy-sleep --gpu-wait-ms 0.35\n"
                             "--preview-device auto|cpu|gpu\n"
                             "--rh-backend auto|cpu|gpu --stable-curvature --gpu-batch-pixels 32768\n"
                             "--interaction coarse|coalesced|latest --no-colour-cache\n"
                             "--settings FILE | --no-settings (CLI options override settings)\n"
                             "--max-render | --responsive-render (global UI toggle: F9)\n"
                             "Visual sound: ON at launch; F10 toggles; F6 tests output.\n"
                             "--qft (optional Weyl/phase workspace; same performance settings)\n"
                             "--threads-auto --auto-backend --no-stable-curvature --colour-cache\n";
                return 0;
            } else
                throw std::runtime_error("Unknown argument: " + utf8(a));
        }
        // WORKFLOW[WF08]: register new behavioral checks and include their result in
        // the final conjunction. Control migrations require legacy-view parity,
        // integer stepping, canonical no-op and atomic-pair checks; CPU tests do not
        // establish GPU execution parity. Preserve the separate GPU test entry below.
        if (o.test) {
            const bool mathPass=rhfresh::runSelfTests(std::cout);
            const bool classicPass=fresh_classic_tests::run(std::cout);
            const bool labPass=lab_tests::run(std::cout);
            const bool focusPass=focus_tests::run(std::cout);
            const bool cpuOptimisationPass=cpu_optimisation_tests::run(std::cout);
            const bool workersPass=render_worker_tests::run(std::cout);
            const bool controlsPass=engine_controls_tests::run(std::cout);
            const bool nativeControlsPass=native_control_updates_tests::run(std::cout);
            const bool curvaturePass=stable_curvature_tests::run(std::cout);
            const bool branchPass=rh_branch_extension_tests::run(std::cout);
            const bool newStructurePass=new_structure_tests::run(std::cout);
            const bool extraPass=frk_extra_tests::run(std::cout);
            const bool hilbertPass=qqrh_hilbert_tests::run(std::cout);
            const bool eightyPass=eighty_tests::run(std::cout);
            const bool configPass=performance_config_tests::run(std::cout);
            const bool renderProfilePass=render_profile_tests::run(std::cout);
            const bool qualityPass=output_quality_tests::run(std::cout);
            const bool audioPass=audio_signal_self_test()!=0;
            std::cout << "AUDIO_SIGNAL_TEST=" << (audioPass ? "PASS" : "FAIL") << '\n';
            const bool audioCachePass=audio_frame_cache_tests::run(std::cout);
            const bool visualSoundPass=visual_sonification_tests::run(std::cout);
            const bool gpuCachePlanPass=gpu_cache_plan_tests::run(std::cout);
            const bool nseGpuSourcePass=nse_b_gpu_shader_tests::run(std::cout);
            const bool prerenderBatchPass=prerender_batch_tests::run(std::cout);
            const bool circlePass=audio_circle_tests::run(std::cout);
            const bool circleCachePass=audio_circle_cache_tests::run(std::cout);
            const bool sliderCirclePass=slider_circle_tests::run(std::cout);
            return mathPass && classicPass && labPass && focusPass && cpuOptimisationPass && workersPass && controlsPass && nativeControlsPass && curvaturePass && branchPass && newStructurePass && extraPass && hilbertPass && eightyPass && configPass && renderProfilePass && qualityPass && audioPass && audioCachePass && visualSoundPass && gpuCachePlanPass && nseGpuSourcePass && prerenderBatchPass && circlePass && circleCachePass && sliderCirclePass ? 0 : 1;
        }
        if (o.gpuTest) {
            const int formulas=gpu_tests::run(std::cout);
            if(formulas!=0)return formulas;
            const int cacheTest=shader_cache_tests::run(std::cout);
            if(cacheTest!=0)return cacheTest;
            const int performance=performance_gpu_tests::run(std::cout);
            if(performance!=0)return performance;
            const int curvature=stable_curvature_gpu_tests::run(std::cout);
            if(curvature!=0)return curvature;
            const int branch=rh_branch_gpu_tests::run(std::cout);
            if(branch!=0)return branch;
            const int newStructureGpu=new_structure_gpu_tests::run(std::cout);
            if(newStructureGpu!=0)return newStructureGpu;
            Com<ID3DBlob> code,error;
            HRESULT compiled=D3DCompile(frkExtraShader,std::strlen(frkExtraShader),"frk_extra_shader",
                                       nullptr,nullptr,"main","cs_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,
                                       0,code.put(),error.put());
            if(FAILED(compiled)) {
                std::cout<<"EXTRA_GPU_SHADER=FAIL "<<(error.p ? std::string(
                    static_cast<char*>(error->GetBufferPointer()),error->GetBufferSize()) : "unknown error")<<'\n';
                return 1;
            }
            std::cout<<"EXTRA_GPU_SHADER=PASS BYTECODE_BYTES="<<code->GetBufferSize()<<'\n';
            return qqrh_hilbert_gpu_tests::run(std::cout);
        }
        if (o.compare)
            return compareBackends();
        if(!rhgpu::validTuning(o.gpuTuning))throw std::runtime_error("Invalid GPU tuning");
        system_resources::setFullUtilization(o.maxRender);
        if (o.width < 32 || o.height < 32 || o.width > 8192 || o.height > 8192)
            throw std::runtime_error("Render dimensions must be 32..8192");
        std::cout << "PERFORMANCE_SETTINGS=" << (loadedSettings ? utf8(settingsPath.wstring()) : "DEFAULTS")
                  << "\nPERFORMANCE_BACKEND=" << (o.cpu ? "cpu" : "auto")
                  << "\nPERFORMANCE_THREADS=" << (o.threads ? std::to_string(o.threads) : "auto")
                  << "\nPERFORMANCE_RENDER_PROFILE=" << (o.maxRender ? "max" : "responsive")
                  << "\nPERFORMANCE_REFINE=" << o.refine << "\nPERFORMANCE_INTERACTION=" << o.interaction
                  << "\nPERFORMANCE_PREVIEW_DEVICE=" << o.previewDevice << "\nPERFORMANCE_RH_BACKEND=" << o.rhBackend
                  << "\nPERFORMANCE_GPU_SCHEDULE=" << (o.gpuTuning.schedule==rhgpu::Schedule::Adaptive ? "adaptive" : "legacy")
                  << "\nPERFORMANCE_GPU_BATCH_MS=" << o.gpuTuning.targetBatchMs
                  << "\nPERFORMANCE_GPU_WAIT=" << (o.gpuTuning.waitPolicy==rhgpu::WaitPolicy::Responsive ? "responsive" : "legacy-sleep")
                  << "\nPERFORMANCE_GPU_WAIT_MS=" << o.gpuTuning.waitSliceMs
                  << "\nPERFORMANCE_GPU_MIN_PIXELS=" << o.gpuTuning.minimumBatchPixels
                  << "\nPERFORMANCE_GPU_BATCH_PIXELS=" << o.gpuTuning.batchPixels
                  << "\nPERFORMANCE_STABLE_CURVATURE=" << (o.gpuTuning.stableCurvature ? "on" : "off")
                  << "\nPERFORMANCE_RH_COLOUR_CACHE=" << (o.gpuTuning.metricCache ? "on" : "off") << std::endl;
        if(o.qftWorkspace)
            return qftnative::run(GetModuleHandleW(nullptr),SW_SHOWDEFAULT,o.maxRender,o.threads,o.cpu);
        if(o.nseGpuBenchmark) return nse_gpu_benchmark::run(std::cout,root / L"nse_gpu_benchmark.csv");
        if(o.engineProbe) {
            if(!o.view.empty())o.probeOptions.customState=readView(o.view);
            return engine_probe::run(std::cout,root,o.probeOptions);
        }
        if(o.benchmark) {
            const bool forceCpu=o.cpu||o.rhBackend!="gpu";
            return performance_benchmark::run(std::cout,forceCpu,o.maxRender?configuredRendererThreads(o):forceCpu?rhCpuThreads(o):o.threads,
                o.width,o.height,root/L"performance.csv",o.gpuTuning,o.maxRender);
        }
        auto available = catalogue::load(root / L"renderers");
        if (o.list) {
            for (auto &e : available)
                std::cout << e.id << " | " << e.title << " | " << e.description << "\n";
            return 0;
        }
        if(!o.plotFive.empty()) {
            if(!o.render.empty() || !o.renderer.empty() || !o.view.empty() || !o.uiSmoke.empty())
                throw std::runtime_error("--plot-five cannot be combined with --render, --renderer, --view or --ui-smoke");
            return plotFive(o);
        }
        if (!o.render.empty()) {
            State s=defaults(20,1);
            if (!o.renderer.empty()) {
                auto e = std::find_if(available.begin(), available.end(),
                                      [&](const catalogue::Entry &e) { return e.id == o.renderer; });
                if (e == available.end())
                    throw std::runtime_error("Unknown renderer ID: " + o.renderer);
                s = defaults(e->family, e->generation);
            }
            if(s.family==20)focus_presets::apply(s,1,0);
            if (!o.view.empty())
                s = readView(o.view);
            auto r = scene(s);
            if(s.family==24 && (!r.qqrhDirectModel || !r.qqrhDirectModel->validModel))
                throw std::runtime_error("Direct QQRH model unavailable: "+(r.qqrhDirectModel ? r.qqrhDirectModel->statusText : std::string("missing model")));
            if(s.family==20 && (!r.masterModel || !r.masterModel->validModel))
                throw std::runtime_error("RH fresh candidate model unavailable: "+(r.masterModel ? r.masterModel->statusText : std::string("missing model")));
            if(s.family==19 && (!r.tripleModel || !r.tripleModel->validModel))
                throw std::runtime_error("RH moment model unavailable: "+(r.tripleModel ? r.tripleModel->statusText : std::string("missing model")));
            if(s.family==18 && (!r.quotientModel || !r.quotientModel->validModel))
                throw std::runtime_error("RH quotient model unavailable: "+(r.quotientModel ? r.quotientModel->statusText : std::string("missing model")));
            if(s.family==17 && (!r.cubicModel || !r.cubicModel->validModel))
                throw std::runtime_error("RH cubic model unavailable: "+(r.cubicModel ? r.cubicModel->statusText : std::string("missing model")));
            if(s.family==16 && (!r.riemannModel || !r.riemannModel->validModel))
                throw std::runtime_error("RH model unavailable: "+(r.riemannModel ? r.riemannModel->statusText : std::string("missing model")));
            if(s.family==15 && (!r.projectModel || !r.projectModel->validModel))
                throw std::runtime_error("Project model unavailable: "+(r.projectModel ? r.projectModel->statusText : std::string("missing model")));
            Renderer engine;
            const bool forceCpu=o.cpu||rhPreferCpu(o,s);
            engine.init(forceCpu,o.maxRender?configuredRendererThreads(o):forceCpu&&s.family==20?rhCpuThreads(o):o.threads);
            engine.setGpuTuning(o.gpuTuning);
            engine.setFullUtilization(o.maxRender);
            std::vector<uint32_t> data;
            auto start = Clock::now();
            if(!engine.render(r, o.width, o.height, double(o.height) / o.width, 1, data))
                throw std::runtime_error("Render did not complete");
            std::cout << "BACKEND=" << engine.currentBackend(r, o.width)
                      << "\nDETAIL=" << (s.family==20 ? engine.rhGpuDiagnostic() : engine.diagnostic) << std::endl;
            writeBmp(o.render, data, o.width, o.height);
            const auto qs=engine.quantumStats();
            const auto ss=engine.sphericalStats();
            const auto ts=engine.spinStats();
            metadata(o.render, s, o.width, o.height, 1, engine.currentBackend(r, o.width), &qs, &ss, &ts, r.projectModel.get(), r.riemannModel.get(), r.cubicModel.get(), r.quotientModel.get(), r.tripleModel.get(), r.masterModel.get(), r.qqrhDirectModel.get());
            std::cout << "RENDER_MS="
                      << std::chrono::duration<double, std::milli>(Clock::now() - start).count()
                      << "\nSAVED=" << utf8(o.render.wstring()) << std::endl;
            return 0;
        }
        App app(o, root);
        return app.run();
    } catch (const std::exception &e) {
        std::cerr << "ERROR: " << e.what() << std::endl;
        return 1;
    }
}
