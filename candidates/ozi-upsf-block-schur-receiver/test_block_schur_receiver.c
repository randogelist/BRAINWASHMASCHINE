#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#define MODULUS 11927278273ULL
#define MATRIX_MAX 7u

static uint64_t add_mod(uint64_t a, uint64_t b) {
    a %= MODULUS;
    b %= MODULUS;
    return a >= MODULUS - b ? a - (MODULUS - b) : a + b;
}

static uint64_t sub_mod(uint64_t a, uint64_t b) {
    a %= MODULUS;
    b %= MODULUS;
    return a >= b ? a - b : a + MODULUS - b;
}

static uint64_t mul_mod(uint64_t a, uint64_t b) {
    uint64_t result = 0u;
    a %= MODULUS;
    b %= MODULUS;
    while (b) {
        if (b & 1u) result = add_mod(result, a);
        b >>= 1u;
        if (b) a = add_mod(a, a);
    }
    return result;
}

static uint64_t pow_mod(uint64_t a, uint64_t exponent) {
    uint64_t result = 1u;
    while (exponent) {
        if (exponent & 1u) result = mul_mod(result, a);
        exponent >>= 1u;
        if (exponent) a = mul_mod(a, a);
    }
    return result;
}

static uint64_t inverse_mod(uint64_t a) {
    return pow_mod(a, MODULUS - 2u);
}

static void matrix_multiply(const uint64_t *a, size_t a_rows, size_t inner,
                            const uint64_t *b, size_t b_columns,
                            uint64_t *out) {
    for (size_t row = 0u; row < a_rows; ++row) {
        for (size_t column = 0u; column < b_columns; ++column) {
            uint64_t sum = 0u;
            for (size_t k = 0u; k < inner; ++k)
                sum = add_mod(sum, mul_mod(a[row * inner + k],
                                           b[k * b_columns + column]));
            out[row * b_columns + column] = sum;
        }
    }
}

static int matrix_equal(const uint64_t *a, const uint64_t *b, size_t count) {
    for (size_t i = 0u; i < count; ++i)
        if (a[i] % MODULUS != b[i] % MODULUS) return 0;
    return 1;
}

static int inverse_and_determinant(const uint64_t *input, size_t n,
                                   uint64_t *inverse, uint64_t *determinant) {
    uint64_t work[MATRIX_MAX][2u * MATRIX_MAX];
    uint64_t det = 1u;
    if (!input || !inverse || !determinant || !n || n > MATRIX_MAX) return 0;

    for (size_t row = 0u; row < n; ++row) {
        for (size_t column = 0u; column < 2u * n; ++column) {
            work[row][column] = column < n ?
                input[row * n + column] % MODULUS :
                (column - n == row ? 1u : 0u);
        }
    }

    for (size_t column = 0u; column < n; ++column) {
        size_t pivot = column;
        while (pivot < n && work[pivot][column] == 0u) ++pivot;
        if (pivot == n) {
            *determinant = 0u;
            return 0;
        }
        if (pivot != column) {
            for (size_t j = 0u; j < 2u * n; ++j) {
                uint64_t temporary = work[column][j];
                work[column][j] = work[pivot][j];
                work[pivot][j] = temporary;
            }
            det = det ? MODULUS - det : 0u;
        }

        uint64_t pivot_value = work[column][column];
        uint64_t pivot_inverse = inverse_mod(pivot_value);
        det = mul_mod(det, pivot_value);
        for (size_t j = 0u; j < 2u * n; ++j)
            work[column][j] = mul_mod(work[column][j], pivot_inverse);

        for (size_t row = 0u; row < n; ++row) {
            if (row == column) continue;
            uint64_t factor = work[row][column];
            for (size_t j = 0u; j < 2u * n; ++j)
                work[row][j] = sub_mod(work[row][j],
                                       mul_mod(factor, work[column][j]));
        }
    }

    for (size_t row = 0u; row < n; ++row)
        for (size_t column = 0u; column < n; ++column)
            inverse[row * n + column] = work[row][n + column];
    *determinant = det;
    return 1;
}

static uint64_t determinant_only(const uint64_t *input, size_t n) {
    uint64_t inverse[MATRIX_MAX * MATRIX_MAX];
    uint64_t determinant = 0u;
    if (!inverse_and_determinant(input, n, inverse, &determinant))
        return determinant;
    return determinant;
}

int main(void) {
    static const uint32_t rows[6] = {2u, 3u, 5u, 7u, 11u, 13u};
    static const uint64_t residues[6] = {
        851948448u, 1671129648u, 2927912160u,
        1190274456u, 622099716u, 1840702955u
    };
    static const uint64_t expected_schur[4] = {
        2285562588u, 7681128544u,
        4293833317u, 1702495825u
    };

    const uint64_t root = 10000u;
    const uint64_t root_inverse = inverse_mod(root);
    const uint64_t inverse_two = inverse_mod(2u);
    const uint64_t inverse_four = inverse_mod(4u);
    uint64_t analysis[30];
    uint64_t analysis_star[30];

    for (size_t row = 0u; row < 6u; ++row) {
        uint64_t z = pow_mod(root, residues[row]);
        uint64_t z_star = pow_mod(root_inverse, residues[row]);
        uint64_t values[5] = {
            1u,
            z,
            mul_mod(z, z),
            rows[row] == 3u ? MODULUS - 1u : inverse_two,
            rows[row] == 5u ? MODULUS - 1u : inverse_four
        };
        uint64_t star_values[5] = {
            1u,
            z_star,
            mul_mod(z_star, z_star),
            values[3],
            values[4]
        };
        for (size_t column = 0u; column < 5u; ++column) {
            analysis[row * 5u + column] = values[column];
            analysis_star[column * 6u + row] = star_values[column];
        }
    }

    uint64_t gram[25];
    uint64_t gram_inverse[25];
    uint64_t determinant = 0u;
    uint64_t adjugate[25];
    matrix_multiply(analysis_star, 5u, 6u, analysis, 5u, gram);
    if (!inverse_and_determinant(gram, 5u, gram_inverse, &determinant) ||
        determinant != 2517278601u) return EXIT_FAILURE;
    for (size_t i = 0u; i < 25u; ++i)
        adjugate[i] = mul_mod(determinant, gram_inverse[i]);

    uint64_t innovation[12] = {
        2u, 0u,
        1u, 0u,
        MODULUS - 1u, 0u,
        1u, 0u,
        MODULUS - 1u, 0u,
        MODULUS - 1u, 1u
    };
    uint64_t innovation_star[12];
    for (size_t row = 0u; row < 6u; ++row)
        for (size_t column = 0u; column < 2u; ++column)
            innovation_star[column * 6u + row] = innovation[row * 2u + column];

    uint64_t cross[10], cross_star[10], innovation_gram[4];
    uint64_t temporary_5x2[10], temporary_2x2[4], schur_ff[4];
    matrix_multiply(analysis_star, 5u, 6u, innovation, 2u, cross);
    matrix_multiply(innovation_star, 2u, 6u, analysis, 5u, cross_star);
    matrix_multiply(innovation_star, 2u, 6u, innovation, 2u, innovation_gram);
    matrix_multiply(adjugate, 5u, 5u, cross, 2u, temporary_5x2);
    matrix_multiply(cross_star, 2u, 5u, temporary_5x2, 2u, temporary_2x2);
    for (size_t i = 0u; i < 4u; ++i)
        schur_ff[i] = sub_mod(mul_mod(determinant, innovation_gram[i]),
                              temporary_2x2[i]);
    if (!matrix_equal(schur_ff, expected_schur, 4u) ||
        determinant_only(schur_ff, 2u) != 0u) return EXIT_FAILURE;

    uint64_t coefficient[10], projected[12], residual[12], orthogonality[10];
    matrix_multiply(adjugate, 5u, 5u, cross, 2u, coefficient);
    matrix_multiply(analysis, 6u, 5u, coefficient, 2u, projected);
    for (size_t i = 0u; i < 12u; ++i)
        residual[i] = sub_mod(mul_mod(determinant, innovation[i]), projected[i]);
    matrix_multiply(analysis_star, 5u, 6u, residual, 2u, orthogonality);
    for (size_t i = 0u; i < 10u; ++i)
        if (orthogonality[i] != 0u) return EXIT_FAILURE;

    uint64_t cross_adjugate[10], cross_adjugate_analysis[12];
    uint64_t residual_star[12], residual_gram[4], determinant_schur[4];
    matrix_multiply(cross_star, 2u, 5u, adjugate, 5u, cross_adjugate);
    matrix_multiply(cross_adjugate, 2u, 5u, analysis_star, 6u,
                    cross_adjugate_analysis);
    for (size_t i = 0u; i < 12u; ++i)
        residual_star[i] = sub_mod(mul_mod(determinant, innovation_star[i]),
                                   cross_adjugate_analysis[i]);
    matrix_multiply(residual_star, 2u, 6u, residual, 2u, residual_gram);
    for (size_t i = 0u; i < 4u; ++i)
        determinant_schur[i] = mul_mod(determinant, schur_ff[i]);
    if (!matrix_equal(residual_gram, determinant_schur, 4u))
        return EXIT_FAILURE;

    uint64_t left_inverse_ff[30], left_times_analysis[25];
    matrix_multiply(adjugate, 5u, 5u, analysis_star, 6u, left_inverse_ff);
    matrix_multiply(left_inverse_ff, 5u, 6u, analysis, 5u,
                    left_times_analysis);
    for (size_t row = 0u; row < 5u; ++row)
        for (size_t column = 0u; column < 5u; ++column)
            if (left_times_analysis[row * 5u + column] !=
                (row == column ? determinant : 0u)) return EXIT_FAILURE;

    uint64_t scaled_projector[36], projector_square[36], expected_square[36];
    uint64_t projector_analysis[30], expected_analysis[30];
    matrix_multiply(analysis, 6u, 5u, left_inverse_ff, 6u,
                    scaled_projector);
    matrix_multiply(scaled_projector, 6u, 6u, scaled_projector, 6u,
                    projector_square);
    for (size_t i = 0u; i < 36u; ++i)
        expected_square[i] = mul_mod(determinant, scaled_projector[i]);
    if (!matrix_equal(projector_square, expected_square, 36u))
        return EXIT_FAILURE;
    matrix_multiply(scaled_projector, 6u, 6u, analysis, 5u,
                    projector_analysis);
    for (size_t i = 0u; i < 30u; ++i)
        expected_analysis[i] = mul_mod(determinant, analysis[i]);
    if (!matrix_equal(projector_analysis, expected_analysis, 30u))
        return EXIT_FAILURE;

    uint64_t complement[36];
    for (size_t i = 0u; i < 36u; ++i) {
        uint64_t diagonal = i / 6u == i % 6u ? determinant : 0u;
        complement[i] = sub_mod(diagonal, scaled_projector[i]);
    }
    uint64_t test_map[30];
    for (size_t row = 0u; row < 5u; ++row)
        for (size_t column = 0u; column < 6u; ++column)
            test_map[row * 6u + column] = (uint64_t)((row + 2u) * (column + 3u));

    uint64_t kernel_term[30], kernel_times_analysis[25];
    uint64_t perturbed_receiver[30], perturbed_restriction[25];
    matrix_multiply(test_map, 5u, 6u, complement, 6u, kernel_term);
    matrix_multiply(kernel_term, 5u, 6u, analysis, 5u,
                    kernel_times_analysis);
    for (size_t i = 0u; i < 25u; ++i)
        if (kernel_times_analysis[i] != 0u) return EXIT_FAILURE;
    for (size_t i = 0u; i < 30u; ++i)
        perturbed_receiver[i] = add_mod(left_inverse_ff[i], kernel_term[i]);
    matrix_multiply(perturbed_receiver, 5u, 6u, analysis, 5u,
                    perturbed_restriction);
    if (!matrix_equal(perturbed_restriction, left_times_analysis, 25u))
        return EXIT_FAILURE;

    uint64_t receiver_temporary[25], receiver_gram_0[25], receiver_gram_1[25];
    matrix_multiply(left_times_analysis, 5u, 5u, gram, 5u,
                    receiver_temporary);
    matrix_multiply(receiver_temporary, 5u, 5u, left_times_analysis, 5u,
                    receiver_gram_0);
    matrix_multiply(receiver_temporary, 5u, 5u, perturbed_restriction, 5u,
                    receiver_gram_1);
    if (!matrix_equal(receiver_gram_0, receiver_gram_1, 25u))
        return EXIT_FAILURE;

    puts("PASS block Schur/receiver quotient: batch residual, scaled projector, kernel-equivalent receiver");
    printf("det_structured=%llu\n", (unsigned long long)determinant);
    printf("schur_ff=[%llu,%llu;%llu,%llu]\n",
           (unsigned long long)schur_ff[0],
           (unsigned long long)schur_ff[1],
           (unsigned long long)schur_ff[2],
           (unsigned long long)schur_ff[3]);
    return EXIT_SUCCESS;
}
