#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

static void matrix_multiply(const int64_t *a, size_t a_rows, size_t inner,
                            const int64_t *b, size_t b_columns,
                            int64_t *out) {
    for (size_t row = 0u; row < a_rows; ++row)
        for (size_t column = 0u; column < b_columns; ++column) {
            int64_t sum = 0;
            for (size_t k = 0u; k < inner; ++k)
                sum += a[row * inner + k] * b[k * b_columns + column];
            out[row * b_columns + column] = sum;
        }
}

static void transpose(const int64_t *a, size_t rows, size_t columns,
                      int64_t *out) {
    for (size_t row = 0u; row < rows; ++row)
        for (size_t column = 0u; column < columns; ++column)
            out[column * rows + row] = a[row * columns + column];
}

static int matrix_equal(const int64_t *a, const int64_t *b, size_t count) {
    for (size_t i = 0u; i < count; ++i)
        if (a[i] != b[i]) return 0;
    return 1;
}

static int64_t determinant_three(const int64_t *a) {
    return a[0] * (a[4] * a[8] - a[5] * a[7])
         - a[1] * (a[3] * a[8] - a[5] * a[6])
         + a[2] * (a[3] * a[7] - a[4] * a[6]);
}

int main(void) {
    /* Increment columns X and the complete-prefix incidence matrix U. */
    static const int64_t increments[12] = {
        1, 0, 0,
        1, 1, 0,
        0, 1, 1,
        0, 0, 1
    };
    static const int64_t incidence[9] = {
        1, 1, 1,
        0, 1, 1,
        0, 0, 1
    };

    int64_t increments_star[12];
    int64_t incidence_star[9];
    int64_t windows[12];
    int64_t windows_star[12];
    int64_t increment_gram[9];
    int64_t window_gram[9];
    int64_t temporary[9];
    int64_t expected[9];

    transpose(increments, 4u, 3u, increments_star);
    transpose(incidence, 3u, 3u, incidence_star);
    matrix_multiply(increments, 4u, 3u, incidence, 3u, windows);
    transpose(windows, 4u, 3u, windows_star);
    matrix_multiply(increments_star, 3u, 4u, increments, 3u,
                    increment_gram);
    matrix_multiply(windows_star, 3u, 4u, windows, 3u, window_gram);
    matrix_multiply(incidence_star, 3u, 3u, increment_gram, 3u,
                    temporary);
    matrix_multiply(temporary, 3u, 3u, incidence, 3u, expected);
    if (!matrix_equal(window_gram, expected, 9u)) return EXIT_FAILURE;

    /* Structured column B=(1,1,1,1)^T has Gram A=4. Verify the
       fraction-free residual congruence S_ff(Y)=U^T S_ff(X) U. */
    static const int64_t structured[4] = {1, 1, 1, 1};
    int64_t cross_increment[3] = {0, 0, 0};
    int64_t cross_window[3] = {0, 0, 0};
    int64_t schur_increment[9];
    int64_t schur_window[9];

    for (size_t row = 0u; row < 4u; ++row)
        for (size_t column = 0u; column < 3u; ++column) {
            cross_increment[column] +=
                structured[row] * increments[row * 3u + column];
            cross_window[column] +=
                structured[row] * windows[row * 3u + column];
        }

    for (size_t row = 0u; row < 3u; ++row)
        for (size_t column = 0u; column < 3u; ++column) {
            schur_increment[row * 3u + column] =
                4 * increment_gram[row * 3u + column]
                - cross_increment[row] * cross_increment[column];
            schur_window[row * 3u + column] =
                4 * window_gram[row * 3u + column]
                - cross_window[row] * cross_window[column];
        }

    matrix_multiply(incidence_star, 3u, 3u, schur_increment, 3u,
                    temporary);
    matrix_multiply(temporary, 3u, 3u, incidence, 3u, expected);
    if (!matrix_equal(schur_window, expected, 9u)) return EXIT_FAILURE;

    /* Exact receiver-defect completion G=T^T T+F^T J_def F. */
    static const int64_t receiver[6] = {
        1, 0, 1,
        0, 1, 1
    };
    static const int64_t defect_receiver[9] = {
        1, 1, 0,
        0, 1, 1,
        0, 0, 1
    };
    static const int64_t defect_metric[9] = {
        2, 0, 0,
        0, 3, 0,
        0, 0, 5
    };
    static const int64_t expected_defect[9] = {
        2, 2, 0,
        2, 5, 3,
        0, 3, 8
    };
    static const int64_t expected_sample[9] = {
        3, 2, 1,
        2, 6, 4,
        1, 4, 10
    };

    int64_t receiver_star[6];
    int64_t defect_receiver_star[9];
    int64_t observed_gram[9];
    int64_t metric_times_defect[9];
    int64_t defect_gram[9];
    int64_t sample_gram[9];

    transpose(receiver, 2u, 3u, receiver_star);
    transpose(defect_receiver, 3u, 3u, defect_receiver_star);
    matrix_multiply(receiver_star, 3u, 2u, receiver, 3u,
                    observed_gram);
    matrix_multiply(defect_metric, 3u, 3u, defect_receiver, 3u,
                    metric_times_defect);
    matrix_multiply(defect_receiver_star, 3u, 3u,
                    metric_times_defect, 3u, defect_gram);

    for (size_t i = 0u; i < 9u; ++i)
        sample_gram[i] = observed_gram[i] + defect_gram[i];

    if (!matrix_equal(defect_gram, expected_defect, 9u)
        || !matrix_equal(sample_gram, expected_sample, 9u))
        return EXIT_FAILURE;
    if (determinant_three(defect_gram) != 30
        || determinant_three(sample_gram) != 102)
        return EXIT_FAILURE;

    puts("PASS prefix/defect completion: triangular windows, residual congruence, exact lossless receiver");
    puts("prefix_det=1 defect_det=30 sample_det=102");
    return EXIT_SUCCESS;
}
