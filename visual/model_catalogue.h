#ifndef QFT_MODEL_CATALOGUE_H
#define QFT_MODEL_CATALOGUE_H
#include <stddef.h>
#include "../logic/qft_base.h"

typedef struct { const char *tag; const wchar_t *title; } QftViewInfo;
typedef struct { const char *operator_tag; QftViewInfo views[QFT_N_BODY_VIEW_COUNT]; } QftModelInfo;

typedef struct {
    const wchar_t *name;
    const char *revision,*source,*formula;
} QftCandidateInfo;

static inline const QftCandidateInfo *qft_candidate_info(unsigned id) {
    static const QftCandidateInfo candidates[]={
        [QFT_BASE_ZG_TREE]={L"Zeta Torus Tree","zg-tree-v3","logic/qft_generators.h",
            "01. By default, six roots at radius 0.55 branch by +/- (pi/7 + pi/5*(zeta(2j+1)-1)). Each successive level scales the edge length by 0.695."},
        [QFT_BASE_ZG_WREATH]={L"Fourier Wreath","zg-wreath-v3","logic/qft_generators.h",
            "09. By default, the closed Fourier curve has base radius 0.55, frequencies 6*2^(j-1) and amplitudes 0.695^(j-1)*2^(2j+1)*(zeta(2j+1)-1)."},
        [QFT_BASE_ZG_GRADED]={L"Graded Torus Tree","zg-graded-v3","logic/qft_generators.h",
            "10. At the default settings, the binary prefix n_j=2*n_(j-1)+b_j sets the angle pi/7 + pi/5*sin(2*pi*n_j^j*zeta(2j+1)) at level j."},
        [QFT_BASE_ZG_MOBIUS]={L"M\u00f6bius Tree","zg-mobius-v3","logic/qft_generators.h",
            "11. The tree joins ordered prefixes F_1 o ... o F_j at zero. By default each disk map translates by +/- (zeta(2j+1)-1)/2, rotates and contracts by 0.695."},
        [QFT_BASE_ZG_HANKEL]={L"Hankel Spectral Tree","zg-hankel-v3","logic/qft_generators.h",
            "12. By default, the descending eigenvalues of the odd-zeta Hankel matrix, scaled by 2*pi/trace, give the successive branching angles."},
        [QFT_BASE_ZG_SPIRAL]={L"Zeta Spiral","zg-spiral-v3","logic/qft_generators.h",
            "02. At each level j, the default spiral adds a shared drift of (pi/11)*2^(2j+1)*(zeta(2j+1)-1) to both signed turns of the six-root tree."},
        [QFT_BASE_ZG_CONCENTRIC]={L"Concentric Trees","zg-concentric-v3","logic/qft_generators.h",
            "03. For each of six layers m=0,...,5, the default construction scales the baseline tree by zeta(3)^(-m) and rotates it through 2*pi*m*(zeta(5)-1)."},
        [QFT_BASE_ZG_PRIME]={L"Prime Phase Tree","zg-prime-v3","logic/qft_generators.h",
            "05. By default, the j-th prime p_j determines the branching angle pi/7 + (pi/5)*sin(2*pi*p_j^j*zeta(2j+1))."},
        [QFT_BASE_ZG_COMMUTATOR]={L"Commutator Tree","zg-commutator-v3","logic/qft_generators.h",
            "13. A single affine tree joins ordered prefixes F_1 o ... o F_j at zero. By default F_j(z)=0.695*exp(+/-i*theta_j)*z +/- (zeta(2j+1)-1) using the same sign."},
        [QFT_BASE_ZG_BERNOULLI]={L"Bernoulli Points","zg-bernoulli-v3","logic/qft_generators.h",
            "14. The default point set assigns equal weight to all 2^d signed sums of 0.695^(j-1)*exp(2*pi*i*zeta(2j+1)), counting repeated endpoints."},
        [QFT_BASE_ZG_CRYSTAL]={L"Crystalline Tree","zg-crystal-v3","logic/qft_generators.h",
            "04. The area-preserving map (x,y) -> (x/u,u*y) acts on every edge. The default stretch is u=zeta(3)."},
        [QFT_BASE_ZG_EULER]={L"Euler Product Tree","zg-euler-v3","logic/qft_generators.h",
            "06. At level j, the default edge length is 0.695^(j-1) divided by the product of zeta(2q+1) for q=1,...,j."},
        [QFT_BASE_ZG_RESONANCE]={L"Resonance Tree","zg-resonance-v3","logic/qft_generators.h",
            "08. For m=3 the positive tail A_j=(3/3)^(2j+1)+(3/4)^(2j+1)+... gives the default branch angle pi/7 + (pi/5)*sin(2*pi*A_j)."},
        [QFT_BASE_ZETA_TREE]={L"Quarter Scale","zeta-tree-v1","logic/qft_zeta.h",
            "Rounds 30, 32, 36. Binary zeta angles on 21 roots. Default contraction 1/4. The clock moves root radius and orientation."},
        [QFT_BASE_ZETA_PACKET]={L"Periodic Addresses","zeta-packet-v1","logic/qft_zeta.h",
            "Round 36. Periodic sign sums warp both ends of a cyclic word shift on the circle."},
        [QFT_BASE_ZETA_TORUS]={L"Graded Forest","zeta-torus-v1","logic/qft_zeta.h",
            "Rounds 26 and 30. A seven-root tree is driven by graded powers of 2 and 3 on the odd-zeta torus."},
        [QFT_BASE_ZETA_NEWTON]={L"Fredholm Newton","zeta-newton-v1","logic/qft_zeta.h",
            "Round 34. Newton basins of the n=2,3,4 rank-one determinant with moving complex strength."},
        [QFT_BASE_ZETA_MEMORY]={L"Resolvent Echo","zeta-memory-v1","logic/qft_zeta.h",
            "Round 31. Two-pole cyclic resolvent in a quadratic orbit with displacement memory."},
        [QFT_BASE_ARCH_ECHO]={L"Echo Memory","archive-echo-v1","logic/qft_archive.h",
            "Quadratic orbit with a lagged displacement memory and a mixed feedback term."},
        [QFT_BASE_ARCH_GOLPHI]={L"GolPhi Lace","archive-golphi-v1","logic/qft_archive.h",
            "First four alternating odd poles of Phi(3z-4,1), iterated with complex gain and translation."},
        [QFT_BASE_ARCH_GP]={L"GP Newton Garden","archive-gp-v1","logic/qft_archive.h",
            "Relaxed Newton iteration for (1-z)(1+a*z+b*z^4), the first GP branching polynomial."},
        [QFT_BASE_ARCH_POTTS]={L"Potts Diamond","archive-potts-v1","logic/qft_archive.h",
            "Hierarchical Potts renormalization v -> s(s+2), s=v^2/(q+2v), with a moving complex q."},
        [QFT_BASE_ARCH_CAYLEY]={L"Cayley Defect","archive-cayley-v1","logic/qft_archive.h",
            "Quadratic iteration with the elliptic defect 4*a*z/(a+z)^2 at a moving double pole."},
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
        [QFT_BASE_MAP_LYNESS]={L"Lyness Pentagon","lyness-pentagon-v1","logic/qft_geometric_maps.h",
            "Alternate positive rational Lyness kicks (x,y)->(y,(a+y)/x). The unit autonomous map returns after five steps; the portrait reads return distance and drift of the fixed-stage invariant."},
        [QFT_BASE_MAP_HARPER]={L"Harper Gaps","harper-gaps-v1","logic/qft_geometric_maps.h",
            "Evaluate the characteristic Sturm recurrence for an open finite Harper chain with staggered onsite energies and alternating hoppings. Read spectral edges and the number of eigenvalues above the selected energy."},
        [QFT_BASE_MAP_REFRACTION]={L"Core Refraction","core-refraction-v1","logic/qft_geometric_maps.h",
            "Trace ray intersections and Snell steps through an eccentric dielectric core. At the outer shell, accumulate s-polarized transmission and keep the reflected part for further flights."},
        [QFT_BASE_MAP_MOBIUS]={L"M\u00f6bius Cascade","mobius-cascade-v1","logic/qft_geometric_maps.h",
            "Alternate two SU(1,1) disk transformations, composing the matrices before sampling. The views show Euclidean derivative magnitude, oriented sweep and terminal contours."},
        [QFT_BASE_MAP_GRASSMANN]={L"Grassmann Crossings","grassmann-crossings-v1","logic/qft_geometric_maps.h",
            "Transport a two-plane in four dimensions by a product of elementary shears. Its Plucker coordinates show loss of rank under projection, orientation and mixed-plane contours."},
        [QFT_BASE_MAP_ELLIPTIC_CHORDS]={L"Elliptic Chords","elliptic-chords-v1","logic/qft_structure_maps.h",
            "Alternate chord additions on a real elliptic curve. Read near-pole passages, branch sign and the displacement under repeated addition."},
        [QFT_BASE_MAP_JACOBI]={L"Jacobi Sweep","jacobi-sweep-v1","logic/qft_structure_maps.h",
            "Rotate a symmetric three by three matrix through cyclic pivot pairs. Read off-diagonal energy, the residual cross term and the contrast between diagonal entries."},
        [QFT_BASE_MAP_UMBILIC]={L"Umbilic Cascade","umbilic-cascade-v1","logic/qft_structure_maps.h",
            "Compose two elliptic umbilic maps with displaced centers. Propagate the full Jacobian to reveal critical folds, orientation and escape contours."},
        [QFT_BASE_MAP_HYPERBOLIC]={L"Hyperbolic Mirrors","hyperbolic-mirrors-v1","logic/qft_structure_maps.h",
            "Choose and reflect across moving geodesics in the Poincare disk. Read reflection activity, the most recent itinerary and edge proximity."},
        [QFT_BASE_MAP_LEE_YANG]={L"Lee\u2013Yang Zeros","lee-yang-zeros-v1","logic/qft_structure_maps.h",
            "Evaluate the partition polynomial of a finite ferromagnetic Ising ring at a complex fugacity. Read cancellation, angular log-magnitude slope and amplitude contours."},
        [QFT_BASE_MAP_COMPLEX_HENON]={L"Complex H\u00e9non Slice","complex-henon-slice-v1","logic/qft_advanced_maps.h",
            "Iterate z'=z^2+c-a*w and w'=z on a two-real-dimensional slice of complex phase space. Propagate the analytic horizontal tangent alongside the two complex states."},
        [QFT_BASE_MAP_TRACE]={L"Fibonacci Spectrum","fibonacci-spectrum-v1","logic/qft_advanced_maps.h",
            "Two unimodular transfer matrices initialize the half-traces of Fibonacci products. Iterate (x,y,z)->(2*x*y-z,x,y), reading trace bands, gaps, and the Fricke invariant."},
        [QFT_BASE_MAP_LENS]={L"Two-Plane Lensing","two-plane-lensing-v1","logic/qft_advanced_maps.h",
            "Alternate softened lens planes with tidal shear. Multiply the exact real Jacobians to resolve critical curves and orientation in the compound map."},
        [QFT_BASE_MAP_HOLONOMY]={L"Non-Abelian Loop","non-abelian-loop-v1","logic/qft_advanced_maps.h",
            "Alternate two pixel-dependent pairs of unit quaternions. Accumulate their ordered commutators U*V*U^-1*V^-1 and read the rotation deficit and oriented axis."},
        [QFT_BASE_MAP_RESONANCE]={L"Shear Resonance","shear-resonance-v1","logic/qft_advanced_maps.h",
            "Alternate compact periodic shears on the torus. Propagate the determinant-one variational map and observe its strain, trace threshold at absolute trace two, and return distance."},
        [QFT_BASE_MAP_LOZI]={L"Lozi Weave","lozi-weave-v1","logic/qft_runner_maps.h",
            "Alternate two translated Lozi maps. The absolute-value fold produces piecewise-affine itineraries; the image follows axis crossings, terminal side, and fold bands."},
        [QFT_BASE_MAP_TINKERBELL]={L"Tinkerbell Lobes","tinkerbell-lobes-v1","logic/qft_runner_maps.h",
            "Alternate two planar quadratic maps built from the complex square and independent real-linear terms. Observe the closest step, oriented sweep, and terminal contours."},
        [QFT_BASE_MAP_SPIRAL]={L"Cayley Spiral","cayley-spiral-v1","logic/qft_runner_maps.h",
            "Alternate two displaced radial Cayley rotations with contraction and translation. Read cumulative radial change, oriented sweep, and terminal radius."},
        [QFT_BASE_MAP_CAT]={L"Cat Transport","cat-transport-v1","logic/qft_runner_maps.h",
            "Alternate two determinant-one integer torus matrices and a periodic polynomial shear on a period-two torus. Observe wrapped displacement and terminal coordinates."},
        [QFT_BASE_MAP_RELAY]={L"Max-Plus Relay","max-plus-relay-v1","logic/qft_runner_maps.h",
            "Two alternating max-plus updates compare three channels with delayed incoming proposals, then subtract the largest channel as a common reference."},
        [QFT_BASE_MAP_HENON]={L"H\u00e9non Return","henon-return-v1","logic/qft_runner_maps.h",
            "Alternate two translated quadratic Henon maps. The portrait follows return distance, terminal side, and approach to the quadratic fold."},
        [QFT_BASE_MAP_MCMILLAN]={L"McMillan Exchange","mcmillan-exchange-v1","logic/qft_runner_maps.h",
            "Alternate two rational McMillan maps. A single fixed stage preserves x^2+y^2+x^2*y^2-mu*x*y about its center; alternating stages show the signed invariant change."},
        [QFT_BASE_MAP_ELLIPSE]={L"Elliptic Escape","elliptic-escape-v1","logic/qft_runner_maps.h",
            "Trace specular reflections inside an ellipse with two moving apertures. The quadratic boundary intersection uses its explicit nonzero root."},
        [QFT_BASE_MAP_CYCLIC]={L"Cyclic Exchange","cyclic-exchange-v1","logic/qft_runner_maps.h",
            "Exchange occupancy among three compartments through alternating antisymmetric pairwise rates. The update preserves total occupancy and keeps all shares nonnegative."},
        [QFT_BASE_MAP_MIRROR]={L"Three Mirror Walk","three-mirror-walk-v1","logic/qft_runner_maps.h",
            "Alternate two translations and reflect across the most violated triangle edge. Observe displacement, the ordered reflection word, and terminal coordinates."},
        [QFT_BASE_ORBIT_SOURCES]={L"Coherent Source Orbits","orbit-sources-v1","logic/qft_moving_fields.h",
            "After the reciprocal field shears, alternate two compact pairs of kicks whose strengths are sampled from coherent wave interference."},
        [QFT_BASE_ORBIT_CUSP]={L"Cusp Orbits","orbit-cusp-v1","logic/qft_moving_fields.h",
            "Apply the competing-front shears, then alternate two compact kicks driven by samples of the moving cubic cusp."},
        [QFT_BASE_ORBIT_DIPOLES]={L"Dipole Orbits","orbit-dipoles-v1","logic/qft_moving_fields.h",
            "After the coherent wave shears, alternate two compact kicks weighted by the local strength and polarity of the dipole field."},
        [QFT_BASE_ORBIT_FRONTS]={L"Arrival Orbits","orbit-fronts-v1","logic/qft_moving_fields.h",
            "After the dipole shears, alternate two compact kicks weighted by arrival gaps and the winning region."},
        [QFT_BASE_ORBIT_GRID]={L"Reciprocal Orbits","orbit-grid-v1","logic/qft_moving_fields.h",
            "After the cusp shears, alternate two compact kicks weighted by reciprocal grid proximity and orientation."},
        [QFT_BASE_LAYERED_SOURCES]={L"Sheared Coherent Sources","layered-sources-v1","logic/qft_moving_fields.h",
            "A moving reciprocal grid drives two successive shears of the sampling coordinates for coherent wave interference."},
        [QFT_BASE_LAYERED_CUSP]={L"Sheared Cusp Projection","layered-cusp-v1","logic/qft_moving_fields.h",
            "A moving first-arrival field shears the sampling coordinates of the cubic cusp and deforms its repeated-root curve."},
        [QFT_BASE_LAYERED_DIPOLES]={L"Sheared Dipole Nulls","layered-dipoles-v1","logic/qft_moving_fields.h",
            "A coherent three-source field drives successive shears of the softened dipole potential and gradient views."},
        [QFT_BASE_LAYERED_FRONTS]={L"Sheared Competing Fronts","layered-fronts-v1","logic/qft_moving_fields.h",
            "A rotating dipole field drives successive shears of the first-arrival coordinates. Meeting lines follow the resulting coordinate map."},
        [QFT_BASE_LAYERED_GRID]={L"Sheared Reciprocal Grid","layered-grid-v1","logic/qft_moving_fields.h",
            "A moving cubic cusp drives two successive shears before the reciprocal lattice is evaluated."},
        [QFT_BASE_COHERENT_SOURCES]={L"Coherent Sources","coherent-sources-v1","logic/qft_moving_fields.h",
            "Superpose three displaced circular wave phasors with independent wavenumbers and moving phases. The signal is the squared complex amplitude."},
        [QFT_BASE_CUSP_PROJECTION]={L"Cusp Projection","cusp-projection-v1","logic/qft_moving_fields.h",
            "Bend the control plane of s^3+u*s-v=0. The repeated-root curve has 4*u^3+27*v^2=0 and separates regions with one and three real roots."},
        [QFT_BASE_DIPOLE_NULLS]={L"Dipole Nulls","dipole-nulls-v1","logic/qft_moving_fields.h",
            "Add three moving softened dipole potentials (p dot r)/(r^2+a^2)^(3/2). Evaluate the analytic gradient and its magnitude."},
        [QFT_BASE_COMPETING_FRONTS]={L"Competing Fronts","competing-fronts-v1","logic/qft_moving_fields.h",
            "Four moving sources have different directional travel times. The gap between the two earliest arrivals measures proximity to a meeting line."},
        [QFT_BASE_RECIPROCAL_GRID]={L"Reciprocal Grid","reciprocal-grid-v1","logic/qft_moving_fields.h",
            "Add two displaced softened reciprocal maps to the identity, with one quarter-turned. Evaluate the deformed lattice and signed real Jacobian determinant."},
        [QFT_BASE_DENSITY_CLOUD_LIVE]={L"Five-Hotspot Cloud","five-hotspot-cloud-v2","logic/qft_five_body.h",
            "Five fixed-mass Plummer densities follow a continuously integrated five-body trajectory. Column density is the sum of M*a^2/(pi*(R^2+a^2)^2), with a=0.125. Restart resets model time to zero for the same seed."},
        [QFT_BASE_DENSITY_CLOUD]={L"Five-Hotspot Cloud","five-hotspot-cloud-v1","logic/qft_five_body.h",
            "Superpose five projected Plummer densities M*a^2/(pi*(R^2+a^2)^2) with a=0.125. The centers follow the seeded five-body Verlet trajectories. Each density profile keeps its mass and width."},
        [QFT_BASE_N_BODY]={L"N-Body Gravity","n-body-gravity-v1","logic/qft_n_body.h",
            "Integrate a seeded set of unequal point masses with softened Newtonian gravity. Body count sets the number of particles and restarts the seeded trajectory. The renderer shows dots, orbital trails, instantaneous speed, the softened potential and a 3D equipotential surface of its harmonic extension."},
        [QFT_BASE_FIVE_BODY]={L"Five-Body Gravity","five-body-gravity-v1","logic/qft_five_body.h",
            "Five seeded masses evolve in the plane with softened Newtonian gravity. Pair acceleration is m_j*(r_j-r_i)/(distance^2+0.125^2)^(3/2), integrated by fixed-step velocity Verlet. Replay 16 model time units."},
        [QFT_BASE_QG_PULSE_LENS]={L"Thin Lens","qg-pulse-thin-lens-v1","logic/qft_quantum_pulses.h",
            "After the penultimate kick, send (x,y) to (x,y-h*x). The following kick acts on that state; observe the local Jacobian channels."},
        [QFT_BASE_QG_PULSE_OCTUPOLE]={L"Octupole Kick","qg-pulse-octupole-v1","logic/qft_quantum_pulses.h",
            "After the penultimate kick, send (x,y) to (x,y-h*x^3/(1+x^2)). Read the Fubini-Study and phase transport diagnostics."},
        [QFT_BASE_QG_PULSE_CROSSED]={L"Crossed Shears","qg-pulse-crossed-shears-v1","logic/qft_quantum_pulses.h",
            "Apply x'=x+h*y/(1+y^2), then y'=y-h*x'/(1+x'^2) after the penultimate kick. Read consecutive Bargmann triangles."},
        [QFT_BASE_QG_PULSE_ELLIPTIC]={L"Elliptic Rotation","qg-pulse-elliptic-v1","logic/qft_quantum_pulses.h",
            "Conjugate a Cayley rotation with half-angle tangent h/2 by diag(1.6,1/1.6). Apply after the penultimate kick and compare the two phase clocks."},
        [QFT_BASE_QG_PULSE_VORTEX]={L"Paired Vortices","qg-pulse-paired-vortices-v1","logic/qft_quantum_pulses.h",
            "After the penultimate kick, rotate within two disjoint disks about opposite centers. The Cayley half-angle tangent is h/2 times a compact cubic taper. Read echo memory on the final kick."},
        [QFT_BASE_QG_JACOBIAN]={L"Jacobian Coherence","qg-jacobian-coherence-v4","logic/qft_quantum_geometry.h",
            "The normalized Wirtinger channels (p,s) give C=2*conj(p)*s and Z=|p|^2-|s|^2. Average C, Z-1, or the second finite difference of C divided by four."},
        [QFT_BASE_QG_FUBINI_STUDY]={L"Fubini-Study Distance","qg-fubini-study-v4","logic/qft_quantum_geometry.h",
            "Consecutive normalized channel states have squared projective distance |a0*b1-a1*b0|^2. Show that distance, the normalized Pancharatnam link minus one, or the square root of the distance."},
        [QFT_BASE_QG_BARGMANN]={L"Bargmann Curvature","qg-bargmann-curvature-v4","logic/qft_quantum_geometry.h",
            "Multiply three overlaps around the triangle of consecutive channel states. Average B-|B|, Im(B), or |B|."},
        [QFT_BASE_QG_CLOCK]={L"Phase-Clock Synchronization","qg-phase-clock-v4","logic/qft_quantum_geometry.h",
            "Compare the normalized spin-two coherence and the squared direction of the kick. Their relative phase h yields D=(1-Re(h))/2, visibility loss 1-sqrt(1-D), or holonomy h-1."},
        [QFT_BASE_QG_ECHO]={L"Echo-Memory Fidelity","qg-echo-memory-v4","logic/qft_quantum_geometry.h",
            "Use historical echo coefficient 0.86. Map radial and echo coordinates by beta(w)=w/(1+|w|) and compare the projective states (1,beta(w))."},
        [QFT_BASE_RHO_DYADIC]={L"Dyadic Proper-Time Oscillator","rho-dyadic-proper-time-binomial-kernel-v1","logic/qft_rho_dyadic.h",
            "The detector is Z_k=2^(-k*nu)*(Y+2^(-k)*X)^M. Columns span projective weight octaves. "
            "Each half holds one sector (nu=0 above nu=1), with integer proper-time steps 0 through 32 from top to bottom. "
            "The views show effective defect, relative depletion and normalized Hankel curvature."},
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

/* Replay matches each model's complete revision. V1 used display controls,
   v2 used fixed object parameters, and v3 evolves the object during transport. */
static inline const char *qft_recorded_revision(unsigned id,unsigned legacy_zg) {
    if (!legacy_zg || !qft_base_is_zeta_generator(id)) return qft_candidate_revision(id);
    static const char *const previous[][2]={
        [QFT_BASE_ZG_TREE-QFT_BASE_ZG_TREE]={"zg-tree-v1","zg-tree-v2"},
        [QFT_BASE_ZG_WREATH-QFT_BASE_ZG_TREE]={"zg-wreath-v1","zg-wreath-v2"},
        [QFT_BASE_ZG_GRADED-QFT_BASE_ZG_TREE]={"zg-graded-v1","zg-graded-v2"},
        [QFT_BASE_ZG_MOBIUS-QFT_BASE_ZG_TREE]={"zg-mobius-v1","zg-mobius-v2"},
        [QFT_BASE_ZG_HANKEL-QFT_BASE_ZG_TREE]={"zg-hankel-v1","zg-hankel-v2"},
        [QFT_BASE_ZG_SPIRAL-QFT_BASE_ZG_TREE]={"zg-spiral-v1","zg-spiral-v2"},
        [QFT_BASE_ZG_CONCENTRIC-QFT_BASE_ZG_TREE]={"zg-concentric-v1","zg-concentric-v2"},
        [QFT_BASE_ZG_PRIME-QFT_BASE_ZG_TREE]={"zg-prime-v1","zg-prime-v2"},
        [QFT_BASE_ZG_COMMUTATOR-QFT_BASE_ZG_TREE]={"zg-commutator-v1","zg-commutator-v2"},
        [QFT_BASE_ZG_BERNOULLI-QFT_BASE_ZG_TREE]={"zg-bernoulli-v1","zg-bernoulli-v2"},
        [QFT_BASE_ZG_CRYSTAL-QFT_BASE_ZG_TREE]={"zg-crystal-v1","zg-crystal-v2"},
        [QFT_BASE_ZG_EULER-QFT_BASE_ZG_TREE]={"zg-euler-v1","zg-euler-v2"},
        [QFT_BASE_ZG_RESONANCE-QFT_BASE_ZG_TREE]={"zg-resonance-v1","zg-resonance-v2"},
    };
    unsigned index=id-QFT_BASE_ZG_TREE;
    return index<sizeof previous/sizeof previous[0] && legacy_zg<=2 ? previous[index][legacy_zg-1] : NULL;
}

static inline const char *qft_zg_v1_revision(unsigned id) {
    return qft_base_is_zeta_generator(id)?qft_recorded_revision(id,1):NULL;
}

static inline const char *qft_zg_v2_revision(unsigned id) {
    return qft_base_is_zeta_generator(id)?qft_recorded_revision(id,2):NULL;
}

static inline const char *qft_zg_loop_description(unsigned legacy_zg) {
    return legacy_zg ? "Only transport animates the viewport." :
        "The loop evolves the object around the recorded slider centres. The camera stays fixed.";
}

static inline const wchar_t *qft_candidate_name(unsigned id) {return qft_candidate_info(id)->name;}

#define QFT_VIEW(tag,caption) {tag,L"QFT explorer \u00b7 " L##caption}
static inline const QftModelInfo *qft_model_info(unsigned id) {
    static const QftModelInfo models[]={
        [QFT_BASE_ZG_TREE]={"zg_tree",{
            QFT_VIEW("luminous","Zeta Torus Tree - Luminous"),
            QFT_VIEW("ink","Zeta Torus Tree - Ink on paper"),
            QFT_VIEW("detail","Zeta Torus Tree - Magnified detail") }},
        [QFT_BASE_ZG_WREATH]={"zg_wreath",{
            QFT_VIEW("luminous","Fourier Wreath - Luminous"),
            QFT_VIEW("ink","Fourier Wreath - Ink on paper"),
            QFT_VIEW("detail","Fourier Wreath - Magnified detail") }},
        [QFT_BASE_ZG_GRADED]={"zg_graded",{
            QFT_VIEW("luminous","Graded Torus Tree - Luminous"),
            QFT_VIEW("ink","Graded Torus Tree - Ink on paper"),
            QFT_VIEW("detail","Graded Torus Tree - Magnified detail") }},
        [QFT_BASE_ZG_MOBIUS]={"zg_mobius",{
            QFT_VIEW("luminous","M\u00f6bius Tree - Six rotations"),
            QFT_VIEW("ink","M\u00f6bius Tree - Single tree in ink"),
            QFT_VIEW("detail","M\u00f6bius Tree - Magnified detail") }},
        [QFT_BASE_ZG_HANKEL]={"zg_hankel",{
            QFT_VIEW("luminous","Hankel Spectral Tree - Luminous"),
            QFT_VIEW("ink","Hankel Spectral Tree - Ink on paper"),
            QFT_VIEW("detail","Hankel Spectral Tree - Magnified detail") }},
        [QFT_BASE_ZG_SPIRAL]={"zg_spiral",{
            QFT_VIEW("luminous","Zeta Spiral - Luminous"),
            QFT_VIEW("ink","Zeta Spiral - Ink on paper"),
            QFT_VIEW("detail","Zeta Spiral - Magnified detail") }},
        [QFT_BASE_ZG_CONCENTRIC]={"zg_concentric",{
            QFT_VIEW("luminous","Concentric Trees - Luminous"),
            QFT_VIEW("ink","Concentric Trees - Ink on paper"),
            QFT_VIEW("detail","Concentric Trees - Magnified detail") }},
        [QFT_BASE_ZG_PRIME]={"zg_prime",{
            QFT_VIEW("luminous","Prime Phase Tree - Luminous"),
            QFT_VIEW("ink","Prime Phase Tree - Ink on paper"),
            QFT_VIEW("detail","Prime Phase Tree - Magnified detail") }},
        [QFT_BASE_ZG_COMMUTATOR]={"zg_commutator",{
            QFT_VIEW("luminous","Commutator Tree - Luminous"),
            QFT_VIEW("ink","Commutator Tree - Ink on paper"),
            QFT_VIEW("detail","Commutator Tree - Magnified detail") }},
        [QFT_BASE_ZG_BERNOULLI]={"zg_bernoulli",{
            QFT_VIEW("luminous","Bernoulli Points - Luminous"),
            QFT_VIEW("ink","Bernoulli Points - Ink on paper"),
            QFT_VIEW("detail","Bernoulli Points - Magnified detail") }},
        [QFT_BASE_ZG_CRYSTAL]={"zg_crystal",{
            QFT_VIEW("luminous","Crystalline Tree - Luminous"),
            QFT_VIEW("ink","Crystalline Tree - Ink on paper"),
            QFT_VIEW("detail","Crystalline Tree - Magnified detail") }},
        [QFT_BASE_ZG_EULER]={"zg_euler",{
            QFT_VIEW("luminous","Euler Product Tree - Luminous"),
            QFT_VIEW("ink","Euler Product Tree - Ink on paper"),
            QFT_VIEW("detail","Euler Product Tree - Magnified detail") }},
        [QFT_BASE_ZG_RESONANCE]={"zg_resonance",{
            QFT_VIEW("luminous","Resonance Tree - Luminous"),
            QFT_VIEW("ink","Resonance Tree - Ink on paper"),
            QFT_VIEW("detail","Resonance Tree - Magnified detail") }},
        [QFT_BASE_ZETA_TREE]={"zeta_tree",{
            QFT_VIEW("portrait","Quarter Scale - Portrait"),
            QFT_VIEW("ink","Quarter Scale - Ink on paper"),
            QFT_VIEW("joints","Quarter Scale - Junctions") }},
        [QFT_BASE_ZETA_PACKET]={"zeta_packet",{
            QFT_VIEW("portrait","Periodic Addresses - Portrait"),
            QFT_VIEW("ink","Periodic Addresses - Ink on paper"),
            QFT_VIEW("shift_three","Periodic Addresses - Triple shift") }},
        [QFT_BASE_ZETA_TORUS]={"zeta_torus",{
            QFT_VIEW("portrait","Graded Forest - Portrait"),
            QFT_VIEW("ink","Graded Forest - Ink on paper"),
            QFT_VIEW("joints","Graded Forest - Junctions") }},
        [QFT_BASE_ZETA_NEWTON]={"zeta_newton",{
            QFT_VIEW("portrait","Fredholm Newton - Portrait"),
            QFT_VIEW("phase","Fredholm Newton - Endpoint phase"),
            QFT_VIEW("traps","Fredholm Newton - Orbit traps") }},
        [QFT_BASE_ZETA_MEMORY]={"zeta_memory",{
            QFT_VIEW("portrait","Resolvent Echo - Portrait"),
            QFT_VIEW("phase","Resolvent Echo - Endpoint phase"),
            QFT_VIEW("traps","Resolvent Echo - Orbit traps") }},
        [QFT_BASE_ARCH_ECHO]={"archive_echo",{
            QFT_VIEW("portrait","Echo Memory - Portrait"),
            QFT_VIEW("phase","Echo Memory - Endpoint phase"),
            QFT_VIEW("traps","Echo Memory - Line and circle traps") }},
        [QFT_BASE_ARCH_GOLPHI]={"archive_golphi",{
            QFT_VIEW("portrait","GolPhi Lace - Portrait"),
            QFT_VIEW("phase","GolPhi Lace - Endpoint phase"),
            QFT_VIEW("traps","GolPhi Lace - Line and circle traps") }},
        [QFT_BASE_ARCH_GP]={"archive_gp",{
            QFT_VIEW("portrait","GP Newton Garden - Portrait"),
            QFT_VIEW("phase","GP Newton Garden - Endpoint phase"),
            QFT_VIEW("traps","GP Newton Garden - Line and circle traps") }},
        [QFT_BASE_ARCH_POTTS]={"archive_potts",{
            QFT_VIEW("portrait","Potts Diamond - Portrait"),
            QFT_VIEW("phase","Potts Diamond - Endpoint phase"),
            QFT_VIEW("traps","Potts Diamond - Line and circle traps") }},
        [QFT_BASE_ARCH_CAYLEY]={"archive_cayley",{
            QFT_VIEW("portrait","Cayley Defect - Portrait"),
            QFT_VIEW("phase","Cayley Defect - Endpoint phase"),
            QFT_VIEW("traps","Cayley Defect - Line and circle traps") }},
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
        [QFT_BASE_MAP_LYNESS]={"lyness_pentagon",{
            QFT_VIEW("return","Lyness Pentagon - Return Defect"),QFT_VIEW("drift","Lyness Pentagon - Invariant Drift"),
            QFT_VIEW("terminal","Lyness Pentagon - Terminal Contours") }},
        [QFT_BASE_MAP_HARPER]={"harper_gaps",{
            QFT_VIEW("edges","Harper Gaps - Spectral Edges"),QFT_VIEW("count","Harper Gaps - Eigenvalue Count"),
            QFT_VIEW("determinant","Harper Gaps - Determinant Contours") }},
        [QFT_BASE_MAP_REFRACTION]={"core_refraction",{
            QFT_VIEW("critical","Core Refraction - Critical Incidence"),QFT_VIEW("exit","Core Refraction - Exit Direction"),
            QFT_VIEW("travel","Core Refraction - Travel Contours") }},
        [QFT_BASE_MAP_MOBIUS]={"mobius_cascade",{
            QFT_VIEW("stretch","M\u00f6bius Cascade - Euclidean Stretch"),QFT_VIEW("sweep","M\u00f6bius Cascade - Oriented Sweep"),
            QFT_VIEW("terminal","M\u00f6bius Cascade - Terminal Contours") }},
        [QFT_BASE_MAP_GRASSMANN]={"grassmann_crossings",{
            QFT_VIEW("crossings","Grassmann Crossings - Projection Rank"),QFT_VIEW("orientation","Grassmann Crossings - Orientation"),
            QFT_VIEW("planes","Grassmann Crossings - Plucker Contours") }},
        [QFT_BASE_MAP_ELLIPTIC_CHORDS]={"elliptic_chords",{
            QFT_VIEW("poles","Elliptic Chords - Pole Passages"),QFT_VIEW("branch","Elliptic Chords - Branch Sign"),
            QFT_VIEW("displacement","Elliptic Chords - Return Displacement") }},
        [QFT_BASE_MAP_JACOBI]={"jacobi_sweep",{
            QFT_VIEW("residual","Jacobi Sweep - Off-diagonal Energy"),QFT_VIEW("cross_term","Jacobi Sweep - Residual Cross Term"),
            QFT_VIEW("diagonal","Jacobi Sweep - Diagonal Contrast") }},
        [QFT_BASE_MAP_UMBILIC]={"umbilic_cascade",{
            QFT_VIEW("folds","Umbilic Cascade - Critical Folds"),QFT_VIEW("orientation","Umbilic Cascade - Orientation"),
            QFT_VIEW("escape","Umbilic Cascade - Escape Contours") }},
        [QFT_BASE_MAP_HYPERBOLIC]={"hyperbolic_mirrors",{
            QFT_VIEW("reflections","Hyperbolic Mirrors - Reflection Activity"),QFT_VIEW("itinerary","Hyperbolic Mirrors - Itinerary"),
            QFT_VIEW("edges","Hyperbolic Mirrors - Edge Contours") }},
        [QFT_BASE_MAP_LEE_YANG]={"lee_yang_zeros",{
            QFT_VIEW("zeros","Lee\u2013Yang Zeros - Partition Cancellation"),QFT_VIEW("angular","Lee\u2013Yang Zeros - Angular Slope"),
            QFT_VIEW("amplitude","Lee\u2013Yang Zeros - Amplitude Contours") }},
        [QFT_BASE_MAP_COMPLEX_HENON]={"complex_henon_slice",{
            QFT_VIEW("stretch","Complex H\u00e9non Slice - Tangent Stretch"),QFT_VIEW("side","Complex H\u00e9non Slice - Terminal Side"),
            QFT_VIEW("escape","Complex H\u00e9non Slice - Escape Contours") }},
        [QFT_BASE_MAP_TRACE]={"fibonacci_spectrum",{
            QFT_VIEW("bands","Fibonacci Spectrum - Band Edges"),QFT_VIEW("gaps","Fibonacci Spectrum - Bands and Gaps"),
            QFT_VIEW("invariant","Fibonacci Spectrum - Trace Contours") }},
        [QFT_BASE_MAP_LENS]={"two_plane_lensing",{
            QFT_VIEW("critical","Two-Plane Lensing - Critical Curves"),QFT_VIEW("orientation","Two-Plane Lensing - Orientation"),
            QFT_VIEW("source","Two-Plane Lensing - Source Contours") }},
        [QFT_BASE_MAP_HOLONOMY]={"non_abelian_loop",{
            QFT_VIEW("deficit","Non-Abelian Loop - Rotation Deficit"),QFT_VIEW("axis","Non-Abelian Loop - Oriented Axis"),
            QFT_VIEW("holonomy","Non-Abelian Loop - Holonomy Contours") }},
        [QFT_BASE_MAP_RESONANCE]={"shear_resonance",{
            QFT_VIEW("strain","Shear Resonance - Tangent Strain"),QFT_VIEW("threshold","Shear Resonance - Trace Threshold"),
            QFT_VIEW("return","Shear Resonance - Return Contours") }},
        [QFT_BASE_MAP_LOZI]={"lozi_weave",{
            QFT_VIEW("crossings","Lozi Weave - Axis Crossings"),QFT_VIEW("side","Lozi Weave - Terminal Side"),
            QFT_VIEW("bands","Lozi Weave - Fold Bands") }},
        [QFT_BASE_MAP_TINKERBELL]={"tinkerbell_lobes",{
            QFT_VIEW("step","Tinkerbell Lobes - Step Proximity"),QFT_VIEW("sweep","Tinkerbell Lobes - Oriented Sweep"),
            QFT_VIEW("terminal","Tinkerbell Lobes - Terminal Contours") }},
        [QFT_BASE_MAP_SPIRAL]={"cayley_spiral",{
            QFT_VIEW("radial","Cayley Spiral - Radial Variation"),QFT_VIEW("sweep","Cayley Spiral - Oriented Sweep"),
            QFT_VIEW("terminal","Cayley Spiral - Terminal Contours") }},
        [QFT_BASE_MAP_CAT]={"cat_transport",{
            QFT_VIEW("displacement","Cat Transport - Wrapped Displacement"),QFT_VIEW("difference","Cat Transport - Coordinate Difference"),
            QFT_VIEW("terminal","Cat Transport - Terminal Contours") }},
        [QFT_BASE_MAP_RELAY]={"max_plus_relay",{
            QFT_VIEW("spread","Max-Plus Relay - Signal Spread"),QFT_VIEW("bias","Max-Plus Relay - Channel Bias"),
            QFT_VIEW("trace","Max-Plus Relay - Relay Contours") }},
        [QFT_BASE_MAP_HENON]={"henon_return",{
            QFT_VIEW("return","H\u00e9non Return - Return Distance"),QFT_VIEW("side","H\u00e9non Return - Terminal Side"),
            QFT_VIEW("fold","H\u00e9non Return - Fold Contours") }},
        [QFT_BASE_MAP_MCMILLAN]={"mcmillan_exchange",{
            QFT_VIEW("drift","McMillan Exchange - Invariant Drift"),QFT_VIEW("polarity","McMillan Exchange - Drift Polarity"),
            QFT_VIEW("terminal","McMillan Exchange - Terminal Contours") }},
        [QFT_BASE_MAP_ELLIPSE]={"elliptic_escape",{
            QFT_VIEW("escape","Elliptic Escape - Reflections to Escape"),QFT_VIEW("aperture","Elliptic Escape - Exit Aperture"),
            QFT_VIEW("travel","Elliptic Escape - Flight Contours") }},
        [QFT_BASE_MAP_CYCLIC]={"cyclic_exchange",{
            QFT_VIEW("occupancy","Cyclic Exchange - Largest Share"),QFT_VIEW("imbalance","Cyclic Exchange - Occupancy Imbalance"),
            QFT_VIEW("transfer","Cyclic Exchange - Transfer Contours") }},
        [QFT_BASE_MAP_MIRROR]={"three_mirror_walk",{
            QFT_VIEW("travel","Three Mirror Walk - Displacement"),QFT_VIEW("word","Three Mirror Walk - Reflection Word"),
            QFT_VIEW("terminal","Three Mirror Walk - Terminal Contours") }},
        [QFT_BASE_ORBIT_SOURCES]={"orbit_sources",{
            QFT_VIEW("intensity","Coherent Source Orbits - Intensity"),QFT_VIEW("amplitude","Coherent Source Orbits - Amplitude"),
            QFT_VIEW("intensity_contours","Coherent Source Orbits - Intensity Contours") }},
        [QFT_BASE_ORBIT_CUSP]={"orbit_cusp",{
            QFT_VIEW("envelope","Cusp Orbits - Envelope"),QFT_VIEW("root_regions","Cusp Orbits - Root Regions"),
            QFT_VIEW("discriminant","Cusp Orbits - Discriminant") }},
        [QFT_BASE_ORBIT_DIPOLES]={"orbit_dipoles",{
            QFT_VIEW("gradient","Dipole Orbits - Field Strength"),QFT_VIEW("potential","Dipole Orbits - Potential Polarity"),
            QFT_VIEW("equipotentials","Dipole Orbits - Equipotentials") }},
        [QFT_BASE_ORBIT_FRONTS]={"orbit_fronts",{
            QFT_VIEW("meeting_lines","Arrival Orbits - Meeting Lines"),QFT_VIEW("arrival_regions","Arrival Orbits - Arrival Regions"),
            QFT_VIEW("travel_time","Arrival Orbits - Travel Time") }},
        [QFT_BASE_ORBIT_GRID]={"orbit_grid",{
            QFT_VIEW("warped_grid","Reciprocal Orbits - Warped Grid"),QFT_VIEW("orientation","Reciprocal Orbits - Jacobian"),
            QFT_VIEW("diagonals","Reciprocal Orbits - Mapped Diagonals") }},
        [QFT_BASE_LAYERED_SOURCES]={"layered_sources",{
            QFT_VIEW("intensity","Sheared Coherent Sources - Intensity"),QFT_VIEW("amplitude","Sheared Coherent Sources - Amplitude"),
            QFT_VIEW("intensity_contours","Sheared Coherent Sources - Intensity Contours") }},
        [QFT_BASE_LAYERED_CUSP]={"layered_cusp",{
            QFT_VIEW("envelope","Sheared Cusp Projection - Envelope"),QFT_VIEW("root_regions","Sheared Cusp Projection - Root Regions"),
            QFT_VIEW("discriminant","Sheared Cusp Projection - Discriminant") }},
        [QFT_BASE_LAYERED_DIPOLES]={"layered_dipoles",{
            QFT_VIEW("gradient","Sheared Dipole Nulls - Field Strength"),QFT_VIEW("potential","Sheared Dipole Nulls - Potential Polarity"),
            QFT_VIEW("equipotentials","Sheared Dipole Nulls - Equipotentials") }},
        [QFT_BASE_LAYERED_FRONTS]={"layered_fronts",{
            QFT_VIEW("meeting_lines","Sheared Competing Fronts - Meeting Lines"),QFT_VIEW("arrival_regions","Sheared Competing Fronts - Arrival Regions"),
            QFT_VIEW("travel_time","Sheared Competing Fronts - Travel Time") }},
        [QFT_BASE_LAYERED_GRID]={"layered_grid",{
            QFT_VIEW("warped_grid","Sheared Reciprocal Grid - Warped Grid"),QFT_VIEW("orientation","Sheared Reciprocal Grid - Jacobian"),
            QFT_VIEW("diagonals","Sheared Reciprocal Grid - Mapped Diagonals") }},
        [QFT_BASE_COHERENT_SOURCES]={"coherent_sources",{
            QFT_VIEW("intensity","Coherent Sources - Intensity"),QFT_VIEW("amplitude","Coherent Sources - Real Amplitude"),
            QFT_VIEW("intensity_contours","Coherent Sources - Intensity Contours") }},
        [QFT_BASE_CUSP_PROJECTION]={"cusp_projection",{
            QFT_VIEW("envelope","Cusp Projection - Envelope"),QFT_VIEW("root_regions","Cusp Projection - Root Regions"),
            QFT_VIEW("discriminant","Cusp Projection - Discriminant") }},
        [QFT_BASE_DIPOLE_NULLS]={"dipole_nulls",{
            QFT_VIEW("gradient","Dipole Nulls - Field Strength"),QFT_VIEW("potential","Dipole Nulls - Potential Polarity"),
            QFT_VIEW("equipotentials","Dipole Nulls - Equipotentials") }},
        [QFT_BASE_COMPETING_FRONTS]={"competing_fronts",{
            QFT_VIEW("meeting_lines","Competing Fronts - Meeting Lines"),QFT_VIEW("arrival_regions","Competing Fronts - Arrival Regions"),
            QFT_VIEW("travel_time","Competing Fronts - Travel Time") }},
        [QFT_BASE_RECIPROCAL_GRID]={"reciprocal_grid",{
            QFT_VIEW("warped_grid","Reciprocal Grid - Warped Grid"),QFT_VIEW("orientation","Reciprocal Grid - Jacobian"),
            QFT_VIEW("diagonals","Reciprocal Grid - Mapped Diagonals") }},
        [QFT_BASE_DENSITY_CLOUD_LIVE]={"five_hotspot_cloud_live",{
            QFT_VIEW("density","Five-Hotspot Cloud - Column Density"),QFT_VIEW("composition","Five-Hotspot Cloud - Composition"),
            QFT_VIEW("density_contours","Five-Hotspot Cloud - Density Contours") }},
        [QFT_BASE_DENSITY_CLOUD]={"five_hotspot_cloud",{
            QFT_VIEW("density","Five-Hotspot Cloud - Column Density"),QFT_VIEW("composition","Five-Hotspot Cloud - Composition"),
            QFT_VIEW("density_contours","Five-Hotspot Cloud - Density Contours") }},
        [QFT_BASE_N_BODY]={"n_body_gravity",{
            QFT_VIEW("orbits","N-Body Gravity - Orbits"),QFT_VIEW("dots","N-Body Gravity - Dots"),
            QFT_VIEW("speed","N-Body Gravity - Speed"),QFT_VIEW("potential","N-Body Gravity - Potential"),
            QFT_VIEW("herglotz","N-Body Gravity - Herglotz 3D") }},
        [QFT_BASE_FIVE_BODY]={"five_body_gravity",{
            QFT_VIEW("orbits","Five-Body Gravity - Orbits"),QFT_VIEW("potential","Five-Body Gravity - Potential"),
            QFT_VIEW("acceleration","Five-Body Gravity - Acceleration") }},
        [QFT_BASE_QG_PULSE_LENS]={"qg_pulse_thin_lens",{
            QFT_VIEW("coherence","Thin Lens - Coherence"),QFT_VIEW("polar_defect","Thin Lens - Polar Defect"),
            QFT_VIEW("acceleration","Thin Lens - Bloch Acceleration") }},
        [QFT_BASE_QG_PULSE_OCTUPOLE]={"qg_pulse_octupole",{
            QFT_VIEW("infidelity","Octupole Kick - Fubini-Study"),QFT_VIEW("transport","Octupole Kick - Pancharatnam Transport"),
            QFT_VIEW("distance","Octupole Kick - Chordal Distance") }},
        [QFT_BASE_QG_PULSE_CROSSED]={"qg_pulse_crossed_shears",{
            QFT_VIEW("curvature","Crossed Shears - Bargmann Curvature"),QFT_VIEW("orientation","Crossed Shears - Bargmann Orientation"),
            QFT_VIEW("triangle_visibility","Crossed Shears - Triangle Visibility") }},
        [QFT_BASE_QG_PULSE_ELLIPTIC]={"qg_pulse_elliptic",{
            QFT_VIEW("sync_defect","Elliptic Rotation - Clock Synchronization"),QFT_VIEW("visibility_loss","Elliptic Rotation - Visibility Loss"),
            QFT_VIEW("holonomy","Elliptic Rotation - Clock Holonomy") }},
        [QFT_BASE_QG_PULSE_VORTEX]={"qg_pulse_paired_vortices",{
            QFT_VIEW("memory_infidelity","Paired Vortices - Echo Fidelity"),QFT_VIEW("memory_distance","Paired Vortices - Echo Distance"),
            QFT_VIEW("memory_displacement","Paired Vortices - Echo Displacement") }},
        [QFT_BASE_QG_JACOBIAN]={"qg_jacobian_coherence",{
            QFT_VIEW("coherence","Jacobian Coherence"),QFT_VIEW("polar_defect","Bloch Polar Defect"),
            QFT_VIEW("acceleration","Bloch Acceleration") }},
        [QFT_BASE_QG_FUBINI_STUDY]={"qg_fubini_study",{
            QFT_VIEW("infidelity","Fubini-Study Squared Distance"),QFT_VIEW("transport","Pancharatnam Transport"),
            QFT_VIEW("distance","Fubini-Study Chordal Distance") }},
        [QFT_BASE_QG_BARGMANN]={"qg_bargmann_curvature",{
            QFT_VIEW("curvature","Bargmann Curvature"),QFT_VIEW("orientation","Bargmann Orientation"),
            QFT_VIEW("triangle_visibility","Bargmann Triangle Visibility") }},
        [QFT_BASE_QG_CLOCK]={"qg_phase_clock",{
            QFT_VIEW("sync_defect","Phase-Clock Synchronization"),QFT_VIEW("visibility_loss","Phase-Clock Visibility Loss"),
            QFT_VIEW("holonomy","Phase-Clock Holonomy") }},
        [QFT_BASE_QG_ECHO]={"qg_echo_memory",{
            QFT_VIEW("memory_infidelity","Echo-Memory Fidelity Defect"),QFT_VIEW("memory_distance","Echo-Memory Chordal Distance"),
            QFT_VIEW("memory_displacement","Echo-Memory Displacement") }},
        [QFT_BASE_RHO_DYADIC]={"rho_dyadic_proper_time",{
            QFT_VIEW("effective_defect","Oscillator effective defect"),
            QFT_VIEW("relative_depletion","Oscillator relative depletion"),
            QFT_VIEW("hankel_curvature","Oscillator Hankel curvature") }},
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
