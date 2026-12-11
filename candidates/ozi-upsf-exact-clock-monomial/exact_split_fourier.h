#ifndef OZI_UPSF_EXACT_SPLIT_FOURIER_H
#define OZI_UPSF_EXACT_SPLIT_FOURIER_H

#include "exact_gram.h"
#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint32_t modulus_n;
    uint32_t prime;
    uint32_t primitive_root;
    uint32_t character_count;
    uint32_t zero_determinant_count;
    uint32_t first_zero_character;
    uint32_t nonzero_determinant_product;
} OziExactSplitGramCertificate;

/* Verify that root has exact order n in the supplied prime field. The caller
   is responsible for supplying a prime modulus. */
static inline int ozi_exact_split_root_valid(uint32_t n,
                                             uint32_t root,
                                             uint32_t prime) {
    if (n < 2u || prime < 3u || !root || (prime - 1u) % n ||
        ozi_exact_mod_pow(root, n, prime) != 1u) return 0;
    uint32_t remaining = n;
    for (uint32_t factor = 2u;
         (uint64_t)factor * factor <= remaining;
         ++factor) {
        if (remaining % factor) continue;
        if (ozi_exact_mod_pow(root, n / factor, prime) == 1u) return 0;
        while (!(remaining % factor)) remaining /= factor;
    }
    if (remaining > 1u &&
        ozi_exact_mod_pow(root, n / remaining, prime) == 1u) return 0;
    return 1;
}

static inline int ozi_exact_gram_matrix_character_residue(
    const OziExactClock *clocks,
    size_t count,
    uint32_t character_root,
    uint32_t prime,
    uint32_t *matrix) {
    if (!clocks || !matrix || !count || count > OZI_EXACT_GRAM_MAX_MATRIX)
        return 0;
    for (size_t row = 0u; row < count; ++row)
        for (size_t column = 0u; column < count; ++column) {
            OziExactGramDescriptor descriptor;
            if (!ozi_exact_gram_descriptor(clocks[row], clocks[column],
                                           &descriptor)) return 0;
            matrix[row * count + column] =
                ozi_exact_gram_residue(descriptor, character_root, prime);
        }
    return 1;
}

/* Over a split prime field, u^N-1 has the N distinct roots root^x. Testing
   every x is therefore the exact finite Fourier decomposition of F_p[C_N],
   not a sample at one character. */
static inline int ozi_exact_split_gram_certificate(
    const OziExactClock *clocks,
    size_t count,
    uint32_t root,
    uint32_t prime,
    OziExactSplitGramCertificate *certificate) {
    if (!clocks || !certificate || !count ||
        count > OZI_EXACT_GRAM_MAX_MATRIX ||
        !ozi_exact_clock_valid(clocks[0]) ||
        !ozi_exact_split_root_valid(clocks[0].modulus_n, root, prime)) return 0;

    const uint32_t n = clocks[0].modulus_n;
    for (size_t i = 1u; i < count; ++i)
        if (!ozi_exact_clock_valid(clocks[i]) || clocks[i].modulus_n != n)
            return 0;

    uint32_t matrix[OZI_EXACT_GRAM_MAX_MATRIX * OZI_EXACT_GRAM_MAX_MATRIX];
    uint32_t character_root = 1u;
    uint32_t zero_count = 0u;
    uint32_t first_zero = n;
    uint32_t determinant_product = 1u;

    for (uint32_t character = 0u; character < n; ++character) {
        uint32_t determinant;
        if (!ozi_exact_gram_matrix_character_residue(
                clocks, count, character_root, prime, matrix) ||
            !ozi_exact_mod_determinant(matrix, count, prime, &determinant))
            return 0;
        if (!determinant) {
            if (!zero_count) first_zero = character;
            ++zero_count;
        } else {
            determinant_product =
                ozi_exact_mod_mul(determinant_product, determinant, prime);
        }
        character_root = ozi_exact_mod_mul(character_root, root, prime);
    }

    certificate->modulus_n = n;
    certificate->prime = prime;
    certificate->primitive_root = root;
    certificate->character_count = n;
    certificate->zero_determinant_count = zero_count;
    certificate->first_zero_character = first_zero;
    certificate->nonzero_determinant_product = determinant_product;
    return 1;
}

static inline int ozi_exact_split_gram_full_rank(
    const OziExactSplitGramCertificate *certificate) {
    return certificate && certificate->character_count &&
           !certificate->zero_determinant_count;
}

#endif
