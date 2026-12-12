#ifndef QFT_RHO_DYADIC_H
#define QFT_RHO_DYADIC_H

/*
 * Active scalar arithmetic for
 * rho-dyadic-proper-time-binomial-kernel-v1.
 *
 * The operator is intentionally independent of rendering, controls and
 * device state.  The hot path uses +, -, *, /, comparisons and bounded
 * integer loops only.  It does not include or require <math.h>.
 */
#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_RHO_INLINE static __attribute__((device,always_inline)) inline
#else
#define QFT_RHO_INLINE static inline
#endif

enum {
    QFT_RHO_MAX_DEGREE = 16,
    QFT_RHO_MAX_STEP = 32
};

typedef struct {
    double z0;
    double z1;
    double z2;
    double loss;
    double curvature;
    double effective_defect;
    double relative_depletion;
    unsigned valid;
} QftRhoDyadicResult;

QFT_RHO_INLINE int qft_rho_finite(double value) {
    const double largest = 0x1.fffffffffffffp+1023;
    return value == value && value <= largest && value >= -largest;
}

QFT_RHO_INLINE double qft_rho_unsigned_power(double value, unsigned exponent) {
    double result = 1.0;
    while (exponent != 0u) {
        if ((exponent & 1u) != 0u) result *= value;
        value *= value;
        exponent >>= 1u;
    }
    return result;
}

/* value^(degree-1) + value^(degree-2)*other + ... + other^(degree-1). */
QFT_RHO_INLINE double qft_rho_divided_difference(
    double value,
    double other,
    unsigned degree
) {
    double term = 1.0;
    double sum = 0.0;
    unsigned j;
    for (j = 0u; j < degree; ++j) {
        sum = value * sum + term;
        term *= other;
    }
    return sum;
}

QFT_RHO_INLINE int qft_rho_parameters_valid(
    double x_weight,
    double y_weight,
    unsigned degree,
    unsigned sector,
    unsigned step
) {
    return qft_rho_finite(x_weight) && qft_rho_finite(y_weight) &&
           x_weight >= 0.0 && y_weight >= 0.0 &&
           (x_weight > 0.0 || y_weight > 0.0) &&
           degree >= 1u && degree <= QFT_RHO_MAX_DEGREE &&
           sector <= 1u && step <= QFT_RHO_MAX_STEP;
}

/*
 * Evaluate the projective binomial detector.
 *
 * Inputs:
 *   x_weight, y_weight : nonnegative homogeneous Schwinger weights
 *   degree             : total occupation M, 1..16
 *   sector             : 0 includes the vacuum, 1 is vacuum-orthogonal
 *   step               : dyadic proper-time step k, 0..32
 *
 * The weights are divided by their maximum before the degree powers are
 * formed.  z0, z1 and z2 are therefore homogeneous representatives at
 * steps k, k+1 and k+2.  All dimensionless ratios are scale invariant.
 */
QFT_RHO_INLINE QftRhoDyadicResult qft_rho_dyadic_evaluate(
    double x_weight,
    double y_weight,
    unsigned degree,
    unsigned sector,
    unsigned step
) {
    QftRhoDyadicResult out = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0u};
    double scale;
    double p = 1.0;
    double a, b, c, r1, r2, scale_z;
    double x_share, y_share, loss_fraction, curvature_fraction, ab_sum, shell_sum;
    unsigned j;

    if (!qft_rho_parameters_valid(x_weight, y_weight, degree, sector, step))
        return out;

    const int has_x = x_weight > 0.0;
    const double original_y = y_weight;
    scale = x_weight > y_weight ? x_weight : y_weight;
    x_weight /= scale;
    y_weight /= scale;

    for (j = 0u; j < step; ++j) p *= 0.5;

    a = y_weight + p * x_weight;
    b = y_weight + (0.5 * p) * x_weight;
    c = y_weight + (0.25 * p) * x_weight;

    b /= a;
    c /= a;
    r1 = qft_rho_unsigned_power(b, degree);
    r2 = qft_rho_unsigned_power(c, degree);
    x_share = (x_weight / a) * p;
    /* A subnormal Y/scale can become normal enough to represent after
       division by a. In that case divide the original Y only once. */
    y_share = y_weight < 0x1p-1022 && original_y > 0.0 ? original_y / (a * scale) : y_weight / a;
    ab_sum = qft_rho_divided_difference(1.0, b, degree);
    shell_sum = qft_rho_divided_difference(c, b * b, degree);
    loss_fraction = x_share * (0.5 * ab_sum);
    curvature_fraction = x_share * (0.25 * y_share * shell_sum);
    scale_z = qft_rho_unsigned_power(a, degree);

    if (sector != 0u) {
        scale_z *= p;
        r1 *= 0.5;
        r2 *= 0.25;
        loss_fraction = 0.5 * (1.0 + loss_fraction);
        curvature_fraction *= 0.25;
        out.relative_depletion = (x_share * (0.0625 * shell_sum / r2 / loss_fraction)) * y_share;
    } else if (has_x) {
        /* Cancel the common x_share before division. It can round to zero
           even when the mathematically defined ratio is near one half. */
        out.relative_depletion = (0.5 * y_share * shell_sum / ab_sum) / r2;
    }

    out.z0 = scale_z;
    out.z1 = scale_z * r1;
    out.z2 = scale_z * r2;
    out.loss = scale_z * loss_fraction;
    out.curvature = (curvature_fraction * scale_z) * scale_z;
    out.effective_defect = loss_fraction / r1;
    out.valid = sector != 0u || has_x;

    return out;
}

#undef QFT_RHO_INLINE
#endif
