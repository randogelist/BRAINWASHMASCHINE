#ifndef QFT_RHO_BATCH_H
#define QFT_RHO_BATCH_H

#include <stddef.h>
#include "qft_rho_dyadic.h"

typedef struct {
    double x_weight;
    double y_weight;
} QftRhoSeed;

void qft_rho_dyadic_evaluate_batch(
    const QftRhoSeed *restrict seeds,
    size_t count,
    unsigned degree,
    unsigned sector,
    unsigned step,
    QftRhoDyadicResult *restrict out
);

#endif
