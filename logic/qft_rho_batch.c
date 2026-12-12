#include "qft_rho_batch.h"

void qft_rho_dyadic_evaluate_batch(
    const QftRhoSeed *restrict seeds,
    size_t count,
    unsigned degree,
    unsigned sector,
    unsigned step,
    QftRhoDyadicResult *restrict out
) {
    size_t i;
    for (i = 0u; i < count; ++i) {
        out[i] = qft_rho_dyadic_evaluate(
            seeds[i].x_weight,
            seeds[i].y_weight,
            degree,
            sector,
            step
        );
    }
}
