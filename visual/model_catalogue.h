#ifndef QFT_MODEL_CATALOGUE_H
#define QFT_MODEL_CATALOGUE_H
#include <stddef.h>
#include "../logic/qft_base.h"

typedef struct { const char *tag; const wchar_t *title; } QftViewInfo;
typedef struct { const char *operator_tag; QftViewInfo views[3]; } QftModelInfo;

typedef struct {
    const wchar_t *name;
    const char *revision,*source,*formula;
} QftCandidateInfo;

static inline const QftCandidateInfo *qft_candidate_info(unsigned id) {
    static const QftCandidateInfo candidates[]={
        [QFT_BASE_MCMULLEN]={L"McMullen","mcmullen-pole-v1","logic/qft_escape.h",
            "McMullen pole map z -> z^3 + c/z^3."},
        [QFT_BASE_LINKED_TWIST]={L"Linked Twist","linked-twist-v2","logic/qft_twist.h",
            "Horizontal shear A*f(y)*(1-2*lambda*abs(y)), then vertical shear B*f(x), on the period-two torus. f(t)=t*(1-abs(t))."},
        [QFT_BASE_PASCAL_CARRY]={L"Pascal Carry","pascal-carry-v1","logic/qft_carry.h",
            "Add the two d-bit oblique lattice coordinates x and y. The number of binary carries, including the final carry out, equals the exponent of two in binom(x+y,x)."},
        [QFT_BASE_FORCED_LOGISTIC]={L"Forced Logistic","forced-logistic-v1","logic/qft_logistic.h",
            "Iterate x -> r*x*(1-x) with rates A,A,B repeating. After burn-in, measure tangent growth, same-phase return, or visits above x=0.5."},
        [QFT_BASE_TALBOT]={L"Talbot Diffraction","talbot-diffraction-v1","logic/qft_talbot.h",
            "psi = DC + sum_n {a_n [U cos(kx) + V cos(ky)] exp(-i k^2 T) + b_n cos(kx) cos(ky) exp(-2 i k^2 T)}. "
            "k=2^n and T=2 pi Im(loop offset). Observe intensity |psi|^2, complex phase, or current 2 Im(conj(psi) grad(psi))."},
        [QFT_BASE_GGH_TORUS]={L"GGH Torus","ggh-torus-v1","logic/qft_ggh.h",
            "On T^3, u=(A(y),B(z),C(x)) is a sum of dyadic Fourier shears. Time redistributes the mode amplitudes, "
            "with Parseval normalization to unit homogeneous H^(1/2) norm. Sample z=x+y+offset and observe critical density, "
            "signed helicity, or enstrophy. The zero reference gives gamma0=4 beta0 ||a||_H."},
        [QFT_BASE_CIRCLE_PACKING]={L"Apollonian Packing","circle-packing-v1","logic/qft_packing.h",
            "Reflect a tangent strip packing across its gap circles, then map the strip into a disk. Loop-dependent disk coordinates change the Euclidean circle radii while preserving tangencies."},
        [QFT_BASE_GOLAY_PAIR]={L"Golay Pair","golay-pair-v1","logic/qft_golay.h",
            "Combine the two complex ports at each dyadic phase by an orthogonal mixer. Compare the unit-norm port states from the horizontal and vertical coordinates."},
        [QFT_BASE_OPEN_BAKER]={L"Open Baker","open-baker-v1","logic/qft_baker.h",
            "Keep two affine strips, stretch each along x and stack it in y. A variable central hole removes points. Count survival forward and backward in a sheared coordinate chart."},
        [QFT_BASE_MENGER_SECTION]={L"Menger Section","menger-section-v1","logic/qft_sponge.h",
            "At each ternary level remove a voxel with two or more middle digits. Sample an oblique plane whose height and slopes change with the complex-time loop."},
        [QFT_BASE_ADMISSION_ORBIT]={L"Frozen Witness","admission-orbit-v2","logic/qft_admission_orbit.h",
            "At each QFT kick, test the unnormalised homogeneous endpoint H against ||B(H)||=||H||^2<1. Continue from the projected endpoint only while the fixed unit witness admits it."},
        [QFT_BASE_ADMISSION_SHELL]={L"Shear Witness Lens","admission-shell-v2","logic/qft_admission_shell.h",
            "On a finite transverse shear slice of T^3, compare two open witness balls in units R=1/(4||Q||). Squared scores are p^2+q^2+tail and 4*((p-1)^2+q^2+tail). The second uses a sufficient inverse bound. Each Fourier mode contributes its nonnegative homogeneous H^(1/2) energy."},
        [QFT_BASE_KICKED_ROTOR]={L"Kicked Rotor","kicked-rotor-v1","logic/qft_dynamic_shear.h",
            "Iterate a periodically driven kick and drift on the phase torus. Observe initial-momentum tangent stretch, closest return distance and net unwrapped impulse."},
        [QFT_BASE_BLINKING_VORTEX]={L"Blinking Vortex","blinking-vortex-v1","logic/qft_dynamic_shear.h",
            "Alternate radius-dependent Cayley rotations around two distinct centres. Track how their composition deforms a dye field, exchanges material and returns to a seed."},
        [QFT_BASE_SCATTERING_WALK]={L"Scattering Walk","scattering-walk-v1","logic/qft_dynamic_wave.h",
            "Propagate left- and right-moving amplitudes on a periodic lattice, with lossless local scattering. Read the resulting field in a local Fourier window."},
        [QFT_BASE_KICKED_SPIN]={L"Kicked Spin","kicked-spin-v1","logic/qft_dynamic_wave.h",
            "Evolve a spin on the unit sphere under rigid rotations and a state-dependent twist. Measure final latitude, final overlap with the seed and mean squared local shear along the trajectory."},
        [QFT_BASE_ECHO_LATTICE]={L"Echo Lattice","echo-lattice-v1","logic/qft_dynamic_substitution.h",
            "Alternate the even and odd reversible Rule 54 half-steps on a ring. Compare colliding packets with their separate evolutions. The display interpolates between exact generations."},
        [QFT_BASE_WITNESS_RELAY]={L"Witness Relay","witness-relay-v2","logic/qft_seeded_orbits.h",
            "Three open disks select the first witness admitting a planar seed. Its expanding similarity proposes the next endpoint. The margin, witness itinerary and handoffs expose the switching boundaries."},
        [QFT_BASE_SCHUR_DISK]={L"Forced Schur Disk","schur-disk-v2","logic/qft_seeded_orbits.h",
            "Square a disk coordinate, apply a seeded disk automorphism, rotate and add forcing. Continue while the proposed homogeneous endpoint satisfies |N|^2<|D|^2."},
        [QFT_BASE_CONE_COCYCLE]={L"Cone Cocycle","cone-cocycle-v1","logic/qft_seeded_orbits.h",
            "A seeded sequence of determinant-one Jacobi transfer matrices acts on real projective directions. The positive cone is open and defined by u^2-v^2>0."},
        [QFT_BASE_FOURIER_ATLAS]={L"Fourier Witness Atlas","fourier-witness-atlas-v1","logic/qft_seeded_witness.h",
            "A driven nonlinear orbit of three orthonormal transverse Fourier coefficients meets the zero-witness open ball and two sufficient off-centre witness balls in normalized critical-radius units."},
        [QFT_BASE_SYLVESTER_GATE]={L"Sylvester Pulse","sylvester-pulse-v1","logic/qft_seeded_witness.h",
            "Seeded congruences and signed rank-one updates evolve a real symmetric form. At each step, strict positive definiteness admits the current form."},
        [QFT_BASE_WEDGE_CLOVER]={L"Wedge Clover","wedge-clover-v1","logic/qft_wedge_batch.h",
            "Multiply both shifted squares: W'=(W^2+K0)(W^2+K1)+g. The active observation chart alternates. "
            "Kj=g^2*(1-cj^2)-g*c_(1-j), cj=(1-mj^2)/(1+mj^2)."},
        [QFT_BASE_WEDGE_MIRROR]={L"Wedge Mirror","wedge-mirror-v1","logic/qft_wedge_batch.h",
            "Conjugate the square before the alternating QQRH shift: W'=conj(W)^2+Kj. "
            "Kj=g^2*(1-cj^2)-g*c_(1-j), cj=(1-mj^2)/(1+mj^2)."},
        [QFT_BASE_WEDGE_ECHO]={L"Wedge Echo","wedge-echo-v1","logic/qft_wedge_batch.h",
            "Use W'=W^2+Kj-(7/16)P. The one-step delay begins after the first image, with initially empty memory. "
            "Kj=g^2*(1-cj^2)-g*c_(1-j), cj=(1-mj^2)/(1+mj^2)."},
        [QFT_BASE_WEDGE_FOLD]={L"Wedge Fold","wedge-fold-v1","logic/qft_wedge_batch.h",
            "Reflect both coordinates before squaring: W'=(abs(Re W)+i abs(Im W))^2+conj(Kj). "
            "Kj=g^2*(1-cj^2)-g*c_(1-j), cj=(1-mj^2)/(1+mj^2)."},
        [QFT_BASE_WEDGE_GATE]={L"Wedge Gate","wedge-gate-v1","logic/qft_wedge_batch.h",
            "Test W^2 against the open slope-m0 sector. Inside uses W'=W^2+K0, outside uses W'=W^2+K1. "
            "Kj=g^2*(1-cj^2)-g*c_(1-j), cj=(1-mj^2)/(1+mj^2)."},
        [QFT_BASE_QQRH_WEDGE]={L"QQRH Wedge","qqrh-wedge-v1","logic/qft_qqrh.h",
            "Set m0=1+linear_gain, m1=5+6*quadratic_gain and c_j=(1-m_j^2)/(1+m_j^2). "
            "Alternate the quadratic factors w -> g*(1-2*c_j*w+w^2) at the sampled complex time. "
            "The roots are c_j +/- i*2*m_j/(1+m_j^2). Observe escape, wedge visits, or closest approach to these model roots."}
    };
    static const QftCandidateInfo unknown={.name=L"this candidate"};
    return id<sizeof candidates/sizeof candidates[0] && candidates[id].name?&candidates[id]:&unknown;
}

static inline const char *qft_candidate_revision(unsigned id) {return qft_candidate_info(id)->revision;}
static inline const wchar_t *qft_candidate_name(unsigned id) {return qft_candidate_info(id)->name;}

#define QFT_VIEW(tag,caption) {tag,L"QFT explorer \u00b7 " L##caption}
static inline const QftModelInfo *qft_model_info(unsigned id) {
    static const QftModelInfo models[]={
        [QFT_BASE_CRITICAL_DUAL]={"critical_dual",{
            QFT_VIEW("drift","Drift"),
            QFT_VIEW("phase_response","Phase response"),
            QFT_VIEW("contours","Contours") }},
        [QFT_BASE_HALLEY]={"cubic_halley",{
            QFT_VIEW("root_basins","Root basins"),
            QFT_VIEW("halley_correction","Halley correction"),
            QFT_VIEW("capture_time","Capture time") }},
        [QFT_BASE_SEXTIC]={"lifted_sextic",{
            QFT_VIEW("six_root_basins","Six-root basins"),
            QFT_VIEW("cubic_root_pairs","Cubic root pairs"),
            QFT_VIEW("sextic_capture_time","Sextic capture time") }},
        [QFT_BASE_JULIA]={"quadratic_julia",{
            QFT_VIEW("julia_escape","Julia escape"),
            QFT_VIEW("julia_exit_sectors","Julia exit sectors"),
            QFT_VIEW("julia_orbit_trap","Julia orbit trap") }},
        [QFT_BASE_MCMULLEN]={"mcmullen",{
            QFT_VIEW("mcmullen_escape","McMullen escape"),
            QFT_VIEW("mcmullen_exit_sectors","McMullen exit sectors"),
            QFT_VIEW("mcmullen_orbit_trap","McMullen orbit trap") }},
        [QFT_BASE_PHOENIX]={"phoenix",{
            QFT_VIEW("phoenix_escape","Phoenix escape"),
            QFT_VIEW("phoenix_exit_sectors","Phoenix exit sectors"),
            QFT_VIEW("phoenix_orbit_trap","Phoenix orbit trap") }},
        [QFT_BASE_GASKET]={"triangular_ifs",{
            QFT_VIEW("triangle_gasket","Triangle gasket"),
            QFT_VIEW("corner_itinerary","Corner itinerary"),
            QFT_VIEW("triangle_clearance","Triangle clearance") }},
        [QFT_BASE_LATTES]={"elliptic_doubling",{
            QFT_VIEW("elliptic_branch_portrait","Elliptic branch portrait"),
            QFT_VIEW("branch_proximity","Branch proximity"),
            QFT_VIEW("orbit_returns","Orbit returns") }},
        [QFT_BASE_CAYLEY]={"cayley_tree",{
            QFT_VIEW("cayley_tree","Cayley tree"),
            QFT_VIEW("cayley_words","Reduced words"),
            QFT_VIEW("cayley_mirrors","Inversion circles") }},
        [QFT_BASE_LINKED_TWIST]={"linked_twist",{
            QFT_VIEW("twist_winding","Linked twist winding"),
            QFT_VIEW("twist_stretch","Linked twist stretching"),
            QFT_VIEW("twist_return","Linked twist returns") }},
        [QFT_BASE_PASCAL_CARRY]={"pascal_carry",{
            QFT_VIEW("carry_lace","Pascal carry lace"),
            QFT_VIEW("carry_chains","Pascal carry chains"),
            QFT_VIEW("carry_scales","Pascal carry scales") }},
        [QFT_BASE_FORCED_LOGISTIC]={"forced_logistic",{
            QFT_VIEW("logistic_multiplier","Forced logistic multiplier"),
            QFT_VIEW("logistic_return","Forced logistic return"),
            QFT_VIEW("logistic_itinerary","Forced logistic itinerary") }},
        [QFT_BASE_TALBOT]={"talbot_diffraction",{
            QFT_VIEW("talbot_intensity","Talbot intensity"),
            QFT_VIEW("talbot_phase","Talbot phase"),
            QFT_VIEW("talbot_current","Talbot current") }},
        [QFT_BASE_GGH_TORUS]={"ggh_torus",{
            QFT_VIEW("ggh_critical_density","GGH critical density"),
            QFT_VIEW("ggh_helicity","GGH signed helicity"),
            QFT_VIEW("ggh_enstrophy","GGH enstrophy") }},
        [QFT_BASE_CIRCLE_PACKING]={"circle_packing",{
            QFT_VIEW("packing_disks","Apollonian circles"),
            QFT_VIEW("packing_generation","Gap generations"),
            QFT_VIEW("packing_word","Reflection words") }},
        [QFT_BASE_GOLAY_PAIR]={"golay_pair",{
            QFT_VIEW("golay_overlap","Golay coherent overlap"),
            QFT_VIEW("golay_split","Golay analyzer split"),
            QFT_VIEW("golay_visibility","Golay fringe phase") }},
        [QFT_BASE_OPEN_BAKER]={"open_baker",{
            QFT_VIEW("baker_survival","Baker two-sided survival"),
            QFT_VIEW("baker_balance","Baker future and past"),
            QFT_VIEW("baker_itinerary","Baker itinerary") }},
        [QFT_BASE_MENGER_SECTION]={"menger_section",{
            QFT_VIEW("sponge_section","Menger cross-section"),
            QFT_VIEW("sponge_cut","Menger cut directions"),
            QFT_VIEW("sponge_wall","Menger void walls") }},
        [QFT_BASE_ADMISSION_ORBIT]={"admission_orbit",{
            QFT_VIEW("admission_first_exit","Frozen Witness - First exit"),
            QFT_VIEW("admission_witness_margin","Frozen Witness - Witness margin"),
            QFT_VIEW("admission_exit_direction","Frozen Witness - Exit direction") }},
        [QFT_BASE_ADMISSION_SHELL]={"admission_shell",{
            QFT_VIEW("shear_admission","Shear Witness Lens - Strict admission"),
            QFT_VIEW("shear_handoff","Shear Witness Lens - Critical handoff"),
            QFT_VIEW("shear_cutoff","Shear Witness Lens - First failing shell") }},
        [QFT_BASE_KICKED_ROTOR]={"kicked_rotor",{
            QFT_VIEW("rotor_stretch","Kicked Rotor - Stretch"),
            QFT_VIEW("rotor_return","Kicked Rotor - Return"),
            QFT_VIEW("rotor_transport","Kicked Rotor - Momentum transport") }},
        [QFT_BASE_BLINKING_VORTEX]={"blinking_vortex",{
            QFT_VIEW("vortex_dye","Blinking Vortex - Material folds"),
            QFT_VIEW("vortex_exchange","Blinking Vortex - Core exchange"),
            QFT_VIEW("vortex_return","Blinking Vortex - Return") }},
        [QFT_BASE_SCATTERING_WALK]={"scattering_walk",{
            QFT_VIEW("walk_intensity","Scattering Walk - Intensity"),
            QFT_VIEW("walk_current","Scattering Walk - Current"),
            QFT_VIEW("walk_coherence","Scattering Walk - Coherence") }},
        [QFT_BASE_KICKED_SPIN]={"kicked_spin",{
            QFT_VIEW("spin_latitude","Kicked Spin - Latitude"),
            QFT_VIEW("spin_return","Kicked Spin - Return"),
            QFT_VIEW("spin_stretch","Kicked Spin - Stretch") }},
        [QFT_BASE_ECHO_LATTICE]={"echo_lattice",{
            QFT_VIEW("echo_occupation","Echo Lattice - Occupations"),
            QFT_VIEW("echo_collision","Echo Lattice - Collisions"),
            QFT_VIEW("echo_memory","Echo Lattice - Memory") }},
        [QFT_BASE_WITNESS_RELAY]={"witness_relay",{
            QFT_VIEW("relay_margin","Witness Relay - Witness margin"),
            QFT_VIEW("relay_itinerary","Witness Relay - Itinerary"),
            QFT_VIEW("relay_handoffs","Witness Relay - Handoffs") }},
        [QFT_BASE_SCHUR_DISK]={"schur_disk",{
            QFT_VIEW("schur_lifetime","Forced Schur Disk - Lifetime"),
            QFT_VIEW("schur_slack","Forced Schur Disk - Disk slack"),
            QFT_VIEW("schur_phase","Forced Schur Disk - Exit phase") }},
        [QFT_BASE_CONE_COCYCLE]={"cone_cocycle",{
            QFT_VIEW("cone_slack","Cone Cocycle - Cone slack"),
            QFT_VIEW("cone_first_loss","Cone Cocycle - First loss"),
            QFT_VIEW("cone_sheets","Cone Cocycle - Cone sheets") }},
        [QFT_BASE_FOURIER_ATLAS]={"fourier_witness_atlas",{
            QFT_VIEW("atlas_first_entry","Fourier Witness Atlas - First entry"),
            QFT_VIEW("atlas_rescue","Fourier Witness Atlas - Witness rescue"),
            QFT_VIEW("atlas_terminal","Fourier Witness Atlas - Terminal witness") }},
        [QFT_BASE_SYLVESTER_GATE]={"sylvester_pulse",{
            QFT_VIEW("sylvester_inertia","Sylvester Pulse - Inertia"),
            QFT_VIEW("sylvester_switches","Sylvester Pulse - Switches"),
            QFT_VIEW("sylvester_first_loss","Sylvester Pulse - First loss") }},
        [QFT_BASE_WEDGE_CLOVER]={"wedge_clover",{
            QFT_VIEW("clover_root_approach","Clover - Factor roots"),
            QFT_VIEW("clover_escape","Clover - Escape"),
            QFT_VIEW("clover_wedge_visits","Clover - Wedge visits") }},
        [QFT_BASE_WEDGE_MIRROR]={"wedge_mirror",{
            QFT_VIEW("mirror_wedge_visits","Mirror - Wedge visits"),
            QFT_VIEW("mirror_root_approach","Mirror - Factor roots"),
            QFT_VIEW("mirror_escape","Mirror - Escape") }},
        [QFT_BASE_WEDGE_ECHO]={"wedge_echo",{
            QFT_VIEW("echo_return","Echo - Orbit returns"),
            QFT_VIEW("echo_escape","Echo - Escape"),
            QFT_VIEW("echo_root_approach","Echo - Factor roots") }},
        [QFT_BASE_WEDGE_FOLD]={"wedge_fold",{
            QFT_VIEW("fold_escape","Fold - Escape"),
            QFT_VIEW("fold_wedge_visits","Fold - Wedge visits"),
            QFT_VIEW("fold_root_approach","Fold - Factor roots") }},
        [QFT_BASE_WEDGE_GATE]={"wedge_gate",{
            QFT_VIEW("gate_switches","Gate - Factor switches"),
            QFT_VIEW("gate_root_approach","Gate - Factor roots"),
            QFT_VIEW("gate_escape","Gate - Escape") }},
        [QFT_BASE_QQRH_WEDGE]={"qqrh_wedge",{
            QFT_VIEW("qqrh_escape","QQRH escape"),
            QFT_VIEW("qqrh_wedge_visits","QQRH wedge visits"),
            QFT_VIEW("qqrh_factor_roots","QQRH factor roots") }},
    };
    static const QftModelInfo archived={"forced_admission",{
        QFT_VIEW("forcing_demand","Forcing demand"),QFT_VIEW("forcing_phase_response","Forcing phase response"),
        QFT_VIEW("forcing_contours","Forcing contours") }};
    if (id==QFT_BASE_FORCED_ADMISSION) return &archived;
    return &models[(id && id<sizeof models/sizeof models[0])?id:QFT_BASE_CRITICAL_DUAL];
}
#undef QFT_VIEW
#endif
