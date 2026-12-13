#ifndef ZG_PHASE_EXTENSIONS_H
#define ZG_PHASE_EXTENSIONS_H

#include "zg_phase.h"

/* Candidate 08, m=3. The n=3 term of A is one exact turn. For n>=4
   form the positive tail S directly. With f(n)=n^-s, a=2^(1-s),
   T=f(5)-f(6)+f(7)-..., splitting out even n>=6 gives
        S = f(4) + T + a [f(3)+S].
   Hence S=(f(4)+T+a*f(3))/(1-a), with no cancellation. As in
   zgp_defect, T=sum_{k>=0} D^k f(5)/2, Df(n)=(f(n)-f(n+1))/2.
   These terms are nonnegative. Generate one diagonal of differences
   at a time, keeping only the last value at each order. */
static inline int zgx_positive_tail(unsigned j, zgp_fraction *out)
{
    if (!j || j > 16 || !out) return 0;
    const unsigned s = 2*j+1;
    zgp_fraction edge[ZGP_BITS];
    zgp_fraction sum = zgp_unit(ZGP_BITS - 2*s);       /* f(4) */
    zgp_fraction extra = zgp_unit(ZGP_BITS - 2*j);    /* a */
    for (unsigned k = 0; k < s; ++k) zgp_div(&extra, 0, 3);
    if (zgp_add(&sum, &extra)) return 0;
    for (unsigned i = 0; i < ZGP_BITS; ++i) {
        zgp_fraction x = {{0}};
        zgp_div(&x, 1, i+5);
        for (unsigned k = 1; k < s; ++k) zgp_div(&x, 0, i+5);
        for (unsigned k = 0; k < i; ++k) {
            zgp_fraction previous = edge[k];
            edge[k] = x;
            if (zgp_sub(&previous, &x)) previous = (zgp_fraction){{0}};
            zgp_half(&previous);
            x = previous;
        }
        edge[i] = x;
        zgp_half(&x);
        if (zgp_add(&sum, &x)) return 0;
    }
    /* In units of 2^-384, T costs <=37345 (see zgp_defect), a*f(3)
       costs <1 and f(4) is exact. The geometric factor 1/(1-a)
       is <=4/3. With one extra floor the total remains below 2^16. */
    extra = sum;
    zgp_div(&extra, 0, (UINT64_C(1) << (2*j)) - 1);
    if (zgp_add(&sum, &extra)) return 0;
    *out = sum;
    return 1;
}

/* Return correctly rounded fractional turns before angle evaluation.
   Keeping 384 fractional bits and multiplying by integers commutes with
   reduction mod 1. This also handles 3^3 S > 1 at the first level. */
static inline int zgx_turns(unsigned j, double *prime, double *resonance)
{
    static const unsigned p[16] = {2,3,5,7,11,13,17,19,23,29,31,37,41,43,47,53};
    zgp_fraction d, r;
    if (j < 1 || j > 16 || !prime || !resonance) return 0;
    if (!zgp_defect(j, &d) || !zgx_positive_tail(j, &r)) return 0;
    for (unsigned k = 0; k < j; ++k) zgp_mul_mod(&d, p[j-1]);
    for (unsigned k = 0; k < 2*j+1; ++k) zgp_mul_mod(&r, 3);
    /* 53^16 < 2^92 and 3^33 < 2^53. Pre-round errors are strictly
       less than 2^-276 and 2^-315 turns respectively. Reject ambiguous
       wraps or binary64 rounding in either interval. */
    return zgp_checked(d, ZGP_BOUND_BITS+92, prime) &&
           zgp_checked(r, ZGP_BOUND_BITS+53, resonance);
}

/* Host only. Cache both angle arrays before rendering.
   Outputs use indices j-1, in radians before applying the branch sign.
   The sine and final arithmetic use the same binary64 convention as
   generator 10. The interval certificate covers turns, not libm sin.
   Discard both arrays on failure. */
static inline int zgx_prepare_depth(unsigned depth, double *prime, double *resonance)
{
    const double pi = 0x1.921fb54442d18p+1;
    if (!depth || depth > 16 || !prime || !resonance || prime == resonance) return 0;
    for (unsigned i = 0; i < depth; ++i) {
        double p, r;
        if (!zgx_turns(i+1, &p, &r)) return 0;
        prime[i] = pi/7.0 + (pi/5.0)*sin(2.0*pi*p);
        resonance[i] = pi/7.0 + (pi/5.0)*sin(2.0*pi*r);
    }
    return 1;
}

static inline int zg_prepare_extensions(double prime[9], double resonance[9])
{
    return zgx_prepare_depth(9, prime, resonance);
}

static inline int zg_prepare_extensions16(double prime[16], double resonance[16])
{
    return zgx_prepare_depth(16, prime, resonance);
}

#endif
