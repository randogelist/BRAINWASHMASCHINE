#ifndef RHO_DYADIC_PROPER_TIME_BINOMIAL_REFERENCE_H
#define RHO_DYADIC_PROPER_TIME_BINOMIAL_REFERENCE_H

/*
 * B-Tier reference arithmetic for
 * rho-dyadic-proper-time-binomial-kernel-v1.
 *
 * This header is intentionally not wired into the active logic build.
 * It has not yet been compiled, audited against a higher-precision oracle,
 * translated to HIP, or benchmarked.
 *
 * Hot arithmetic: +, -, *, /, integer loops and comparisons only.
 * No <math.h> function is required.
 */

typedef struct {
    double z0;
    double z1;
    double z2;
    double loss;
    double curvature;
    double effective_defect;
    double relative_depletion;
    unsigned valid;
} RhoDyadicResult;

static inline double rho_unsigned_power(double x, unsigned n) {
    double y = 1.0;
    while (n != 0u) {
        if ((n & 1u) != 0u) y *= x;
        x *= x;
        n >>= 1u;
    }
    return y;
}

/* Returns u^(m-1) + u^(m-2)v + ... + v^(m-1), for m >= 1. */
static inline double rho_divided_difference(double u, double v, unsigned m) {
    double term = 1.0;
    double sum = 0.0;
    unsigned j;
    for (j = 0u; j < m; ++j) {
        sum = u * sum + term;
        term *= v;
    }
    return sum;
}

/*
 * Preconditions:
 *   X >= 0, Y >= 0, X + Y > 0
 *   1 <= degree <= 16
 *   sector is 0 or 1
 *   step <= 32
 *
 * X and Y are projectively normalized inside the evaluator. Consequently,
 * z0/z1/z2 are homogeneous representatives, not the unscaled detector
 * magnitudes. The dimensionless outputs are invariant under the scaling.
 */
static inline RhoDyadicResult rho_dyadic_reference(
    double X,
    double Y,
    unsigned degree,
    unsigned sector,
    unsigned step
) {
    RhoDyadicResult out = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0u};
    double scale;
    double p;
    double A, B, C;
    double AM, BM, CM;
    double ab_sum, shell_sum;
    double factor;
    unsigned j;

    if (!(X >= 0.0) || !(Y >= 0.0)) return out;
    if (degree == 0u || degree > 16u) return out;
    if (sector > 1u || step > 32u) return out;

    scale = X > Y ? X : Y;
    if (!(scale > 0.0)) return out;

    X /= scale;
    Y /= scale;

    p = 1.0;
    for (j = 0u; j < step; ++j) p *= 0.5;

    A = Y + p * X;
    B = Y + (0.5 * p) * X;
    C = Y + (0.25 * p) * X;

    AM = rho_unsigned_power(A, degree);
    BM = rho_unsigned_power(B, degree);
    CM = rho_unsigned_power(C, degree);

    out.z0 = AM;
    out.z1 = BM;
    out.z2 = CM;

    if (sector != 0u) {
        out.z0 *= p;
        out.z1 *= 0.5 * p;
        out.z2 *= 0.25 * p;
    }

    shell_sum = rho_divided_difference(A * C, B * B, degree);
    factor = 0.25 * p * X * Y;
    if (sector != 0u) factor *= 0.25 * p * p;
    out.curvature = factor * shell_sum;

    ab_sum = rho_divided_difference(A, B, degree);
    if (sector == 0u) {
        out.loss = (0.5 * p * X) * ab_sum;
    } else {
        /* p*(A^M - B^M/2), written as a positive expression. */
        out.loss = 0.5 * p * (AM + (A - B) * ab_sum);
    }

    if (!(out.z1 > 0.0) || !(out.z2 > 0.0)) return out;

    out.effective_defect = out.loss / out.z1;

    if (out.loss > 0.0) {
        out.relative_depletion =
            out.curvature / (out.z2 * out.loss);
        out.valid = 1u;
    }

    return out;
}

#endif
