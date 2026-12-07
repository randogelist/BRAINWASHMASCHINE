#include "frontdoor_model.h"

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void fd_set_error(char *error, size_t error_size, const char *message) {
    if (error && error_size) {
        snprintf(error, error_size, "%s", message);
    }
}

static int fd_pow3_u32(uint32_t exponent, uint32_t *out) {
    uint32_t value = 1U;
    uint32_t i;
    for (i = 0U; i < exponent; ++i) {
        if (value > UINT32_MAX / 3U) {
            return 0;
        }
        value *= 3U;
    }
    *out = value;
    return 1;
}

static uint32_t fd_gcd_u32(uint32_t a, uint32_t b) {
    while (b) {
        uint32_t r = a % b;
        a = b;
        b = r;
    }
    return a ? a : 1U;
}

static void fd_level_init(fd_level_data *level) {
    memset(level, 0, sizeof(*level));
    fd_big_init(&level->a);
    fd_big_init(&level->q);
    fd_big_init(&level->ratio);
    fd_big_init(&level->power_ceiling);
    fd_big_init(&level->weight);
    fd_big_init(&level->alphabet);
    fd_big_init(&level->digit_span);
}

static void fd_level_free(fd_level_data *level) {
    fd_big_free(&level->a);
    fd_big_free(&level->q);
    fd_big_free(&level->ratio);
    fd_big_free(&level->power_ceiling);
    fd_big_free(&level->weight);
    fd_big_free(&level->alphabet);
    fd_big_free(&level->digit_span);
}

static int fd_big_max(fd_big *out, const fd_big *a, const fd_big *b) {
    return fd_big_copy(out, fd_big_cmp(a, b) >= 0 ? a : b);
}

static int fd_big_min(fd_big *out, const fd_big *a, const fd_big *b) {
    return fd_big_copy(out, fd_big_cmp(a, b) <= 0 ? a : b);
}

static int fd_build_level(fd_level_data *level, uint32_t base, uint32_t n,
                          fd_fraction theta, char *error, size_t error_size) {
    fd_big square_a;
    fd_big tmp;
    fd_big half_ratio;
    fd_big square_weight;
    fd_big max_weight;
    fd_big q_power;
    int ok = 0;
    uint32_t exponent3;
    uint64_t square_scalar;
    fd_big_init(&square_a);
    fd_big_init(&tmp);
    fd_big_init(&half_ratio);
    fd_big_init(&square_weight);
    fd_big_init(&max_weight);
    fd_big_init(&q_power);
    level->index = n;
    if (!fd_pow3_u32(n + 1U, &exponent3)) {
        fd_set_error(error, error_size, "3^(n+1) exceeded the exact plotting bound");
        goto done;
    }
    level->exponent3 = exponent3;
    if (!fd_big_pow_u32(&level->a, base, exponent3)) {
        fd_set_error(error, error_size, "unable to construct b^(3^(n+1))");
        goto done;
    }
    if (!fd_big_copy(&level->q, &level->a) || !fd_big_add_u32(&level->q, 1U)) {
        fd_set_error(error, error_size, "unable to construct q_n");
        goto done;
    }
    if (!fd_big_mul(&square_a, &level->a, &level->a)
        || !fd_big_sub(&tmp, &square_a, &level->a)
        || !fd_big_copy(&level->ratio, &tmp)
        || !fd_big_add_u32(&level->ratio, 1U)) {
        fd_set_error(error, error_size, "unable to construct r_n=a_n^2-a_n+1");
        goto done;
    }
    if (theta.numerator == 0U) {
        if (!fd_big_set_u64(&level->power_ceiling, 1U)) {
            fd_set_error(error, error_size, "unable to store ceil(q_n^theta)=1");
            goto done;
        }
    } else {
        if (!fd_big_pow(&q_power, &level->q, theta.numerator)
            || !fd_big_ceil_nth_root(&level->power_ceiling, &q_power,
                                     theta.denominator)) {
            fd_set_error(error, error_size, "unable to compute exact ceil(q_n^theta)");
            goto done;
        }
    }
    if (!fd_big_copy(&half_ratio, &level->ratio)) {
        fd_set_error(error, error_size, "unable to store the half-ratio bound");
        goto done;
    }
    fd_big_rshift1(&half_ratio);
    square_scalar = (uint64_t)(n + 3U) * (uint64_t)(n + 3U);
    if (!fd_big_set_u64(&square_weight, square_scalar)
        || !fd_big_max(&max_weight, &square_weight, &level->power_ceiling)
        || !fd_big_min(&level->weight, &half_ratio, &max_weight)) {
        fd_set_error(error, error_size, "unable to construct w_n");
        goto done;
    }
    if (fd_big_is_zero(&level->weight)
        || !fd_big_div(&level->alphabet, &level->ratio, &level->weight)) {
        fd_set_error(error, error_size, "unable to construct M_n=floor(r_n/w_n)");
        goto done;
    }
    if (fd_big_cmp_u32(&level->alphabet, 2U) < 0) {
        fd_set_error(error, error_size, "the computed FRONTDOOR alphabet has fewer than two digits");
        goto done;
    }
    if (!fd_big_copy(&level->digit_span, &level->alphabet)
        || !fd_big_sub_u32(&level->digit_span, 1U)) {
        fd_set_error(error, error_size, "unable to construct D_n=M_n-1");
        goto done;
    }
    level->log2_ratio = fd_big_log2(&level->ratio);
    level->log2_digit_span = fd_big_log2(&level->digit_span);
    ok = 1;
done:
    fd_big_free(&square_a);
    fd_big_free(&tmp);
    fd_big_free(&half_ratio);
    fd_big_free(&square_weight);
    fd_big_free(&max_weight);
    fd_big_free(&q_power);
    return ok;
}

int fd_model_build(fd_model *model, uint32_t base, fd_fraction s, uint32_t max_level,
                   char *error, size_t error_size) {
    uint32_t n;
    uint32_t theta_num;
    uint32_t theta_den;
    uint32_t g;
    if (!model || base < 2U || base > 16U || max_level > FD_MAX_LEVEL
        || !s.denominator || s.denominator > 32U || s.numerator > s.denominator) {
        fd_set_error(error, error_size,
                     "expected 2<=b<=16, 0<=s<=1, denominator<=32, and max level<=4");
        return 0;
    }
    memset(model, 0, sizeof(*model));
    model->base = base;
    g = fd_gcd_u32(s.numerator, s.denominator);
    model->s = (fd_fraction){s.numerator / g, s.denominator / g};
    model->max_level = max_level;
    theta_num = 2U * (s.denominator - s.numerator);
    theta_den = s.denominator + 2U * s.numerator;
    g = fd_gcd_u32(theta_num, theta_den);
    model->theta.numerator = theta_num / g;
    model->theta.denominator = theta_den / g;
    for (n = 0U; n <= max_level; ++n) {
        fd_level_init(&model->level[n]);
        if (!fd_build_level(&model->level[n], base, n, model->theta,
                            error, error_size)) {
            uint32_t i;
            for (i = 0U; i <= n; ++i) {
                fd_level_free(&model->level[i]);
            }
            return 0;
        }
    }
    return 1;
}

void fd_model_free(fd_model *model) {
    uint32_t n;
    if (!model) {
        return;
    }
    for (n = 0U; n <= model->max_level && n <= FD_MAX_LEVEL; ++n) {
        fd_level_free(&model->level[n]);
    }
    memset(model, 0, sizeof(*model));
}

int fd_plot_packet_build(fd_plot_packet *packet, const fd_model *model,
                         uint32_t level, uint32_t tail,
                         char *error, size_t error_size) {
    uint32_t ell;
    long double cumulative_log_ratio = 0.0L;
    if (!packet || !model || tail == 0U || tail > FD_MAX_TAIL
        || level > model->max_level || tail - 1U > model->max_level - level) {
        fd_set_error(error, error_size,
                     "plot packet requires 1<=tail<=5 and level+tail-1 within the built model");
        return 0;
    }
    memset(packet, 0, sizeof(*packet));
    packet->level = level;
    packet->tail = tail;
    packet->coefficient[0] = 1.0L;
    packet->coefficient_sum = 1.0L;
    for (ell = 1U; ell < tail; ++ell) {
        long double log2_coefficient;
        cumulative_log_ratio += model->level[level + ell].log2_ratio;
        log2_coefficient = model->level[level + ell].log2_digit_span
                         - model->level[level].log2_digit_span
                         - cumulative_log_ratio;
        if (log2_coefficient < (long double)(LDBL_MIN_EXP - 8)) {
            packet->coefficient[ell] = 0.0L;
        } else {
            packet->coefficient[ell] = exp2l(log2_coefficient);
        }
        packet->coefficient_sum += packet->coefficient[ell];
    }
    if (!(packet->coefficient_sum > 0.0L) || !isfinite(packet->coefficient_sum)) {
        fd_set_error(error, error_size, "invalid finite-stage affine normalization");
        return 0;
    }
    return 1;
}

long double fd_model_sample_coordinate(const fd_model *model,
                                       const fd_plot_packet *packet,
                                       uint64_t *rng_state,
                                       fd_big *scratch_digit) {
    long double sum = 0.0L;
    uint32_t ell;
    for (ell = 0U; ell < packet->tail; ++ell) {
        const fd_level_data *level = &model->level[packet->level + ell];
        long double normalized_digit;
        if (!fd_big_random_below(scratch_digit, &level->alphabet, rng_state)) {
            return -1.0L;
        }
        normalized_digit = fd_big_ratio(scratch_digit, &level->digit_span);
        if (normalized_digit < 0.0L) {
            normalized_digit = 0.0L;
        }
        if (normalized_digit > 1.0L) {
            normalized_digit = 1.0L;
        }
        sum += packet->coefficient[ell] * normalized_digit;
    }
    sum /= packet->coefficient_sum;
    if (sum < 0.0L) {
        sum = 0.0L;
    }
    if (sum > 1.0L) {
        sum = 1.0L;
    }
    return sum;
}
