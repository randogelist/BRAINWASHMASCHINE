#ifndef OZI_UPSF_EXACT_SCHUR_H
#define OZI_UPSF_EXACT_SCHUR_H

#include "exact_gram.h"
#include <stdint.h>
#include <stddef.h>

#define OZI_EXACT_SCHUR_MAX 16u

static inline int ozi_exact_mod_matrix_inverse(const uint32_t *matrix,
                                               size_t count,
                                               uint32_t prime,
                                               uint32_t *inverse) {
    if (!matrix || !inverse || !count || count > OZI_EXACT_SCHUR_MAX ||
        prime < 3u) return 0;

    uint32_t augmented[OZI_EXACT_SCHUR_MAX]
                      [2u * OZI_EXACT_SCHUR_MAX];
    for (size_t row = 0u; row < count; ++row)
        for (size_t column = 0u; column < 2u * count; ++column)
            augmented[row][column] = column < count ?
                matrix[row * count + column] % prime :
                (column - count == row ? 1u : 0u);

    for (size_t column = 0u; column < count; ++column) {
        size_t pivot = column;
        while (pivot < count && !augmented[pivot][column]) ++pivot;
        if (pivot == count) return 0;
        if (pivot != column)
            for (size_t entry = 0u; entry < 2u * count; ++entry) {
                uint32_t temporary = augmented[column][entry];
                augmented[column][entry] = augmented[pivot][entry];
                augmented[pivot][entry] = temporary;
            }

        uint32_t pivot_inverse = ozi_exact_mod_pow(
            augmented[column][column], (uint64_t)prime - 2u, prime);
        for (size_t entry = 0u; entry < 2u * count; ++entry)
            augmented[column][entry] = ozi_exact_mod_mul(
                augmented[column][entry], pivot_inverse, prime);

        for (size_t row = 0u; row < count; ++row) {
            if (row == column) continue;
            uint32_t factor = augmented[row][column];
            if (!factor) continue;
            for (size_t entry = 0u; entry < 2u * count; ++entry) {
                uint32_t subtract = ozi_exact_mod_mul(
                    factor, augmented[column][entry], prime);
                uint32_t value = augmented[row][entry];
                augmented[row][entry] = value >= subtract ?
                    value - subtract : value + prime - subtract;
            }
        }
    }

    for (size_t row = 0u; row < count; ++row)
        for (size_t column = 0u; column < count; ++column)
            inverse[row * count + column] =
                augmented[row][count + column];
    return 1;
}

/* Schur complement of the leading split-by-split block. */
static inline int ozi_exact_mod_schur_complement(const uint32_t *matrix,
                                                  size_t count,
                                                  size_t split,
                                                  uint32_t prime,
                                                  uint32_t *schur,
                                                  uint32_t *pivot_determinant) {
    if (!matrix || !schur || !pivot_determinant || count < 2u ||
        count > OZI_EXACT_SCHUR_MAX || !split || split >= count) return 0;

    uint32_t pivot[OZI_EXACT_SCHUR_MAX * OZI_EXACT_SCHUR_MAX] = {0u};
    uint32_t inverse[OZI_EXACT_SCHUR_MAX * OZI_EXACT_SCHUR_MAX] = {0u};
    for (size_t row = 0u; row < split; ++row)
        for (size_t column = 0u; column < split; ++column)
            pivot[row * split + column] =
                matrix[row * count + column] % prime;

    if (!ozi_exact_mod_determinant(
            pivot, split, prime, pivot_determinant) ||
        !*pivot_determinant ||
        !ozi_exact_mod_matrix_inverse(
            pivot, split, prime, inverse)) return 0;

    size_t remainder = count - split;
    for (size_t row = 0u; row < remainder; ++row)
        for (size_t column = 0u; column < remainder; ++column) {
            uint32_t correction = 0u;
            for (size_t left = 0u; left < split; ++left)
                for (size_t right = 0u; right < split; ++right) {
                    uint32_t c = matrix[(split + row) * count + left] % prime;
                    uint32_t b = matrix[right * count + split + column] % prime;
                    uint32_t term = ozi_exact_mod_mul(
                        ozi_exact_mod_mul(
                            c, inverse[left * split + right], prime),
                        b, prime);
                    correction = (correction + term) % prime;
                }
            uint32_t d = matrix[(split + row) * count + split + column] % prime;
            schur[row * remainder + column] = d >= correction ?
                d - correction : d + prime - correction;
        }
    return 1;
}

#endif
