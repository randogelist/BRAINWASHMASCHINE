#ifndef QFT_REVIEW_BATCH_H
#define QFT_REVIEW_BATCH_H

#include "../logic/qft_base.h"

enum { QFT_REVIEW_MAX_ITEMS=100, QFT_REVIEW_BENCH_ITEMS=5 };
typedef struct { unsigned size; unsigned ids[QFT_REVIEW_MAX_ITEMS]; } QftReviewBatch;

static const QftReviewBatch qft_review_zeta_generators={5,{
    QFT_BASE_ZG_TREE,
    QFT_BASE_ZG_WREATH,
    QFT_BASE_ZG_GRADED,
    QFT_BASE_ZG_MOBIUS,
    QFT_BASE_ZG_HANKEL
}};

static const QftReviewBatch qft_review_zeta_generators_2={5,{
    QFT_BASE_ZG_SPIRAL,
    QFT_BASE_ZG_CONCENTRIC,
    QFT_BASE_ZG_PRIME,
    QFT_BASE_ZG_COMMUTATOR,
    QFT_BASE_ZG_BERNOULLI
}};

static const QftReviewBatch qft_review_zeta_generators_3={3,{
    QFT_BASE_ZG_CRYSTAL,
    QFT_BASE_ZG_EULER,
    QFT_BASE_ZG_RESONANCE
}};

static const QftReviewBatch qft_review_zeta={5,{
    QFT_BASE_ZETA_TREE,
    QFT_BASE_ZETA_PACKET,
    QFT_BASE_ZETA_TORUS,
    QFT_BASE_ZETA_NEWTON,
    QFT_BASE_ZETA_MEMORY
}};

static const QftReviewBatch qft_review_archive={5,{
    QFT_BASE_ARCH_ECHO,
    QFT_BASE_ARCH_GOLPHI,
    QFT_BASE_ARCH_GP,
    QFT_BASE_ARCH_POTTS,
    QFT_BASE_ARCH_CAYLEY
}};

static const QftReviewBatch qft_review_wedges={5,{
    QFT_BASE_WEDGE_CLOVER,QFT_BASE_WEDGE_MIRROR,QFT_BASE_WEDGE_ECHO,
    QFT_BASE_WEDGE_FOLD,QFT_BASE_WEDGE_GATE
}};
static const QftReviewBatch qft_review_structures={4,{
    QFT_BASE_CIRCLE_PACKING,QFT_BASE_GOLAY_PAIR,QFT_BASE_OPEN_BAKER,QFT_BASE_MENGER_SECTION
}};

static const QftReviewBatch qft_review_admission={2,{QFT_BASE_ADMISSION_ORBIT,QFT_BASE_ADMISSION_SHELL}};

static const QftReviewBatch qft_review_dynamics={5,{
    QFT_BASE_KICKED_ROTOR,QFT_BASE_BLINKING_VORTEX,QFT_BASE_SCATTERING_WALK,
    QFT_BASE_KICKED_SPIN,QFT_BASE_ECHO_LATTICE
}};

static const QftReviewBatch qft_review_quantum_pulses={5,{
    QFT_BASE_QG_PULSE_LENS,QFT_BASE_QG_PULSE_OCTUPOLE,QFT_BASE_QG_PULSE_CROSSED,
    QFT_BASE_QG_PULSE_ELLIPTIC,QFT_BASE_QG_PULSE_VORTEX
}};

static const QftReviewBatch qft_review_quantum={5,{
    QFT_BASE_QG_JACOBIAN,QFT_BASE_QG_FUBINI_STUDY,QFT_BASE_QG_BARGMANN,
    QFT_BASE_QG_CLOCK,QFT_BASE_QG_ECHO
}};

static const QftReviewBatch qft_review_five_body={1,{QFT_BASE_FIVE_BODY}};
static const QftReviewBatch qft_review_n_body={1,{QFT_BASE_N_BODY}};
static const QftReviewBatch qft_review_density_cloud={1,{QFT_BASE_DENSITY_CLOUD_LIVE}};
static const QftReviewBatch qft_review_moving_fields={5,{
    QFT_BASE_COHERENT_SOURCES,QFT_BASE_CUSP_PROJECTION,QFT_BASE_DIPOLE_NULLS,
    QFT_BASE_COMPETING_FRONTS,QFT_BASE_RECIPROCAL_GRID
}};
static const QftReviewBatch qft_review_layered_fields={5,{
    QFT_BASE_LAYERED_SOURCES,QFT_BASE_LAYERED_CUSP,QFT_BASE_LAYERED_DIPOLES,
    QFT_BASE_LAYERED_FRONTS,QFT_BASE_LAYERED_GRID
}};
static const QftReviewBatch qft_review_runner_maps_05={5,{
    QFT_BASE_MAP_ELLIPTIC_CHORDS,QFT_BASE_MAP_JACOBI,QFT_BASE_MAP_UMBILIC,QFT_BASE_MAP_HYPERBOLIC,QFT_BASE_MAP_LEE_YANG
}};
static const QftReviewBatch qft_review_runner_maps_04={5,{
    QFT_BASE_MAP_LYNESS,QFT_BASE_MAP_HARPER,QFT_BASE_MAP_REFRACTION,QFT_BASE_MAP_MOBIUS,QFT_BASE_MAP_GRASSMANN
}};
static const QftReviewBatch qft_review_runner_maps_03={5,{
    QFT_BASE_MAP_COMPLEX_HENON,QFT_BASE_MAP_TRACE,QFT_BASE_MAP_LENS,QFT_BASE_MAP_HOLONOMY,QFT_BASE_MAP_RESONANCE
}};
static const QftReviewBatch qft_review_runner_maps_02={5,{
    QFT_BASE_MAP_LOZI,QFT_BASE_MAP_TINKERBELL,QFT_BASE_MAP_SPIRAL,QFT_BASE_MAP_CAT,QFT_BASE_MAP_RELAY
}};
static const QftReviewBatch qft_review_runner_maps={5,{
    QFT_BASE_MAP_HENON,QFT_BASE_MAP_MCMILLAN,QFT_BASE_MAP_ELLIPSE,QFT_BASE_MAP_CYCLIC,QFT_BASE_MAP_MIRROR
}};
static const QftReviewBatch qft_review_orbit_fields={5,{
    QFT_BASE_ORBIT_SOURCES,QFT_BASE_ORBIT_CUSP,QFT_BASE_ORBIT_DIPOLES,
    QFT_BASE_ORBIT_FRONTS,QFT_BASE_ORBIT_GRID
}};
static const QftReviewBatch qft_review_density_cloud_loop={1,{QFT_BASE_DENSITY_CLOUD}};

static const QftReviewBatch qft_review_rho={1,{QFT_BASE_RHO_DYADIC}};

static const QftReviewBatch qft_review_seeded={5,{
    QFT_BASE_WITNESS_RELAY,QFT_BASE_SCHUR_DISK,QFT_BASE_CONE_COCYCLE,
    QFT_BASE_FOURIER_ATLAS,QFT_BASE_SYLVESTER_GATE
}};

#endif
