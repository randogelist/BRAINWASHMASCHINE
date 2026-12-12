#ifndef QFT_RHO_EQUIVALENCE_H
#define QFT_RHO_EQUIVALENCE_H
#include "rho_portrait.h"

enum { QFT_RHO_CHECK_PAIRS=12, QFT_RHO_CHECK_COUNT=QFT_RHO_CHECK_PAIRS*QFT_RHO_MAX_DEGREE*QFT_RHO_BANDS };

#ifdef __HIP_DEVICE_COMPILE__
__attribute__((device))
#endif
static inline QftRhoDyadicResult qft_rho_check_sample(unsigned i) {
    const double weights[QFT_RHO_CHECK_PAIRS][2]={
        {0.,0.}, {0.,1.}, {1.,0.}, {1.,1.}, {3.,7.}, {13.,.125},
        {0x1p1023,0x1p1022}, {0x1p-1022,0x1p-1021},
        {0x1p-1074,0x1p1023}, {0x1p1023,0x1p-1074},
        {0x1p30,0x1p-1074}, {0x1p-1074,0x1p-1074}
    };
    const double *pair=weights[i / (QFT_RHO_MAX_DEGREE*QFT_RHO_BANDS)];
    unsigned degree=i % QFT_RHO_MAX_DEGREE + 1;
    unsigned band=(i / QFT_RHO_MAX_DEGREE) % QFT_RHO_BANDS;
    return qft_rho_dyadic_evaluate(pair[0],pair[1],degree,band / QFT_RHO_STEPS,band % QFT_RHO_STEPS);
}

#endif
