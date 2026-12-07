#include "frontdoor_bigint.h"

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void fd_big_normalize(fd_big *x) {
    while (x->len > 0 && x->limb[x->len - 1] == 0U) {
        --x->len;
    }
}

static int fd_big_reserve(fd_big *x, size_t capacity) {
    uint32_t *next;
    size_t new_cap;
    if (capacity <= x->cap) {
        return 1;
    }
    new_cap = x->cap ? x->cap : 2U;
    while (new_cap < capacity) {
        if (new_cap > (SIZE_MAX / 2U)) {
            return 0;
        }
        new_cap *= 2U;
    }
    next = (uint32_t *)realloc(x->limb, new_cap * sizeof(uint32_t));
    if (!next) {
        return 0;
    }
    if (new_cap > x->cap) {
        memset(next + x->cap, 0, (new_cap - x->cap) * sizeof(uint32_t));
    }
    x->limb = next;
    x->cap = new_cap;
    return 1;
}

static void fd_big_swap(fd_big *a, fd_big *b) {
    fd_big tmp = *a;
    *a = *b;
    *b = tmp;
}

static int fd_big_sub_inplace(fd_big *a, const fd_big *b) {
    uint64_t borrow = 0U;
    size_t i;
    if (fd_big_cmp(a, b) < 0) {
        return 0;
    }
    for (i = 0; i < a->len; ++i) {
        uint64_t av = a->limb[i];
        uint64_t bv = (i < b->len) ? b->limb[i] : 0U;
        uint64_t sub = bv + borrow;
        if (av >= sub) {
            a->limb[i] = (uint32_t)(av - sub);
            borrow = 0U;
        } else {
            a->limb[i] = (uint32_t)((UINT64_C(1) << 32) + av - sub);
            borrow = 1U;
        }
    }
    fd_big_normalize(a);
    return borrow == 0U;
}

void fd_big_init(fd_big *x) {
    x->limb = NULL;
    x->len = 0U;
    x->cap = 0U;
}

void fd_big_free(fd_big *x) {
    free(x->limb);
    x->limb = NULL;
    x->len = 0U;
    x->cap = 0U;
}

int fd_big_copy(fd_big *dst, const fd_big *src) {
    if (dst == src) {
        return 1;
    }
    if (!fd_big_reserve(dst, src->len)) {
        return 0;
    }
    if (src->len) {
        memcpy(dst->limb, src->limb, src->len * sizeof(uint32_t));
    }
    if (dst->len > src->len) {
        memset(dst->limb + src->len, 0, (dst->len - src->len) * sizeof(uint32_t));
    }
    dst->len = src->len;
    return 1;
}

int fd_big_set_u64(fd_big *x, uint64_t value) {
    if (!value) {
        x->len = 0U;
        return 1;
    }
    if (!fd_big_reserve(x, 2U)) {
        return 0;
    }
    x->limb[0] = (uint32_t)value;
    x->limb[1] = (uint32_t)(value >> 32);
    x->len = x->limb[1] ? 2U : 1U;
    return 1;
}

int fd_big_is_zero(const fd_big *x) {
    return x->len == 0U;
}

int fd_big_cmp(const fd_big *a, const fd_big *b) {
    size_t i;
    if (a->len != b->len) {
        return a->len < b->len ? -1 : 1;
    }
    i = a->len;
    while (i > 0U) {
        --i;
        if (a->limb[i] != b->limb[i]) {
            return a->limb[i] < b->limb[i] ? -1 : 1;
        }
    }
    return 0;
}

int fd_big_cmp_u32(const fd_big *a, uint32_t b) {
    if (a->len == 0U) {
        return b == 0U ? 0 : -1;
    }
    if (a->len > 1U) {
        return 1;
    }
    return a->limb[0] < b ? -1 : (a->limb[0] > b ? 1 : 0);
}

static size_t fd_big_bit_length(const fd_big *x) {
    uint32_t top;
    size_t bits;
    if (x->len == 0U) {
        return 0U;
    }
    top = x->limb[x->len - 1U];
    bits = 32U * (x->len - 1U);
    while (top) {
        ++bits;
        top >>= 1U;
    }
    return bits;
}

static int fd_big_get_bit(const fd_big *x, size_t bit) {
    size_t limb = bit / 32U;
    if (limb >= x->len) {
        return 0;
    }
    return (int)((x->limb[limb] >> (bit % 32U)) & 1U);
}

static int fd_big_set_bit(fd_big *x, size_t bit) {
    size_t limb = bit / 32U;
    if (!fd_big_reserve(x, limb + 1U)) {
        return 0;
    }
    while (x->len <= limb) {
        x->limb[x->len++] = 0U;
    }
    x->limb[limb] |= UINT32_C(1) << (bit % 32U);
    return 1;
}

static int fd_big_add(fd_big *out, const fd_big *a, const fd_big *b) {
    fd_big tmp;
    size_t n = a->len > b->len ? a->len : b->len;
    size_t i;
    uint64_t carry = 0U;
    fd_big_init(&tmp);
    if (!fd_big_reserve(&tmp, n + 1U)) {
        return 0;
    }
    for (i = 0; i < n; ++i) {
        uint64_t av = i < a->len ? a->limb[i] : 0U;
        uint64_t bv = i < b->len ? b->limb[i] : 0U;
        uint64_t sum = av + bv + carry;
        tmp.limb[i] = (uint32_t)sum;
        carry = sum >> 32;
    }
    tmp.len = n;
    if (carry) {
        tmp.limb[tmp.len++] = (uint32_t)carry;
    }
    fd_big_swap(out, &tmp);
    fd_big_free(&tmp);
    return 1;
}

int fd_big_add_u32(fd_big *x, uint32_t value) {
    size_t i = 0U;
    uint64_t carry = value;
    if (!carry) {
        return 1;
    }
    if (!fd_big_reserve(x, x->len + 1U)) {
        return 0;
    }
    while (carry && i < x->len) {
        uint64_t sum = (uint64_t)x->limb[i] + carry;
        x->limb[i] = (uint32_t)sum;
        carry = sum >> 32;
        ++i;
    }
    if (carry) {
        x->limb[x->len++] = (uint32_t)carry;
    } else if (x->len == 0U && value) {
        x->limb[0] = value;
        x->len = 1U;
    }
    return 1;
}

int fd_big_sub(fd_big *out, const fd_big *a, const fd_big *b) {
    fd_big tmp;
    if (fd_big_cmp(a, b) < 0) {
        return 0;
    }
    fd_big_init(&tmp);
    if (!fd_big_copy(&tmp, a) || !fd_big_sub_inplace(&tmp, b)) {
        fd_big_free(&tmp);
        return 0;
    }
    fd_big_swap(out, &tmp);
    fd_big_free(&tmp);
    return 1;
}

int fd_big_sub_u32(fd_big *x, uint32_t value) {
    fd_big small;
    int ok;
    fd_big_init(&small);
    ok = fd_big_set_u64(&small, value) && fd_big_sub_inplace(x, &small);
    fd_big_free(&small);
    return ok;
}

int fd_big_mul(fd_big *out, const fd_big *a, const fd_big *b) {
    fd_big tmp;
    size_t i;
    if (fd_big_is_zero(a) || fd_big_is_zero(b)) {
        out->len = 0U;
        return 1;
    }
    fd_big_init(&tmp);
    if (!fd_big_reserve(&tmp, a->len + b->len)) {
        return 0;
    }
    memset(tmp.limb, 0, (a->len + b->len) * sizeof(uint32_t));
    tmp.len = a->len + b->len;
    for (i = 0; i < a->len; ++i) {
        size_t j;
        uint64_t carry = 0U;
        for (j = 0; j < b->len; ++j) {
            size_t k = i + j;
            uint64_t cur = (uint64_t)a->limb[i] * b->limb[j]
                         + tmp.limb[k] + carry;
            tmp.limb[k] = (uint32_t)cur;
            carry = cur >> 32;
        }
        {
            size_t k = i + b->len;
            while (carry) {
                uint64_t cur = (uint64_t)tmp.limb[k] + carry;
                tmp.limb[k] = (uint32_t)cur;
                carry = cur >> 32;
                ++k;
            }
        }
    }
    fd_big_normalize(&tmp);
    fd_big_swap(out, &tmp);
    fd_big_free(&tmp);
    return 1;
}

int fd_big_pow(fd_big *out, const fd_big *base, uint32_t exponent) {
    fd_big result;
    fd_big factor;
    fd_big tmp;
    uint32_t e = exponent;
    int ok = 0;
    fd_big_init(&result);
    fd_big_init(&factor);
    fd_big_init(&tmp);
    if (!fd_big_set_u64(&result, 1U) || !fd_big_copy(&factor, base)) {
        goto done;
    }
    while (e) {
        if (e & 1U) {
            if (!fd_big_mul(&tmp, &result, &factor)) {
                goto done;
            }
            fd_big_swap(&result, &tmp);
        }
        e >>= 1U;
        if (e) {
            if (!fd_big_mul(&tmp, &factor, &factor)) {
                goto done;
            }
            fd_big_swap(&factor, &tmp);
        }
    }
    fd_big_swap(out, &result);
    ok = 1;
done:
    fd_big_free(&result);
    fd_big_free(&factor);
    fd_big_free(&tmp);
    return ok;
}

int fd_big_pow_u32(fd_big *out, uint32_t base, uint32_t exponent) {
    fd_big b;
    int ok;
    fd_big_init(&b);
    ok = fd_big_set_u64(&b, base) && fd_big_pow(out, &b, exponent);
    fd_big_free(&b);
    return ok;
}

static int fd_big_shl1(fd_big *x) {
    size_t i;
    uint32_t carry = 0U;
    if (x->len == 0U) {
        return 1;
    }
    if (!fd_big_reserve(x, x->len + 1U)) {
        return 0;
    }
    for (i = 0; i < x->len; ++i) {
        uint32_t next = x->limb[i] >> 31;
        x->limb[i] = (x->limb[i] << 1) | carry;
        carry = next;
    }
    if (carry) {
        x->limb[x->len++] = carry;
    }
    return 1;
}

void fd_big_rshift1(fd_big *x) {
    size_t i = x->len;
    uint32_t carry = 0U;
    while (i > 0U) {
        uint32_t next;
        --i;
        next = x->limb[i] & 1U;
        x->limb[i] = (x->limb[i] >> 1) | (carry << 31);
        carry = next;
    }
    fd_big_normalize(x);
}

static uint32_t fd_big_div_u32_inplace(fd_big *x, uint32_t divisor) {
    uint64_t remainder = 0U;
    size_t i = x->len;
    if (!divisor) {
        return 0U;
    }
    while (i > 0U) {
        uint64_t cur;
        --i;
        cur = (remainder << 32) | x->limb[i];
        x->limb[i] = (uint32_t)(cur / divisor);
        remainder = cur % divisor;
    }
    fd_big_normalize(x);
    return (uint32_t)remainder;
}

int fd_big_divmod(fd_big *quotient, fd_big *remainder,
                  const fd_big *numerator, const fd_big *denominator) {
    fd_big q;
    fd_big r;
    size_t bits;
    if (fd_big_is_zero(denominator)) {
        return 0;
    }
    fd_big_init(&q);
    fd_big_init(&r);
    bits = fd_big_bit_length(numerator);
    while (bits > 0U) {
        --bits;
        if (!fd_big_shl1(&r)) {
            goto fail;
        }
        if (fd_big_get_bit(numerator, bits) && !fd_big_add_u32(&r, 1U)) {
            goto fail;
        }
        if (fd_big_cmp(&r, denominator) >= 0) {
            if (!fd_big_sub_inplace(&r, denominator) || !fd_big_set_bit(&q, bits)) {
                goto fail;
            }
        }
    }
    fd_big_swap(quotient, &q);
    fd_big_swap(remainder, &r);
    fd_big_free(&q);
    fd_big_free(&r);
    return 1;
fail:
    fd_big_free(&q);
    fd_big_free(&r);
    return 0;
}

int fd_big_div(fd_big *quotient, const fd_big *numerator, const fd_big *denominator) {
    fd_big remainder;
    int ok;
    fd_big_init(&remainder);
    ok = fd_big_divmod(quotient, &remainder, numerator, denominator);
    fd_big_free(&remainder);
    return ok;
}

static int fd_big_set_pow2(fd_big *x, size_t bit) {
    x->len = 0U;
    return fd_big_set_bit(x, bit);
}

static int fd_big_midpoint(fd_big *mid, const fd_big *lo, const fd_big *hi) {
    fd_big sum;
    int ok;
    fd_big_init(&sum);
    ok = fd_big_add(&sum, lo, hi);
    if (ok) {
        fd_big_rshift1(&sum);
        fd_big_swap(mid, &sum);
    }
    fd_big_free(&sum);
    return ok;
}

int fd_big_ceil_nth_root(fd_big *out, const fd_big *target, uint32_t degree) {
    fd_big lo;
    fd_big hi;
    fd_big mid;
    fd_big power;
    fd_big diff;
    size_t bits;
    size_t high_bit;
    int ok = 0;
    if (!degree || fd_big_is_zero(target)) {
        return fd_big_set_u64(out, 0U);
    }
    if (degree == 1U) {
        return fd_big_copy(out, target);
    }
    fd_big_init(&lo);
    fd_big_init(&hi);
    fd_big_init(&mid);
    fd_big_init(&power);
    fd_big_init(&diff);
    bits = fd_big_bit_length(target);
    high_bit = (bits + degree - 1U) / degree;
    if (!fd_big_set_pow2(&hi, high_bit)) {
        goto done;
    }
    for (;;) {
        if (!fd_big_sub(&diff, &hi, &lo)) {
            goto done;
        }
        if (fd_big_cmp_u32(&diff, 1U) <= 0) {
            break;
        }
        if (!fd_big_midpoint(&mid, &lo, &hi) || !fd_big_pow(&power, &mid, degree)) {
            goto done;
        }
        if (fd_big_cmp(&power, target) >= 0) {
            if (!fd_big_copy(&hi, &mid)) {
                goto done;
            }
        } else {
            if (!fd_big_copy(&lo, &mid)) {
                goto done;
            }
        }
    }
    if (!fd_big_copy(out, &hi)) {
        goto done;
    }
    ok = 1;
done:
    fd_big_free(&lo);
    fd_big_free(&hi);
    fd_big_free(&mid);
    fd_big_free(&power);
    fd_big_free(&diff);
    return ok;
}

long double fd_big_log2(const fd_big *x) {
    uint64_t top;
    if (x->len == 0U) {
        return -HUGE_VALL;
    }
    if (x->len == 1U) {
        return log2l((long double)x->limb[0]);
    }
    top = ((uint64_t)x->limb[x->len - 1U] << 32)
        | (uint64_t)x->limb[x->len - 2U];
    return log2l((long double)top) + (long double)(32U * (x->len - 2U));
}

long double fd_big_ratio(const fd_big *numerator, const fd_big *denominator) {
    long double delta;
    if (fd_big_is_zero(numerator)) {
        return 0.0L;
    }
    if (fd_big_is_zero(denominator)) {
        return HUGE_VALL;
    }
    delta = fd_big_log2(numerator) - fd_big_log2(denominator);
    if (delta < (long double)(LDBL_MIN_EXP - 4)) {
        return 0.0L;
    }
    if (delta > (long double)(LDBL_MAX_EXP - 4)) {
        return HUGE_VALL;
    }
    return exp2l(delta);
}

char *fd_big_to_decimal(const fd_big *x) {
    fd_big tmp;
    uint32_t *parts = NULL;
    size_t count = 0U;
    size_t cap = 0U;
    size_t length;
    char *text;
    char *cursor;
    size_t i;
    if (fd_big_is_zero(x)) {
        text = (char *)malloc(2U);
        if (text) {
            text[0] = '0';
            text[1] = '\0';
        }
        return text;
    }
    fd_big_init(&tmp);
    if (!fd_big_copy(&tmp, x)) {
        return NULL;
    }
    while (!fd_big_is_zero(&tmp)) {
        if (count == cap) {
            size_t next_cap = cap ? cap * 2U : 8U;
            uint32_t *next = (uint32_t *)realloc(parts, next_cap * sizeof(uint32_t));
            if (!next) {
                free(parts);
                fd_big_free(&tmp);
                return NULL;
            }
            parts = next;
            cap = next_cap;
        }
        parts[count++] = fd_big_div_u32_inplace(&tmp, UINT32_C(1000000000));
    }
    length = count * 9U + 1U;
    text = (char *)malloc(length);
    if (!text) {
        free(parts);
        fd_big_free(&tmp);
        return NULL;
    }
    cursor = text;
    {
        int written = snprintf(cursor, length, "%u", parts[count - 1U]);
        if (written < 0) {
            free(text);
            free(parts);
            fd_big_free(&tmp);
            return NULL;
        }
        cursor += (size_t)written;
    }
    i = count - 1U;
    while (i > 0U) {
        int written;
        --i;
        written = snprintf(cursor, length - (size_t)(cursor - text), "%09u", parts[i]);
        if (written < 0) {
            free(text);
            free(parts);
            fd_big_free(&tmp);
            return NULL;
        }
        cursor += (size_t)written;
    }
    *cursor = '\0';
    free(parts);
    fd_big_free(&tmp);
    return text;
}

static uint64_t fd_rng_next(uint64_t *state) {
    uint64_t x = *state;
    if (!x) {
        x = UINT64_C(0x9e3779b97f4a7c15);
    }
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    *state = x;
    return x * UINT64_C(2685821657736338717);
}

int fd_big_random_below(fd_big *out, const fd_big *limit, uint64_t *state) {
    size_t bits;
    size_t limbs;
    uint32_t top_mask;
    size_t i;
    if (fd_big_is_zero(limit)) {
        return 0;
    }
    bits = fd_big_bit_length(limit);
    limbs = (bits + 31U) / 32U;
    if (!fd_big_reserve(out, limbs)) {
        return 0;
    }
    top_mask = (bits % 32U) ? ((UINT32_C(1) << (bits % 32U)) - 1U) : UINT32_MAX;
    do {
        for (i = 0; i < limbs; ++i) {
            out->limb[i] = (uint32_t)fd_rng_next(state);
        }
        out->limb[limbs - 1U] &= top_mask;
        out->len = limbs;
        fd_big_normalize(out);
    } while (fd_big_cmp(out, limit) >= 0);
    return 1;
}
