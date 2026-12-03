#ifndef QFT_REVIEW_BATCH_H
#define QFT_REVIEW_BATCH_H

#include "../logic/qft_base.h"

enum { QFT_REVIEW_MAX_ITEMS=5 };
typedef struct { unsigned size; unsigned ids[QFT_REVIEW_MAX_ITEMS]; } QftReviewBatch;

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

static const QftReviewBatch qft_review_seeded={5,{
    QFT_BASE_WITNESS_RELAY,QFT_BASE_SCHUR_DISK,QFT_BASE_CONE_COCYCLE,
    QFT_BASE_FOURIER_ATLAS,QFT_BASE_SYLVESTER_GATE
}};

#endif
