#include "qft_rho_batch.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

static long double ld_abs(long double value) {
    return value < 0.0L ? -value : value;
}

static void check(int condition, const char *label) {
    if (!condition) {
        fprintf(stderr, "RHO dyadic: %s\n", label);
        exit(1);
    }
}

static void close_to(
    double actual,
    long double expected,
    long double tolerance,
    const char *label
) {
    long double error = ld_abs((long double)actual - expected);
    long double scale = 1.0L + ld_abs(expected);
    if (!(error <= tolerance * scale)) {
        fprintf(
            stderr,
            "RHO dyadic: %s: %.17g, expected %.21Lg\n",
            label,
            actual,
            expected
        );
        exit(1);
    }
}

static long double power_u(long double value, unsigned exponent) {
    long double result = 1.0L;
    while (exponent != 0u) {
        if ((exponent & 1u) != 0u) result *= value;
        value *= value;
        exponent >>= 1u;
    }
    return result;
}

static unsigned long long choose_u(unsigned n, unsigned k) {
    unsigned j;
    unsigned long long result = 1u;
    if (k > n - k) k = n - k;
    for (j = 1u; j <= k; ++j)
        result = result * (unsigned long long)(n - k + j) / j;
    return result;
}

typedef struct {
    long double z0, z1, z2, loss, curvature;
} DirectReference;

static DirectReference direct_reference(
    long double x_weight,
    long double y_weight,
    unsigned degree,
    unsigned sector,
    unsigned step
) {
    DirectReference out = {0.0L, 0.0L, 0.0L, 0.0L, 0.0L};
    long double amplitude[QFT_RHO_MAX_DEGREE + 1u];
    long double ratio[QFT_RHO_MAX_DEGREE + 1u];
    long double scale = x_weight > y_weight ? x_weight : y_weight;
    long double p = 1.0L;
    unsigned n, i, j;

    x_weight /= scale;
    y_weight /= scale;
    for (j = 0u; j < step; ++j) p *= 0.5L;

    for (n = 0u; n <= degree; ++n) {
        long double base = (long double)choose_u(degree, n);
        unsigned exponent;
        base *= power_u(x_weight, n);
        base *= power_u(y_weight, degree - n);
        amplitude[n] = base * power_u(p, n + sector);
        ratio[n] = 1.0L;
        exponent = n + sector;
        while (exponent-- != 0u) ratio[n] *= 0.5L;
        out.z0 += amplitude[n];
        out.z1 += amplitude[n] * ratio[n];
        out.z2 += amplitude[n] * ratio[n] * ratio[n];
        out.loss += amplitude[n] * (1.0L - ratio[n]);
    }

    for (i = 0u; i <= degree; ++i) {
        for (j = i + 1u; j <= degree; ++j) {
            long double difference = ratio[i] - ratio[j];
            out.curvature += amplitude[i] * amplitude[j] * difference * difference;
        }
    }
    return out;
}

static void compare_oracle(
    double x_weight,
    double y_weight,
    unsigned degree,
    unsigned sector,
    unsigned step
) {
    QftRhoDyadicResult got = qft_rho_dyadic_evaluate(
        x_weight,
        y_weight,
        degree,
        sector,
        step
    );
    DirectReference reference = direct_reference(
        x_weight, y_weight, degree, sector, step
    );
    long double z0 = reference.z0;
    long double z1 = reference.z1;
    long double z2 = reference.z2;
    long double loss = reference.loss;
    long double curvature = reference.curvature;
    long double effective = loss / z1;
    long double depletion = curvature / (z2 * loss);

    check(got.valid != 0u, "oracle case must be valid");
    close_to(got.z0, z0, 4e-14L, "z0 direct binomial sum");
    close_to(got.z1, z1, 4e-14L, "z1 direct binomial sum");
    close_to(got.z2, z2, 4e-14L, "z2 direct binomial sum");
    close_to(got.loss, loss, 5e-14L, "positive loss factorization");
    close_to(got.curvature, curvature, 7e-14L, "positive curvature factorization");
    close_to(got.effective_defect, effective, 8e-14L, "effective defect");
    close_to(got.relative_depletion, depletion, 2e-12L, "relative depletion");
    check(got.loss > 0.0, "positive loss");
    check(got.curvature >= 0.0, "nonnegative log-convex curvature");
    check(got.relative_depletion >= 0.0 && got.relative_depletion <= 1.0,
          "relative depletion in unit interval");
}

static void exact_vectors(void) {
    QftRhoDyadicResult vacuum = qft_rho_dyadic_evaluate(1.0, 1.0, 1u, 0u, 0u);
    QftRhoDyadicResult excited = qft_rho_dyadic_evaluate(1.0, 1.0, 1u, 1u, 0u);

    check(vacuum.valid != 0u, "vacuum exact vector valid");
    close_to(vacuum.z0, 2.0L, 0.0L, "vacuum z0");
    close_to(vacuum.z1, 1.5L, 0.0L, "vacuum z1");
    close_to(vacuum.z2, 1.25L, 0.0L, "vacuum z2");
    close_to(vacuum.loss, 0.5L, 0.0L, "vacuum loss");
    close_to(vacuum.curvature, 0.25L, 0.0L, "vacuum curvature");
    close_to(vacuum.effective_defect, 1.0L / 3.0L, 2e-16L, "vacuum defect");
    close_to(vacuum.relative_depletion, 0.4L, 2e-16L, "vacuum depletion");

    check(excited.valid != 0u, "excited exact vector valid");
    close_to(excited.z0, 2.0L, 0.0L, "excited z0");
    close_to(excited.z1, 0.75L, 0.0L, "excited z1");
    close_to(excited.z2, 0.3125L, 0.0L, "excited z2");
    close_to(excited.loss, 1.25L, 0.0L, "excited loss");
    close_to(excited.curvature, 0.0625L, 0.0L, "excited curvature");
    close_to(excited.effective_defect, 5.0L / 3.0L, 3e-16L, "excited defect");
    close_to(excited.relative_depletion, 0.16L, 3e-16L, "excited depletion");
}

static void scale_invariance(void) {
    QftRhoDyadicResult base = qft_rho_dyadic_evaluate(3.0, 7.0, 9u, 1u, 6u);
    QftRhoDyadicResult large = qft_rho_dyadic_evaluate(3e200, 7e200, 9u, 1u, 6u);
    QftRhoDyadicResult small = qft_rho_dyadic_evaluate(3e-200, 7e-200, 9u, 1u, 6u);

    check(base.valid && large.valid && small.valid, "scale vectors valid");
    close_to(large.effective_defect, base.effective_defect, 2e-15L,
             "large projective scaling");
    close_to(small.effective_defect, base.effective_defect, 2e-15L,
             "small projective scaling");
    close_to(large.relative_depletion, base.relative_depletion, 2e-15L,
             "large depletion scaling");
    close_to(small.relative_depletion, base.relative_depletion, 2e-15L,
             "small depletion scaling");
}

static void recurrence_identity(void) {
    QftRhoDyadicResult current = qft_rho_dyadic_evaluate(2.0, 5.0, 12u, 1u, 9u);
    QftRhoDyadicResult next = qft_rho_dyadic_evaluate(2.0, 5.0, 12u, 1u, 10u);
    long double predicted;

    check(current.valid && next.valid, "recurrence vectors valid");
    predicted = (long double)current.effective_defect *
        (1.0L - (long double)current.relative_depletion);
    close_to(next.effective_defect, predicted, 2e-13L,
             "multiplicative depletion recurrence");
}

static void invalid_inputs(void) {
    const union { uint64_t bits; double value; } inf_bits = { UINT64_C(0x7ff0000000000000) };
    const union { uint64_t bits; double value; } nan_bits = { UINT64_C(0x7ff8000000000000) };
    const double inf = inf_bits.value;
    const double nan_value = nan_bits.value;
    check(!qft_rho_dyadic_evaluate(0.0, 0.0, 1u, 0u, 0u).valid,
          "zero homogeneous pair rejected");
    check(!qft_rho_dyadic_evaluate(-1.0, 1.0, 1u, 0u, 0u).valid,
          "negative weight rejected");
    check(!qft_rho_dyadic_evaluate(1.0, 1.0, 0u, 0u, 0u).valid,
          "zero degree rejected");
    check(!qft_rho_dyadic_evaluate(1.0, 1.0, 17u, 0u, 0u).valid,
          "large degree rejected");
    check(!qft_rho_dyadic_evaluate(1.0, 1.0, 1u, 2u, 0u).valid,
          "sector rejected");
    check(!qft_rho_dyadic_evaluate(1.0, 1.0, 1u, 0u, 33u).valid,
          "step rejected");
    check(!qft_rho_dyadic_evaluate(inf, 1.0, 1u, 0u, 0u).valid,
          "infinity rejected");
    check(!qft_rho_dyadic_evaluate(nan_value, 1.0, 1u, 0u, 0u).valid,
          "NaN rejected");
    check(!qft_rho_dyadic_evaluate(0.0, 1.0, 4u, 0u, 3u).valid,
          "stationary zero-loss state has undefined relative depletion");
}

static void binary64_limits(void) {
    QftRhoDyadicResult pure = qft_rho_dyadic_evaluate(1.0,0.0,16u,1u,32u);
    check(pure.valid && pure.z2==0x1p-578 && pure.relative_depletion==0.0,
          "last pure-state step retains its positive detector");
    close_to(pure.effective_defect,131071.0L,0.0L,"pure-state effective defect");

    QftRhoDyadicResult tiny_x = qft_rho_dyadic_evaluate(0x1p-1074,0x1p1023,16u,0u,32u);
    check(tiny_x.valid && tiny_x.loss==0.0 && tiny_x.relative_depletion==0.5,
          "positive vacuum loss below binary64 range still defines depletion");

    QftRhoDyadicResult tiny_y = qft_rho_dyadic_evaluate(0x1p30,0x1p-1074,1u,1u,32u);
    check(tiny_y.valid && tiny_y.curvature==0.0 && tiny_y.relative_depletion==0x1.4p-1072,
          "scaled detector retains subnormal depletion when raw curvature rounds to zero");
}

static void batch_equivalence(void) {
    QftRhoSeed seeds[5] = {
        {1.0, 1.0},
        {3.0, 7.0},
        {0.125, 9.0},
        {13.0, 0.25},
        {0.0, 4.0}
    };
    QftRhoDyadicResult batch[5];
    unsigned i;

    qft_rho_dyadic_evaluate_batch(seeds, 5u, 8u, 1u, 7u, batch);
    for (i = 0u; i < 5u; ++i) {
        QftRhoDyadicResult scalar = qft_rho_dyadic_evaluate(
            seeds[i].x_weight,
            seeds[i].y_weight,
            8u,
            1u,
            7u
        );
        check(batch[i].valid == scalar.valid, "batch validity");
        close_to(batch[i].z0, scalar.z0, 0.0L, "batch z0");
        close_to(batch[i].z1, scalar.z1, 0.0L, "batch z1");
        close_to(batch[i].z2, scalar.z2, 0.0L, "batch z2");
        close_to(batch[i].loss, scalar.loss, 0.0L, "batch loss");
        close_to(batch[i].curvature, scalar.curvature, 0.0L, "batch curvature");
    }
}

static uint64_t next_random(uint64_t *state) {
    *state = *state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
    return *state;
}

static void deterministic_sweep(void) {
    uint64_t state = UINT64_C(0x72686f6479616469);
    unsigned i;
    for (i = 0u; i < 2048u; ++i) {
        uint64_t a = next_random(&state);
        uint64_t b = next_random(&state);
        uint64_t c = next_random(&state);
        double x_weight = (double)(1u + (unsigned)(a & UINT64_C(0xffff))) / 257.0;
        double y_weight = (double)(1u + (unsigned)(b & UINT64_C(0xffff))) / 509.0;
        unsigned degree = 1u + (unsigned)(c & UINT64_C(15));
        unsigned sector = (unsigned)((c >> 8) & UINT64_C(1));
        unsigned step = (unsigned)((c >> 16) % UINT64_C(33));
        compare_oracle(x_weight, y_weight, degree, sector, step);
    }
}

int main(void) {
    static const struct {
        double x_weight;
        double y_weight;
        unsigned degree;
        unsigned sector;
        unsigned step;
    } cases[] = {
        {1.0, 1.0, 2u, 0u, 0u},
        {1.0, 1.0, 2u, 1u, 0u},
        {3.0, 7.0, 5u, 0u, 3u},
        {3.0, 7.0, 5u, 1u, 3u},
        {0.125, 9.0, 16u, 0u, 12u},
        {13.0, 0.25, 16u, 1u, 12u},
        {1e-200, 1e200, 8u, 1u, 32u}
    };
    unsigned i;

    exact_vectors();
    scale_invariance();
    recurrence_identity();
    invalid_inputs();
    binary64_limits();
    batch_equivalence();
    deterministic_sweep();

    for (i = 0u; i < sizeof cases / sizeof *cases; ++i) {
        compare_oracle(
            cases[i].x_weight,
            cases[i].y_weight,
            cases[i].degree,
            cases[i].sector,
            cases[i].step
        );
    }

    puts("PASS RHO dyadic: closed form, oracle, scaling, recurrence and batch");
    return 0;
}
