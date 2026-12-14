#ifndef OZI_UPSF_EXACT_CLOCK_GRAM_H
#define OZI_UPSF_EXACT_CLOCK_GRAM_H

#include "reference_kernel.h"
#include <stdint.h>
#include <stddef.h>

#define OZI_EXACT_GRAM_MAX_MATRIX 16u

typedef struct {
    uint32_t modulus_n;
    uint64_t dissipative_sum;
    uint32_t phase_difference;
} OziExactGramDescriptor;

static inline int ozi_exact_gram_descriptor(OziExactClock left,
                                            OziExactClock right,
                                            OziExactGramDescriptor *out) {
    if (!out || !ozi_exact_clock_valid(left) || !ozi_exact_clock_valid(right) ||
        left.modulus_n != right.modulus_n) return 0;
    out->modulus_n = left.modulus_n;
    out->dissipative_sum = (uint64_t)left.dissipative_steps + right.dissipative_steps;
    out->phase_difference =
        (left.unitary_steps + left.modulus_n - right.unitary_steps) % left.modulus_n;
    return 1;
}

/* Exact evaluation of the formal group-ring Gram descriptor in a prime field
   containing a selected N-th root. */
static inline uint32_t ozi_exact_gram_residue(OziExactGramDescriptor descriptor,
                                              uint32_t root,
                                              uint32_t prime) {
    uint32_t n = descriptor.modulus_n;
    uint32_t half = n / 2u;
    uint32_t inverse_two = (prime + 1u) / 2u;
    uint32_t dyadic_step = ozi_exact_mod_pow(inverse_two, descriptor.dissipative_sum, prime);
    uint32_t phase_step = ozi_exact_mod_pow(root, descriptor.phase_difference, prime);
    uint32_t ratio = ozi_exact_mod_mul(dyadic_step, phase_step, prime);
    uint32_t power = 1u;
    uint32_t sum = 1u;
    for (uint32_t magnitude = 1u; magnitude < half; ++magnitude) {
        power = ozi_exact_mod_mul(power, ratio, prime);
        sum = (uint32_t)(((uint64_t)sum + 2u * power) % prime);
    }
    power = ozi_exact_mod_mul(power, ratio, prime);
    sum = (sum + power) % prime;
    return sum;
}

static inline uint64_t ozi_exact_ceil_log2_u32(uint32_t value) {
    uint64_t bits = 0u;
    uint32_t x = value > 1u ? value - 1u : 0u;
    while (x) { ++bits; x >>= 1u; }
    return bits;
}

/* Conservative fixed-limb size for the common-denominator numerator in
   Z[C_N]. One coefficient is at most N * 2^(sigma*N/2). */
static inline int ozi_exact_gram_layout(OziExactGramDescriptor descriptor,
                                        size_t *limbs_per_coefficient,
                                        uint64_t *common_denominator_power_two) {
    if (!limbs_per_coefficient || !common_denominator_power_two ||
        descriptor.modulus_n < 2u || (descriptor.modulus_n & 1u)) return 0;
    uint64_t half = descriptor.modulus_n / 2u;
    if (descriptor.dissipative_sum && half > UINT64_MAX / descriptor.dissipative_sum)
        return 0;
    uint64_t denominator = descriptor.dissipative_sum * half;
    uint64_t bits = denominator + ozi_exact_ceil_log2_u32(descriptor.modulus_n) + 1u;
    uint64_t limbs = (bits + 31u) / 32u;
    if (!limbs || limbs > SIZE_MAX) return 0;
    *limbs_per_coefficient = (size_t)limbs;
    *common_denominator_power_two = denominator;
    return 1;
}

static inline int ozi_exact_add_power_two(uint32_t *coefficient,
                                          size_t limbs,
                                          uint64_t bit) {
    size_t index = (size_t)(bit / 32u);
    uint32_t mask = (uint32_t)1u << (uint32_t)(bit % 32u);
    if (!coefficient || index >= limbs) return 0;
    uint64_t carry = mask;
    while (carry && index < limbs) {
        uint64_t total = (uint64_t)coefficient[index] + carry;
        coefficient[index] = (uint32_t)total;
        carry = total >> 32u;
        ++index;
    }
    return carry == 0u;
}

/* Canonical positive numerator of
      2^(sigma*N/2) * Gamma_N(sigma,delta)
   in the regular group-ring basis 1,u,...,u^(N-1).
   Buffer layout is coefficient-major, little-endian 32-bit limbs. */
static inline int ozi_exact_gram_numerator(OziExactGramDescriptor descriptor,
                                           uint32_t *buffer,
                                           size_t word_count,
                                           size_t *limbs_out,
                                           uint64_t *denominator_out) {
    size_t limbs;
    uint64_t denominator;
    if (!buffer || !ozi_exact_gram_layout(descriptor, &limbs, &denominator) ||
        descriptor.modulus_n > SIZE_MAX / limbs ||
        word_count < (size_t)descriptor.modulus_n * limbs) return 0;
    size_t required = (size_t)descriptor.modulus_n * limbs;
    for (size_t i = 0; i < required; ++i) buffer[i] = 0u;

    uint32_t half = descriptor.modulus_n / 2u;
    for (uint32_t magnitude = 0u; magnitude <= half; ++magnitude) {
        uint32_t exponent = (uint32_t)(((uint64_t)descriptor.phase_difference * magnitude) %
                                       descriptor.modulus_n);
        uint64_t consumed = descriptor.dissipative_sum * magnitude;
        uint64_t bit = denominator - consumed;
        unsigned multiplicity = magnitude && magnitude < half ? 2u : 1u;
        uint32_t *coefficient = buffer + (size_t)exponent * limbs;
        for (unsigned copy = 0u; copy < multiplicity; ++copy)
            if (!ozi_exact_add_power_two(coefficient, limbs, bit)) return 0;
    }
    if (limbs_out) *limbs_out = limbs;
    if (denominator_out) *denominator_out = denominator;
    return 1;
}

static inline uint32_t ozi_exact_big_coefficient_mod(const uint32_t *coefficient,
                                                      size_t limbs,
                                                      uint32_t prime) {
    uint32_t value = 0u;
    uint32_t radix = (uint32_t)(((uint64_t)1u << 32u) % prime);
    for (size_t i = limbs; i-- > 0u; )
        value = (ozi_exact_mod_mul(value, radix, prime) + coefficient[i]) % prime;
    return value;
}

static inline uint32_t ozi_exact_gram_numerator_residue(const uint32_t *buffer,
                                                        uint32_t n,
                                                        size_t limbs,
                                                        uint64_t denominator,
                                                        uint32_t root,
                                                        uint32_t prime) {
    uint32_t sum = 0u;
    uint32_t root_power = 1u;
    for (uint32_t exponent = 0u; exponent < n; ++exponent) {
        uint32_t coefficient = ozi_exact_big_coefficient_mod(
            buffer + (size_t)exponent * limbs, limbs, prime);
        sum = (sum + ozi_exact_mod_mul(coefficient, root_power, prime)) % prime;
        root_power = ozi_exact_mod_mul(root_power, root, prime);
    }
    uint32_t inverse_two = (prime + 1u) / 2u;
    return ozi_exact_mod_mul(sum, ozi_exact_mod_pow(inverse_two, denominator, prime), prime);
}

static inline int ozi_exact_gram_matrix_residue(const OziExactClock *clocks,
                                                 size_t count,
                                                 uint32_t root,
                                                 uint32_t prime,
                                                 uint32_t *matrix) {
    if (!clocks || !matrix || !count || count > OZI_EXACT_GRAM_MAX_MATRIX) return 0;
    for (size_t row = 0; row < count; ++row)
        for (size_t column = 0; column < count; ++column) {
            OziExactGramDescriptor descriptor;
            if (!ozi_exact_gram_descriptor(clocks[row], clocks[column], &descriptor)) return 0;
            matrix[row * count + column] = ozi_exact_gram_residue(descriptor, root, prime);
        }
    return 1;
}

/* Determinant over F_p. A nonzero result is a sound characteristic-zero
   nonvanishing witness for the represented formal minor. */
static inline int ozi_exact_mod_determinant(const uint32_t *matrix,
                                            size_t count,
                                            uint32_t prime,
                                            uint32_t *determinant) {
    if (!matrix || !determinant || !count || count > OZI_EXACT_GRAM_MAX_MATRIX || prime < 3u)
        return 0;
    uint32_t work[OZI_EXACT_GRAM_MAX_MATRIX * OZI_EXACT_GRAM_MAX_MATRIX];
    for (size_t i = 0; i < count * count; ++i) work[i] = matrix[i] % prime;
    uint32_t det = 1u;
    for (size_t column = 0; column < count; ++column) {
        size_t pivot = column;
        while (pivot < count && !work[pivot * count + column]) ++pivot;
        if (pivot == count) { *determinant = 0u; return 1; }
        if (pivot != column) {
            for (size_t c = column; c < count; ++c) {
                uint32_t tmp = work[column * count + c];
                work[column * count + c] = work[pivot * count + c];
                work[pivot * count + c] = tmp;
            }
            det = det ? prime - det : 0u;
        }
        uint32_t pivot_value = work[column * count + column];
        det = ozi_exact_mod_mul(det, pivot_value, prime);
        uint32_t inverse = ozi_exact_mod_pow(pivot_value, (uint64_t)prime - 2u, prime);
        for (size_t row = column + 1u; row < count; ++row) {
            uint32_t factor = ozi_exact_mod_mul(work[row * count + column], inverse, prime);
            for (size_t c = column; c < count; ++c) {
                uint32_t subtract = ozi_exact_mod_mul(factor, work[column * count + c], prime);
                uint32_t value = work[row * count + c];
                work[row * count + c] = value >= subtract ? value - subtract : value + prime - subtract;
            }
        }
    }
    *determinant = det;
    return 1;
}

#endif
