#ifndef OZI_UPSF_ACTUAL_PRIME_GRAM_H
#define OZI_UPSF_ACTUAL_PRIME_GRAM_H

#include <stddef.h>
#include <stdint.h>
#include <limits.h>

#define OZI_APG_MAX_PRIMES 64u
#define OZI_APG_MAX_HARMONICS 16u
#define OZI_APG_MAX_TERMS 64u

typedef struct {
    uint64_t numerator;
    uint64_t denominator;
} OziApgFraction;

typedef struct {
    uint64_t residue;
    uint64_t coefficient;
} OziApgSparseTerm;

typedef struct {
    uint64_t phase_modulus;
    uint64_t coefficient_denominator;
    size_t term_count;
    OziApgSparseTerm terms[OZI_APG_MAX_TERMS];
} OziApgSparseEntry;

static inline uint64_t ozi_apg_gcd_u64(uint64_t a, uint64_t b) {
    while (b) {
        uint64_t r = a % b;
        a = b;
        b = r;
    }
    return a;
}

static inline int ozi_apg_checked_mul_u64(uint64_t a, uint64_t b, uint64_t *out) {
    if (!out || (a && b > UINT64_MAX / a)) return 0;
    *out = a * b;
    return 1;
}

static inline int ozi_apg_pow_u64_checked(uint64_t base, uint32_t exponent, uint64_t *out) {
    uint64_t result = 1u;
    if (!out) return 0;
    while (exponent) {
        if (exponent & 1u) {
            if (!ozi_apg_checked_mul_u64(result, base, &result)) return 0;
        }
        exponent >>= 1u;
        if (exponent && !ozi_apg_checked_mul_u64(base, base, &base)) return 0;
    }
    *out = result;
    return 1;
}

static inline uint64_t ozi_apg_add_mod_u64(uint64_t a, uint64_t b, uint64_t modulus) {
    return a >= modulus - b ? a - (modulus - b) : a + b;
}

static inline uint64_t ozi_apg_mul_mod_u64(uint64_t a, uint64_t b, uint64_t modulus) {
    uint64_t result = 0u;
    if (!modulus) return 0u;
    a %= modulus;
    b %= modulus;
    while (b) {
        if (b & 1u) result = ozi_apg_add_mod_u64(result, a, modulus);
        b >>= 1u;
        if (b) a = ozi_apg_add_mod_u64(a, a, modulus);
    }
    return result;
}

static inline uint64_t ozi_apg_pow_mod_u64(uint64_t base, uint64_t exponent,
                                           uint64_t modulus) {
    uint64_t result = modulus ? 1u % modulus : 0u;
    if (!modulus) return 0u;
    base %= modulus;
    while (exponent) {
        if (exponent & 1u) result = ozi_apg_mul_mod_u64(result, base, modulus);
        exponent >>= 1u;
        if (exponent) base = ozi_apg_mul_mod_u64(base, base, modulus);
    }
    return result;
}

static inline int ozi_apg_is_prime_u32(uint32_t value) {
    if (value < 2u) return 0;
    if (!(value & 1u)) return value == 2u;
    for (uint32_t d = 3u; (uint64_t)d * d <= value; d += 2u)
        if (value % d == 0u) return 0;
    return 1;
}

static inline size_t ozi_apg_primes_leq(uint32_t limit, uint32_t *out, size_t capacity) {
    size_t count = 0u;
    for (uint32_t value = 2u; value <= limit; ++value) {
        if (!ozi_apg_is_prime_u32(value)) continue;
        if (!out || count >= capacity) return 0u;
        out[count++] = value;
    }
    return count;
}

/* Exact reduced rational OZI phase. The bounded implementation fails before
   any uint64_t Euler-product overflow. */
static inline int ozi_apg_phase(uint32_t k, uint32_t prime,
                                OziApgFraction *out) {
    uint32_t primes[OZI_APG_MAX_PRIMES];
    size_t count;
    uint64_t modulus = 1u;
    uint64_t exponent64;
    uint32_t exponent;
    if (!out || !k || !ozi_apg_is_prime_u32(prime)) return 0;
    exponent64 = 2u * (uint64_t)k + 1u;
    if (exponent64 > UINT32_MAX) return 0;
    exponent = (uint32_t)exponent64;
    count = ozi_apg_primes_leq(prime, primes, OZI_APG_MAX_PRIMES);
    if (!count) return 0;

    for (size_t i = 0u; i < count; ++i) {
        uint64_t power, factor;
        if (!ozi_apg_pow_u64_checked(primes[i], exponent, &power) || power <= 1u)
            return 0;
        factor = power - 1u;
        if (!ozi_apg_checked_mul_u64(modulus, factor, &modulus)) return 0;
    }
    if (modulus <= 1u) return 0;

    uint64_t product_mod = 1u % modulus;
    for (size_t i = 0u; i < count; ++i) {
        uint64_t term = ozi_apg_pow_mod_u64(primes[i], exponent, modulus);
        product_mod = ozi_apg_mul_mod_u64(product_mod, term, modulus);
    }
    uint64_t prime_power = ozi_apg_pow_mod_u64(prime, k, modulus);
    uint64_t numerator = ozi_apg_mul_mod_u64(prime_power, product_mod, modulus);
    if (!numerator) {
        out->numerator = 0u;
        out->denominator = 1u;
        return 1;
    }
    uint64_t divisor = ozi_apg_gcd_u64(numerator, modulus);
    out->numerator = numerator / divisor;
    out->denominator = modulus / divisor;
    return 1;
}

static inline int ozi_apg_lcm_u64(uint64_t a, uint64_t b, uint64_t *out) {
    uint64_t divisor, quotient;
    if (!out || !a || !b) return 0;
    divisor = ozi_apg_gcd_u64(a, b);
    quotient = a / divisor;
    return ozi_apg_checked_mul_u64(quotient, b, out);
}

static inline int ozi_apg_common_residues(const OziApgFraction *phases, size_t count,
                                          uint64_t *common_denominator,
                                          uint64_t *residues) {
    uint64_t denominator = 1u;
    if (!phases || !count || !common_denominator || !residues ||
        count > OZI_APG_MAX_PRIMES) return 0;
    for (size_t i = 0u; i < count; ++i) {
        if (!phases[i].denominator || phases[i].numerator >= phases[i].denominator)
            return 0;
        if (!ozi_apg_lcm_u64(denominator, phases[i].denominator, &denominator))
            return 0;
    }
    for (size_t i = 0u; i < count; ++i) {
        uint64_t scale = denominator / phases[i].denominator;
        if (!ozi_apg_checked_mul_u64(phases[i].numerator, scale, &residues[i]))
            return 0;
        residues[i] %= denominator;
    }
    *common_denominator = denominator;
    return 1;
}

static inline uint64_t ozi_apg_signed_residue(int64_t harmonic, uint64_t residue,
                                               uint64_t modulus) {
    uint64_t magnitude, product;
    if (!modulus) return 0u;
    if (harmonic >= 0) {
        magnitude = (uint64_t)harmonic;
        return ozi_apg_mul_mod_u64(magnitude % modulus, residue % modulus, modulus);
    }
    magnitude = (uint64_t)(-(harmonic + 1)) + 1u;
    product = ozi_apg_mul_mod_u64(magnitude % modulus, residue % modulus, modulus);
    return product ? modulus - product : 0u;
}

static inline void ozi_apg_sort_terms(OziApgSparseTerm *terms, size_t count) {
    for (size_t i = 1u; i < count; ++i) {
        OziApgSparseTerm value = terms[i];
        size_t j = i;
        while (j && terms[j - 1u].residue > value.residue) {
            terms[j] = terms[j - 1u];
            --j;
        }
        terms[j] = value;
    }
}

/* Canonical sparse form of a_h=(1/n) sum_p [h e_p / D]. */
static inline int ozi_apg_sparse_entry(uint64_t phase_modulus,
                                       const uint64_t *phase_residues,
                                       size_t sample_count,
                                       int64_t harmonic_difference,
                                       OziApgSparseEntry *out) {
    size_t merged = 0u;
    uint64_t common_gcd;
    if (!out || !phase_modulus || !phase_residues || !sample_count ||
        sample_count > OZI_APG_MAX_TERMS) return 0;
    for (size_t i = 0u; i < sample_count; ++i) {
        out->terms[i].residue = ozi_apg_signed_residue(
            harmonic_difference, phase_residues[i], phase_modulus);
        out->terms[i].coefficient = 1u;
    }
    ozi_apg_sort_terms(out->terms, sample_count);
    for (size_t i = 0u; i < sample_count; ++i) {
        if (merged && out->terms[merged - 1u].residue == out->terms[i].residue)
            ++out->terms[merged - 1u].coefficient;
        else
            out->terms[merged++] = out->terms[i];
    }
    common_gcd = (uint64_t)sample_count;
    for (size_t i = 0u; i < merged; ++i)
        common_gcd = ozi_apg_gcd_u64(common_gcd, out->terms[i].coefficient);
    out->phase_modulus = phase_modulus;
    out->coefficient_denominator = (uint64_t)sample_count / common_gcd;
    out->term_count = merged;
    for (size_t i = 0u; i < merged; ++i)
        out->terms[i].coefficient /= common_gcd;
    return 1;
}

static inline int ozi_apg_sparse_star(const OziApgSparseEntry *input,
                                      OziApgSparseEntry *out) {
    if (!input || !out || !input->phase_modulus ||
        input->term_count > OZI_APG_MAX_TERMS) return 0;
    *out = *input;
    for (size_t i = 0u; i < out->term_count; ++i) {
        uint64_t r = out->terms[i].residue % out->phase_modulus;
        out->terms[i].residue = r ? out->phase_modulus - r : 0u;
    }
    ozi_apg_sort_terms(out->terms, out->term_count);
    return 1;
}

static inline int ozi_apg_sparse_equal(const OziApgSparseEntry *a,
                                       const OziApgSparseEntry *b) {
    if (!a || !b || a->phase_modulus != b->phase_modulus ||
        a->coefficient_denominator != b->coefficient_denominator ||
        a->term_count != b->term_count) return 0;
    for (size_t i = 0u; i < a->term_count; ++i)
        if (a->terms[i].residue != b->terms[i].residue ||
            a->terms[i].coefficient != b->terms[i].coefficient) return 0;
    return 1;
}

static inline uint64_t ozi_apg_sparse_mod(const OziApgSparseEntry *entry,
                                          uint64_t root, uint64_t prime) {
    uint64_t sum = 0u;
    if (!entry || !entry->coefficient_denominator || !prime) return 0u;
    for (size_t i = 0u; i < entry->term_count; ++i) {
        uint64_t phase = ozi_apg_pow_mod_u64(root, entry->terms[i].residue, prime);
        uint64_t weighted = ozi_apg_mul_mod_u64(
            entry->terms[i].coefficient % prime, phase, prime);
        sum += weighted;
        if (sum >= prime) sum %= prime;
    }
    uint64_t inverse = ozi_apg_pow_mod_u64(
        entry->coefficient_denominator % prime, prime - 2u, prime);
    return ozi_apg_mul_mod_u64(sum % prime, inverse, prime);
}

static inline int ozi_apg_root_exact_order(uint64_t root, uint64_t order,
                                           uint64_t prime) {
    uint64_t remaining = order;
    if (prime < 2u || !order || ozi_apg_pow_mod_u64(root, order, prime) != 1u)
        return 0;
    for (uint64_t factor = 2u; factor * factor <= remaining; ++factor) {
        if (remaining % factor) continue;
        if (ozi_apg_pow_mod_u64(root, order / factor, prime) == 1u) return 0;
        while (remaining % factor == 0u) remaining /= factor;
    }
    if (remaining > 1u && ozi_apg_pow_mod_u64(root, order / remaining, prime) == 1u)
        return 0;
    return 1;
}

static inline int ozi_apg_matrix_mod(const uint64_t *phase_residues,
                                     size_t sample_count,
                                     uint64_t phase_modulus,
                                     const int32_t *harmonics,
                                     size_t harmonic_count,
                                     uint64_t root,
                                     uint64_t prime,
                                     uint64_t *matrix) {
    if (!phase_residues || !harmonics || !matrix || !sample_count ||
        !harmonic_count || harmonic_count > OZI_APG_MAX_HARMONICS) return 0;
    for (size_t row = 0u; row < harmonic_count; ++row)
        for (size_t column = 0u; column < harmonic_count; ++column) {
            OziApgSparseEntry entry;
            int64_t difference = (int64_t)harmonics[column] - harmonics[row];
            if (!ozi_apg_sparse_entry(phase_modulus, phase_residues, sample_count,
                                      difference, &entry)) return 0;
            matrix[row * harmonic_count + column] =
                ozi_apg_sparse_mod(&entry, root, prime);
        }
    return 1;
}

static inline int ozi_apg_analysis_matrix_mod(const uint64_t *phase_residues,
                                              size_t sample_count,
                                              uint64_t phase_modulus,
                                              const int32_t *harmonics,
                                              size_t harmonic_count,
                                              uint64_t root,
                                              uint64_t prime,
                                              uint64_t *matrix) {
    if (!phase_residues || !harmonics || !matrix) return 0;
    for (size_t row = 0u; row < sample_count; ++row)
        for (size_t column = 0u; column < harmonic_count; ++column) {
            uint64_t exponent = ozi_apg_signed_residue(
                harmonics[column], phase_residues[row], phase_modulus);
            matrix[row * harmonic_count + column] =
                ozi_apg_pow_mod_u64(root, exponent, prime);
        }
    return 1;
}

static inline int ozi_apg_mod_determinant(const uint64_t *matrix, size_t count,
                                          uint64_t prime, uint64_t *determinant) {
    uint64_t work[OZI_APG_MAX_HARMONICS * OZI_APG_MAX_HARMONICS];
    uint64_t det = 1u;
    if (!matrix || !determinant || !count || count > OZI_APG_MAX_HARMONICS ||
        prime < 3u) return 0;
    for (size_t i = 0u; i < count * count; ++i) work[i] = matrix[i] % prime;
    for (size_t column = 0u; column < count; ++column) {
        size_t pivot = column;
        while (pivot < count && work[pivot * count + column] == 0u) ++pivot;
        if (pivot == count) {
            *determinant = 0u;
            return 1;
        }
        if (pivot != column) {
            for (size_t c = column; c < count; ++c) {
                uint64_t t = work[column * count + c];
                work[column * count + c] = work[pivot * count + c];
                work[pivot * count + c] = t;
            }
            det = det ? prime - det : 0u;
        }
        uint64_t pivot_value = work[column * count + column];
        det = ozi_apg_mul_mod_u64(det, pivot_value, prime);
        uint64_t inverse = ozi_apg_pow_mod_u64(pivot_value, prime - 2u, prime);
        for (size_t row = column + 1u; row < count; ++row) {
            uint64_t factor = ozi_apg_mul_mod_u64(
                work[row * count + column], inverse, prime);
            for (size_t c = column; c < count; ++c) {
                uint64_t subtract = ozi_apg_mul_mod_u64(
                    factor, work[column * count + c], prime);
                uint64_t value = work[row * count + c];
                work[row * count + c] = value >= subtract ?
                    value - subtract : value + prime - subtract;
            }
        }
    }
    *determinant = det;
    return 1;
}

#endif
