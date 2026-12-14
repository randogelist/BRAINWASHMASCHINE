#ifndef OZI_UPSF_EXACT_PROJECTORS_H
#define OZI_UPSF_EXACT_PROJECTORS_H

#include "exact_gram.h"
#include <stdint.h>
#include <stddef.h>

static inline int ozi_exact_split_parameters(uint32_t n,
                                              uint32_t root,
                                              uint32_t prime,
                                              uint32_t *inverse_n) {
    if (!inverse_n || n < 2u || prime < 3u || n % prime == 0u) return 0;
    if (ozi_exact_mod_pow(root, n, prime) != 1u) return 0;
    *inverse_n = ozi_exact_mod_pow(n % prime, (uint64_t)prime - 2u, prime);
    return 1;
}

/* Coefficient of the primitive central idempotent
     e_x = N^(-1) sum_j omega^(-xj) u^j.
 */
static inline int ozi_exact_projector_coefficient(uint32_t n,
                                                  uint32_t root,
                                                  uint32_t prime,
                                                  uint32_t character,
                                                  uint32_t exponent,
                                                  uint32_t *out) {
    uint32_t inverse_n;
    if (!out || character >= n || exponent >= n ||
        !ozi_exact_split_parameters(n, root, prime, &inverse_n)) return 0;
    uint64_t product = (uint64_t)character * exponent;
    uint32_t phase = (uint32_t)(product % n);
    uint32_t inverse_phase = phase ? n - phase : 0u;
    *out = ozi_exact_mod_mul(
        inverse_n,
        ozi_exact_mod_pow(root, inverse_phase, prime),
        prime);
    return 1;
}

/* Complete exact split transform. */
static inline int ozi_exact_split_evaluate(const uint32_t *coefficients,
                                           uint32_t n,
                                           uint32_t root,
                                           uint32_t prime,
                                           uint32_t *values) {
    uint32_t inverse_n;
    if (!coefficients || !values ||
        !ozi_exact_split_parameters(n, root, prime, &inverse_n)) return 0;
    (void)inverse_n;
    for (uint32_t character = 0u; character < n; ++character) {
        uint32_t step = ozi_exact_mod_pow(root, character, prime);
        uint32_t power = 1u;
        uint32_t sum = 0u;
        for (uint32_t exponent = 0u; exponent < n; ++exponent) {
            sum = (sum + ozi_exact_mod_mul(
                coefficients[exponent] % prime, power, prime)) % prime;
            power = ozi_exact_mod_mul(power, step, prime);
        }
        values[character] = sum;
    }
    return 1;
}

/* Exact inverse split transform. */
static inline int ozi_exact_split_reconstruct(const uint32_t *values,
                                              uint32_t n,
                                              uint32_t root,
                                              uint32_t prime,
                                              uint32_t *coefficients) {
    uint32_t inverse_n;
    if (!values || !coefficients ||
        !ozi_exact_split_parameters(n, root, prime, &inverse_n)) return 0;
    for (uint32_t exponent = 0u; exponent < n; ++exponent) {
        uint32_t phase = exponent ? n - exponent : 0u;
        uint32_t step = ozi_exact_mod_pow(root, phase, prime);
        uint32_t power = 1u;
        uint32_t sum = 0u;
        for (uint32_t character = 0u; character < n; ++character) {
            sum = (sum + ozi_exact_mod_mul(
                values[character] % prime, power, prime)) % prime;
            power = ozi_exact_mod_mul(power, step, prime);
        }
        coefficients[exponent] = ozi_exact_mod_mul(inverse_n, sum, prime);
    }
    return 1;
}

/* Direct coefficient vector of one compact Gram descriptor modulo p. */
static inline int ozi_exact_gram_coefficients_residue(
    OziExactGramDescriptor descriptor,
    uint32_t prime,
    uint32_t *coefficients) {
    if (!coefficients || descriptor.modulus_n < 2u ||
        (descriptor.modulus_n & 1u) || prime < 3u) return 0;
    uint32_t n = descriptor.modulus_n;
    uint32_t half = n / 2u;
    uint32_t inverse_two = (prime + 1u) / 2u;
    uint32_t dyadic_step = ozi_exact_mod_pow(
        inverse_two, descriptor.dissipative_sum, prime);
    uint32_t dyadic = 1u;
    for (uint32_t i = 0u; i < n; ++i) coefficients[i] = 0u;
    for (uint32_t magnitude = 0u; magnitude <= half; ++magnitude) {
        if (magnitude) dyadic = ozi_exact_mod_mul(dyadic, dyadic_step, prime);
        uint32_t exponent = (uint32_t)(
            ((uint64_t)descriptor.phase_difference * magnitude) % n);
        uint32_t multiplicity = magnitude && magnitude < half ? 2u : 1u;
        coefficients[exponent] = (uint32_t)(
            ((uint64_t)coefficients[exponent] + multiplicity * dyadic) % prime);
    }
    return 1;
}

#endif
