#ifndef OZI_UPSF_EXACT_CLOCK_MONOMIAL_H
#define OZI_UPSF_EXACT_CLOCK_MONOMIAL_H

#include <stdint.h>
#include <stddef.h>
#include <limits.h>

typedef struct {
    uint32_t modulus_n;
    uint32_t dissipative_steps;
    uint32_t unitary_steps;
} OziExactClock;

typedef struct {
    uint64_t denominator_power_two;
    uint32_t root_exponent;
} OziExactMonomial;

static inline int ozi_exact_clock_valid(OziExactClock clock) {
    return clock.modulus_n >= 2u && clock.modulus_n <= (uint32_t)INT32_MAX &&
           !(clock.modulus_n & 1u) && clock.unitary_steps < clock.modulus_n;
}

static inline int32_t ozi_exact_frequency(uint32_t n, uint32_t k) {
    if (k < n / 2u) return (int32_t)k;
    return (int32_t)k - (int32_t)n;
}

static inline uint32_t ozi_exact_abs_frequency(uint32_t n, uint32_t k) {
    int32_t f = ozi_exact_frequency(n, k);
    return (uint32_t)(f < 0 ? -f : f);
}

static inline uint32_t ozi_exact_mod_u64(uint64_t value, uint32_t modulus) {
    return (uint32_t)(value % modulus);
}

static inline int ozi_exact_clock_compose(OziExactClock a, OziExactClock b,
                                          OziExactClock *out) {
    if (!out || !ozi_exact_clock_valid(a) || !ozi_exact_clock_valid(b) ||
        a.modulus_n != b.modulus_n ||
        UINT32_MAX - a.dissipative_steps < b.dissipative_steps) return 0;
    out->modulus_n = a.modulus_n;
    out->dissipative_steps = a.dissipative_steps + b.dissipative_steps;
    out->unitary_steps = (a.unitary_steps + b.unitary_steps) % a.modulus_n;
    return 1;
}

/* Spectral multiplier 2^(-s |nu_k|) zeta_N^(-r |nu_k|). */
static inline int ozi_exact_clock_multiplier(OziExactClock clock, uint32_t k,
                                             OziExactMonomial *out) {
    if (!out || !ozi_exact_clock_valid(clock) || k >= clock.modulus_n) return 0;
    uint32_t magnitude = ozi_exact_abs_frequency(clock.modulus_n, k);
    uint64_t denominator = (uint64_t)clock.dissipative_steps * magnitude;
    uint64_t phase = (uint64_t)clock.unitary_steps * magnitude;
    out->denominator_power_two = denominator;
    out->root_exponent = phase ?
        (clock.modulus_n - ozi_exact_mod_u64(phase, clock.modulus_n)) % clock.modulus_n : 0u;
    return 1;
}

/* One formal inverse-DFT term at residue x. */
static inline int ozi_exact_clock_spatial_term(OziExactClock clock,
                                               uint32_t x, uint32_t k,
                                               OziExactMonomial *out) {
    if (!out || x >= clock.modulus_n ||
        !ozi_exact_clock_multiplier(clock, k, out)) return 0;
    uint64_t spatial = (uint64_t)k * x + out->root_exponent;
    out->root_exponent = ozi_exact_mod_u64(spatial, clock.modulus_n);
    return 1;
}

static inline int ozi_exact_monomial_multiply(uint32_t n,
                                              OziExactMonomial a,
                                              OziExactMonomial b,
                                              OziExactMonomial *out) {
    if (!out || n < 2u || UINT64_MAX - a.denominator_power_two < b.denominator_power_two)
        return 0;
    out->denominator_power_two = a.denominator_power_two + b.denominator_power_two;
    out->root_exponent = (a.root_exponent + b.root_exponent) % n;
    return 1;
}

static inline uint32_t ozi_exact_mod_mul(uint32_t a, uint32_t b, uint32_t p) {
    return (uint32_t)(((uint64_t)a * b) % p);
}

static inline uint32_t ozi_exact_mod_pow(uint32_t base, uint64_t exponent, uint32_t p) {
    uint32_t result = 1u;
    while (exponent) {
        if (exponent & 1u) result = ozi_exact_mod_mul(result, base, p);
        exponent >>= 1u;
        if (exponent) base = ozi_exact_mod_mul(base, base, p);
    }
    return result;
}

/* Evaluation in a prime field containing a chosen N-th root. Injectivity over
   the integer/cyclotomic representation requires a CRT family whose product
   exceeds the proved coefficient bound. */
static inline uint32_t ozi_exact_monomial_residue(OziExactMonomial term,
                                                  uint32_t root,
                                                  uint32_t prime) {
    uint32_t inverse_two = (prime + 1u) / 2u;
    uint32_t dyadic = ozi_exact_mod_pow(inverse_two, term.denominator_power_two, prime);
    uint32_t phase = ozi_exact_mod_pow(root, term.root_exponent, prime);
    return ozi_exact_mod_mul(dyadic, phase, prime);
}

#endif
