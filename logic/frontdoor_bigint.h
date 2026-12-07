#ifndef FRONTDOOR_BIGINT_H
#define FRONTDOOR_BIGINT_H

#include <stddef.h>
#include <stdint.h>

typedef struct fd_big {
    uint32_t *limb;
    size_t len;
    size_t cap;
} fd_big;

void fd_big_init(fd_big *x);
void fd_big_free(fd_big *x);
int fd_big_copy(fd_big *dst, const fd_big *src);
int fd_big_set_u64(fd_big *x, uint64_t value);
int fd_big_is_zero(const fd_big *x);
int fd_big_cmp(const fd_big *a, const fd_big *b);
int fd_big_cmp_u32(const fd_big *a, uint32_t b);
int fd_big_add_u32(fd_big *x, uint32_t value);
int fd_big_sub(fd_big *out, const fd_big *a, const fd_big *b);
int fd_big_sub_u32(fd_big *x, uint32_t value);
int fd_big_mul(fd_big *out, const fd_big *a, const fd_big *b);
int fd_big_pow(fd_big *out, const fd_big *base, uint32_t exponent);
int fd_big_pow_u32(fd_big *out, uint32_t base, uint32_t exponent);
void fd_big_rshift1(fd_big *x);
int fd_big_divmod(fd_big *quotient, fd_big *remainder,
                  const fd_big *numerator, const fd_big *denominator);
int fd_big_div(fd_big *quotient, const fd_big *numerator, const fd_big *denominator);
int fd_big_ceil_nth_root(fd_big *out, const fd_big *target, uint32_t degree);
long double fd_big_log2(const fd_big *x);
long double fd_big_ratio(const fd_big *numerator, const fd_big *denominator);
char *fd_big_to_decimal(const fd_big *x);

int fd_big_random_below(fd_big *out, const fd_big *limit, uint64_t *state);

#endif
