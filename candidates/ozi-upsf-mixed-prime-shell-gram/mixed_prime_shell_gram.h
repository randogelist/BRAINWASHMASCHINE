#ifndef OZI_UPSF_MIXED_PRIME_SHELL_GRAM_H
#define OZI_UPSF_MIXED_PRIME_SHELL_GRAM_H

#include <stddef.h>
#include <stdint.h>

#include "../ozi-upsf-actual-prime-gram/actual_prime_gram.h"

#define OZI_MPS_ROW_COUNT 3u
#define OZI_MPS_OZI_COLUMNS 3u
#define OZI_MPS_SHELL_COLUMNS 2u
#define OZI_MPS_COLUMN_COUNT 5u
#define OZI_MPS_MATRIX_CAPACITY 25u

typedef enum {
    OZI_MPS_OK = 0,
    OZI_MPS_INVALID_ARGUMENT = 1,
    OZI_MPS_PHASE_FAILURE = 2,
    OZI_MPS_ROOT_ORDER_FAILURE = 3,
    OZI_MPS_SAMPLE_RANK_OBSTRUCTION = 4
} OziMpsStatus;

static inline uint64_t ozi_mps_signed_fraction_mod(int64_t numerator,
                                                   uint64_t denominator,
                                                   uint64_t prime) {
    uint64_t magnitude;
    uint64_t residue;
    uint64_t inverse;
    if (!denominator || !prime || denominator % prime == 0u) return 0u;
    if (numerator >= 0) {
        residue = (uint64_t)numerator % prime;
    } else {
        magnitude = (uint64_t)(-(numerator + 1)) + 1u;
        residue = magnitude % prime;
        if (residue) residue = prime - residue;
    }
    inverse = ozi_apg_pow_mod_u64(denominator % prime, prime - 2u, prime);
    return ozi_apg_mul_mod_u64(residue, inverse, prime);
}

/* The singleton H=1 shell columns are stored with common scalar denominator 4.
   q=3: (1/2,-1,1/2) -> (2,-4,2)/4.
   q=5: (1/4,1/4,-1) -> (1,1,-4)/4. */
static inline int ozi_mps_shell_scaled_value(uint32_t denominator,
                                             uint32_t sample,
                                             int32_t *scaled_numerator) {
    if (!scaled_numerator) return 0;
    if (denominator == 3u) {
        *scaled_numerator = sample % 3u == 0u ? -4 : 2;
        return 1;
    }
    if (denominator == 5u) {
        *scaled_numerator = sample % 5u == 0u ? -4 : 1;
        return 1;
    }
    return 0;
}

static inline int ozi_mps_build_analysis_mod(const uint64_t phase_residues[OZI_MPS_ROW_COUNT],
                                             uint64_t phase_modulus,
                                             uint64_t root,
                                             uint64_t prime,
                                             uint64_t matrix[OZI_MPS_ROW_COUNT * OZI_MPS_COLUMN_COUNT]) {
    static const uint32_t samples[OZI_MPS_ROW_COUNT] = {2u, 3u, 5u};
    static const int32_t harmonics[OZI_MPS_OZI_COLUMNS] = {0, 1, 2};
    static const uint32_t shell_denominators[OZI_MPS_SHELL_COLUMNS] = {3u, 5u};
    if (!phase_residues || !phase_modulus || !root || !prime || !matrix)
        return 0;
    for (size_t row = 0u; row < OZI_MPS_ROW_COUNT; ++row) {
        for (size_t column = 0u; column < OZI_MPS_OZI_COLUMNS; ++column) {
            uint64_t exponent = ozi_apg_signed_residue(
                harmonics[column], phase_residues[row], phase_modulus);
            matrix[row * OZI_MPS_COLUMN_COUNT + column] =
                ozi_apg_pow_mod_u64(root, exponent, prime);
        }
        for (size_t shell = 0u; shell < OZI_MPS_SHELL_COLUMNS; ++shell) {
            int32_t scaled;
            if (!ozi_mps_shell_scaled_value(shell_denominators[shell], samples[row],
                                            &scaled))
                return 0;
            matrix[row * OZI_MPS_COLUMN_COUNT + OZI_MPS_OZI_COLUMNS + shell] =
                ozi_mps_signed_fraction_mod((int64_t)scaled, 4u, prime);
        }
    }
    return 1;
}

static inline uint64_t ozi_mps_conjugate_column_entry(
    size_t row, size_t column,
    const uint64_t phase_residues[OZI_MPS_ROW_COUNT],
    uint64_t phase_modulus, uint64_t root, uint64_t prime,
    const uint64_t analysis[OZI_MPS_ROW_COUNT * OZI_MPS_COLUMN_COUNT]) {
    static const int32_t harmonics[OZI_MPS_OZI_COLUMNS] = {0, 1, 2};
    if (column < OZI_MPS_OZI_COLUMNS) {
        uint64_t exponent = ozi_apg_signed_residue(
            -(int64_t)harmonics[column], phase_residues[row], phase_modulus);
        return ozi_apg_pow_mod_u64(root, exponent, prime);
    }
    return analysis[row * OZI_MPS_COLUMN_COUNT + column] % prime;
}

static inline int ozi_mps_build_gram_mod(
    const uint64_t phase_residues[OZI_MPS_ROW_COUNT],
    uint64_t phase_modulus, uint64_t root, uint64_t prime,
    const uint64_t analysis[OZI_MPS_ROW_COUNT * OZI_MPS_COLUMN_COUNT],
    uint64_t gram[OZI_MPS_COLUMN_COUNT * OZI_MPS_COLUMN_COUNT]) {
    uint64_t inverse_rows;
    if (!phase_residues || !phase_modulus || !root || !prime || !analysis || !gram)
        return 0;
    inverse_rows = ozi_apg_pow_mod_u64(OZI_MPS_ROW_COUNT, prime - 2u, prime);
    for (size_t left_column = 0u; left_column < OZI_MPS_COLUMN_COUNT; ++left_column)
        for (size_t right_column = 0u; right_column < OZI_MPS_COLUMN_COUNT; ++right_column) {
            uint64_t sum = 0u;
            for (size_t row = 0u; row < OZI_MPS_ROW_COUNT; ++row) {
                uint64_t left = ozi_mps_conjugate_column_entry(
                    row, left_column, phase_residues, phase_modulus, root, prime,
                    analysis);
                uint64_t right = analysis[row * OZI_MPS_COLUMN_COUNT + right_column] % prime;
                uint64_t term = ozi_apg_mul_mod_u64(left, right, prime);
                sum = ozi_apg_add_mod_u64(sum, term, prime);
            }
            gram[left_column * OZI_MPS_COLUMN_COUNT + right_column] =
                ozi_apg_mul_mod_u64(sum, inverse_rows, prime);
        }
    return 1;
}

static inline int ozi_mps_rank_mod(const uint64_t *matrix,
                                   size_t rows,
                                   size_t columns,
                                   uint64_t prime,
                                   size_t *rank_out) {
    uint64_t work[OZI_MPS_MATRIX_CAPACITY];
    size_t rank = 0u;
    if (!matrix || !rank_out || !rows || !columns ||
        rows * columns > OZI_MPS_MATRIX_CAPACITY || prime < 3u)
        return 0;
    for (size_t i = 0u; i < rows * columns; ++i) work[i] = matrix[i] % prime;
    for (size_t column = 0u; column < columns && rank < rows; ++column) {
        size_t pivot = rank;
        while (pivot < rows && work[pivot * columns + column] == 0u) ++pivot;
        if (pivot == rows) continue;
        if (pivot != rank) {
            for (size_t c = 0u; c < columns; ++c) {
                uint64_t t = work[rank * columns + c];
                work[rank * columns + c] = work[pivot * columns + c];
                work[pivot * columns + c] = t;
            }
        }
        uint64_t inverse = ozi_apg_pow_mod_u64(
            work[rank * columns + column], prime - 2u, prime);
        for (size_t c = column; c < columns; ++c)
            work[rank * columns + c] = ozi_apg_mul_mod_u64(
                work[rank * columns + c], inverse, prime);
        for (size_t row = 0u; row < rows; ++row) {
            if (row == rank) continue;
            uint64_t factor = work[row * columns + column];
            if (!factor) continue;
            for (size_t c = column; c < columns; ++c) {
                uint64_t subtract = ozi_apg_mul_mod_u64(
                    factor, work[rank * columns + c], prime);
                uint64_t value = work[row * columns + c];
                work[row * columns + c] = value >= subtract ?
                    value - subtract : value + prime - subtract;
            }
        }
        ++rank;
    }
    *rank_out = rank;
    return 1;
}

static inline int ozi_mps_sample_rank_obstruction(size_t rows, size_t source_columns) {
    return source_columns > rows;
}

/* Integer dot products of the two shell columns after scaling both by 4.
   The normalized Gram is this matrix divided by 3*4^2=48. */
static inline void ozi_mps_shell_scaled_dot_matrix(int64_t dot[4]) {
    dot[0] = 24;
    dot[1] = -10;
    dot[2] = -10;
    dot[3] = 18;
}

#endif
