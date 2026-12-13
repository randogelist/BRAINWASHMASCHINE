#ifndef ZG_PHASE_H
#define ZG_PHASE_H

/* One-time host preparation. Cache the returned arrays outside the frame loop.
   All fixed point operations below are on integers in units of 2^-384. */
#include <float.h>
#include <math.h>
#include <stdint.h>

#if FLT_RADIX != 2 || DBL_MANT_DIG != 53 || DBL_MAX_EXP != 1024
#error "zg_phase requires binary64"
#endif

enum { ZGP_BITS = 384, ZGP_WORDS = ZGP_BITS / 16, ZGP_BOUND_BITS = 16 };
typedef struct { uint16_t w[ZGP_WORDS]; } zgp_fraction;

/* Divide (lead * 2^384 + x) by d, with lead < d < 2^62.
   For d <= 2^48 process a 16-bit limb at once. The geometric
   denominators 2^(2j)-1 with j>24 use one bit per step instead,
   keeping the intermediate strictly below 2^63. */
static inline void zgp_div(zgp_fraction *x, uint64_t lead, uint64_t d)
{
    if (d > (UINT64_C(1) << 48)) {
        for (int i = ZGP_WORDS - 1; i >= 0; --i) {
            uint32_t v = x->w[i], q = 0;
            for (unsigned bit = 16; bit; --bit) {
                lead = (lead << 1) | ((v >> (bit-1)) & 1u);
                q <<= 1;
                if (lead >= d) { lead -= d; ++q; }
            }
            x->w[i] = (uint16_t)q;
        }
        return;
    }
    for (int i = ZGP_WORDS - 1; i >= 0; --i) {
        uint64_t v = (lead << 16) | x->w[i];
        x->w[i] = (uint16_t)(v / d);
        lead = v % d;
    }
}

static inline unsigned zgp_add(zgp_fraction *x, const zgp_fraction *y)
{
    uint32_t carry = 0;
    for (int i = 0; i < ZGP_WORDS; ++i) {
        uint32_t t = carry + x->w[i] + y->w[i];
        x->w[i] = (uint16_t)t;
        carry = t >> 16;
    }
    return carry;
}

static inline unsigned zgp_sub(zgp_fraction *x, const zgp_fraction *y)
{
    uint32_t borrow = 0;
    for (int i = 0; i < ZGP_WORDS; ++i) {
        uint32_t t = 65536u + x->w[i] - y->w[i] - borrow;
        x->w[i] = (uint16_t)t;
        borrow = 1u - (t >> 16);
    }
    return borrow;
}

static inline void zgp_half(zgp_fraction *x)
{
    uint32_t carry = 0;
    for (int i = ZGP_WORDS - 1; i >= 0; --i) {
        uint32_t v = (carry << 16) | x->w[i];
        x->w[i] = (uint16_t)(v >> 1);
        carry = v & 1u;
    }
}

static inline zgp_fraction zgp_unit(unsigned bit)
{
    zgp_fraction x = {{0}};
    x.w[bit / 16] = (uint16_t)(1u << (bit % 16));
    return x;
}

/* s=2j+1. Write T=2^-s - 3^-s + 4^-s - ... , a=2^(-2j).
   Then delta=(a-T)/(1-a). For f(n)=n^-s, Df(n)=(f(n)-f(n+1))/2,
   Euler's transform is T=sum_{k>=0} (D^k f)(2)/2. These differences
   lie in [0,2^-k f(n)] by complete monotonicity of n^-s (or the
   finite-difference product rule applied to s copies of 1/n).
   Initial division floors exactly, so the error of D^k in integer units
   is <= k+1: D is nonexpansive, clamping negative estimates is safe,
   and each halving adds <1. The omitted tail costs <=1 unit. Thus
   |error(T)| <= 384*385/4 + 384 + 1 = 37345 units.
   Scaling by 1/(1-a) <= 4/3 and flooring once costs <2^16 units total.
   No rounded zeta value or large floating product is formed. */
static inline int zgp_defect(unsigned j, zgp_fraction *out)
{
    if (!j || j > 31 || !out) return 0;
    zgp_fraction v[ZGP_BITS], sum = {{0}};
    for (unsigned i = 0; i < ZGP_BITS; ++i) {
        zgp_fraction f = {{0}};
        zgp_div(&f, 1, i + 2);
        for (unsigned k = 0; k < 2*j; ++k)
            zgp_div(&f, 0, i + 2);
        v[i] = f;
    }
    for (unsigned count = ZGP_BITS; count; --count) {
        zgp_fraction term = v[0];
        zgp_half(&term);
        if (zgp_add(&sum, &term)) return 0;
        for (unsigned i = 0; i+1 < count; ++i) {
            if (zgp_sub(&v[i], &v[i+1])) v[i] = (zgp_fraction){{0}};
            zgp_half(&v[i]);
        }
    }
    zgp_fraction x = zgp_unit(ZGP_BITS - 2*j);
    if (zgp_sub(&x, &sum)) return 0;
    zgp_fraction extra = x;
    zgp_div(&extra, 0, (UINT64_C(1) << (2*j)) - 1);
    if (zgp_add(&x, &extra)) return 0;
    *out = x;
    return 1;
}

/* Keep only fractional limbs at each exact multiplication. For 1 <= n <= 65535
   carry < n and the temporary product is at most 65536*n-1 < 2^32. */
static inline void zgp_mul_mod(zgp_fraction *x, unsigned n)
{
    uint32_t carry = 0;
    for (int i = 0; i < ZGP_WORDS; ++i) {
        uint32_t v = (uint32_t)x->w[i] * n + carry;
        x->w[i] = (uint16_t)v;
        carry = v >> 16;
    }
}

static inline unsigned zgp_bit(const zgp_fraction *x, unsigned b)
{
    return ((unsigned)x->w[b / 16] >> (b % 16)) & 1u;
}

/* Round once, nearest with ties to even. Both operands of ldexp are
   exact and all representable nonzero results are normal binary64. */
static inline double zgp_round(const zgp_fraction *x)
{
    unsigned top = ZGP_BITS;
    while (top && !zgp_bit(x, top-1)) --top;
    unsigned low = top > 53 ? top - 53 : 0;
    uint64_t m = 0;
    for (unsigned i = top; i > low; --i)
        m = (m << 1) | zgp_bit(x, i-1);
    if (low && zgp_bit(x, low-1)) {
        unsigned sticky = (unsigned)(m & 1u);
        for (unsigned i = 0; i+1 < low && !sticky; ++i)
            sticky |= zgp_bit(x, i);
        m += sticky;
    }
    return ldexp((double)m, (int)low - ZGP_BITS);
}

/* Reject either an ambiguous wrap modulo 1 or ambiguous final rounding. */
static inline int zgp_checked(zgp_fraction x, unsigned radius_bit, double *out)
{
    if (radius_bit >= ZGP_BITS || !out) return 0;
    zgp_fraction hi = x, eps = zgp_unit(radius_bit);
    if (zgp_sub(&x, &eps) || zgp_add(&hi, &eps)) return 0;
    double lo = zgp_round(&x);
    if (!(lo > 0.0 && lo < 1.0 && lo == zgp_round(&hi))) return 0;
    *out = lo;
    return 1;
}

/* Certify all 2*depth-1 positive tails and 2^(depth+1)-2 prefix
   turns to nearest binary64. Indices 0,1 of turns and 0 of defects
   are reserved zeros. On failure discard both outputs. */
static inline int zgp_prepare_depth(unsigned depth, double *turns, double *defects)
{
    if (!turns || !defects || !depth || depth > 16) return 0;
    turns[0] = turns[1] = defects[0] = 0.0;
    for (unsigned j = 1; j < 2*depth; ++j) {
        zgp_fraction x;
        if (!zgp_defect(j, &x) || !zgp_checked(x, ZGP_BOUND_BITS, &defects[j])) return 0;
        if (j > depth) continue;
        unsigned base = 1u << j;
        turns[base] = 0.0;
        for (unsigned n = 1; n < base; ++n) {
            zgp_fraction t = x;
            for (unsigned k = 0; k < j; ++k) zgp_mul_mod(&t, n);
            /* n^j < 2^(j*j), so even 65535^16 costs <2^-112 turns. */
            if (!zgp_checked(t, ZGP_BOUND_BITS+j*j, &turns[base+n])) return 0;
        }
    }
    return 1;
}

static inline int zg_phase_prepare(double turns[1024], double defects[18])
{
    return zgp_prepare_depth(9, turns, defects);
}

/* The turn array is 1 MiB. Keep it in static or heap storage. */
static inline int zg_phase_prepare16(double turns[131072], double defects[32])
{
    return zgp_prepare_depth(16, turns, defects);
}

#endif
