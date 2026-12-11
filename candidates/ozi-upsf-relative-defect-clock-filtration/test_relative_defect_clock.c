#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int64_t x[9];
} Matrix3;

static Matrix3 matrix3_add(Matrix3 a, Matrix3 b) {
    Matrix3 r;
    for (size_t i = 0u; i < 9u; ++i) r.x[i] = a.x[i] + b.x[i];
    return r;
}

static Matrix3 matrix3_sub(Matrix3 a, Matrix3 b) {
    Matrix3 r;
    for (size_t i = 0u; i < 9u; ++i) r.x[i] = a.x[i] - b.x[i];
    return r;
}

static Matrix3 matrix3_scale(Matrix3 a, int64_t s) {
    Matrix3 r;
    for (size_t i = 0u; i < 9u; ++i) r.x[i] = s * a.x[i];
    return r;
}

static Matrix3 matrix3_transpose(Matrix3 a) {
    Matrix3 r;
    for (size_t i = 0u; i < 3u; ++i)
        for (size_t j = 0u; j < 3u; ++j)
            r.x[3u * i + j] = a.x[3u * j + i];
    return r;
}

static Matrix3 matrix3_multiply(Matrix3 a, Matrix3 b) {
    Matrix3 r = {{0}};
    for (size_t i = 0u; i < 3u; ++i)
        for (size_t j = 0u; j < 3u; ++j)
            for (size_t k = 0u; k < 3u; ++k)
                r.x[3u * i + j] += a.x[3u * i + k] * b.x[3u * k + j];
    return r;
}

static int matrix3_equal(Matrix3 a, Matrix3 b) {
    for (size_t i = 0u; i < 9u; ++i)
        if (a.x[i] != b.x[i]) return 0;
    return 1;
}

static int64_t matrix3_det(Matrix3 a) {
    return a.x[0] * (a.x[4] * a.x[8] - a.x[5] * a.x[7])
         - a.x[1] * (a.x[3] * a.x[8] - a.x[5] * a.x[6])
         + a.x[2] * (a.x[3] * a.x[7] - a.x[4] * a.x[6]);
}

static int matrix3_psd(Matrix3 a) {
    if (!matrix3_equal(a, matrix3_transpose(a))) return 0;
    if (a.x[0] < 0 || a.x[4] < 0 || a.x[8] < 0) return 0;
    if (a.x[0] * a.x[4] - a.x[1] * a.x[3] < 0) return 0;
    if (a.x[0] * a.x[8] - a.x[2] * a.x[6] < 0) return 0;
    if (a.x[4] * a.x[8] - a.x[5] * a.x[7] < 0) return 0;
    return matrix3_det(a) >= 0;
}

static Matrix3 outer_weighted(const int64_t v[3], int64_t weight) {
    Matrix3 r;
    for (size_t i = 0u; i < 3u; ++i)
        for (size_t j = 0u; j < 3u; ++j)
            r.x[3u * i + j] = weight * v[i] * v[j];
    return r;
}

static void matrix3_vector(Matrix3 a, const int64_t v[3], int64_t out[3]) {
    for (size_t i = 0u; i < 3u; ++i) {
        out[i] = 0;
        for (size_t j = 0u; j < 3u; ++j)
            out[i] += a.x[3u * i + j] * v[j];
    }
}

static int64_t quadratic(Matrix3 a, const int64_t v[3]) {
    int64_t av[3];
    int64_t result = 0;
    matrix3_vector(a, v, av);
    for (size_t i = 0u; i < 3u; ++i) result += v[i] * av[i];
    return result;
}

static int zero_vector3(const int64_t v[3]) {
    return v[0] == 0 && v[1] == 0 && v[2] == 0;
}

static Matrix3 gram_2x3(const int64_t t[6], const int64_t j[4]) {
    int64_t jt[6] = {0};
    Matrix3 result = {{0}};
    for (size_t row = 0u; row < 2u; ++row)
        for (size_t column = 0u; column < 3u; ++column)
            for (size_t k = 0u; k < 2u; ++k)
                jt[3u * row + column] += j[2u * row + k] * t[3u * k + column];
    for (size_t row = 0u; row < 3u; ++row)
        for (size_t column = 0u; column < 3u; ++column)
            for (size_t k = 0u; k < 2u; ++k)
                result.x[3u * row + column] += t[3u * k + row] * jt[3u * k + column];
    return result;
}

static void multiply_2x2_2x3(const int64_t a[4], const int64_t b[6], int64_t out[6]) {
    for (size_t row = 0u; row < 2u; ++row)
        for (size_t column = 0u; column < 3u; ++column) {
            out[3u * row + column] = 0;
            for (size_t k = 0u; k < 2u; ++k)
                out[3u * row + column] += a[2u * row + k] * b[3u * k + column];
        }
}

static void multiply_2x3_3x3(const int64_t a[6], Matrix3 b, int64_t out[6]) {
    for (size_t row = 0u; row < 2u; ++row)
        for (size_t column = 0u; column < 3u; ++column) {
            out[3u * row + column] = 0;
            for (size_t k = 0u; k < 3u; ++k)
                out[3u * row + column] += a[3u * row + k] * b.x[3u * k + column];
        }
}

static int array_equal(const int64_t *a, const int64_t *b, size_t count) {
    for (size_t i = 0u; i < count; ++i)
        if (a[i] != b[i]) return 0;
    return 1;
}

int main(void) {
    const Matrix3 g = {{3,2,1, 2,6,4, 1,4,10}};
    const int64_t t0[6] = {1,0,1, 0,1,1};
    const int64_t identity2[4] = {1,0,0,1};
    const Matrix3 expected_h0 = {{1,0,1, 0,1,1, 1,1,2}};
    const int64_t f1[3] = {1,1,0};
    const int64_t f2[3] = {0,1,1};
    const int64_t f3[3] = {0,0,1};
    const Matrix3 h0 = gram_2x3(t0, identity2);
    const Matrix3 h1 = outer_weighted(f1, 2);
    const Matrix3 h2 = outer_weighted(f2, 3);
    const Matrix3 h3 = outer_weighted(f3, 5);
    const Matrix3 total = matrix3_add(matrix3_add(h0, h1), matrix3_add(h2, h3));
    const Matrix3 d0 = matrix3_sub(g, h0);
    const Matrix3 d1 = matrix3_sub(d0, h1);
    const Matrix3 d2 = matrix3_sub(d1, h2);
    const Matrix3 d3 = matrix3_sub(d2, h3);
    const Matrix3 expected_d0 = {{2,2,0, 2,5,3, 0,3,8}};
    const Matrix3 expected_d1 = {{0,0,0, 0,3,3, 0,3,8}};
    const Matrix3 expected_d2 = {{0,0,0, 0,0,0, 0,0,5}};
    const Matrix3 zero = {{0}};

    if (!matrix3_equal(h0, expected_h0) || !matrix3_equal(total, g) ||
        !matrix3_equal(d0, expected_d0) || !matrix3_equal(d1, expected_d1) ||
        !matrix3_equal(d2, expected_d2) || !matrix3_equal(d3, zero))
        return EXIT_FAILURE;

    const Matrix3 p0 = matrix3_sub(g, d0);
    const Matrix3 p1 = matrix3_sub(matrix3_scale(g, 5), matrix3_scale(d1, 6));
    const Matrix3 p2 = matrix3_sub(matrix3_scale(g, 35), matrix3_scale(d2, 51));
    const int64_t v0[3] = {-1,-1,1};
    const int64_t v1[3] = {-2,1,4};
    const int64_t v2[3] = {1,-5,7};
    int64_t pv[3];

    if (!matrix3_psd(p0) || !matrix3_psd(p1) || !matrix3_psd(p2))
        return EXIT_FAILURE;
    matrix3_vector(p0, v0, pv); if (!zero_vector3(pv)) return EXIT_FAILURE;
    matrix3_vector(p1, v1, pv); if (!zero_vector3(pv)) return EXIT_FAILURE;
    matrix3_vector(p2, v2, pv); if (!zero_vector3(pv)) return EXIT_FAILURE;
    if (quadratic(g, v0) != 13 || quadratic(d0, v0) != 13 ||
        quadratic(g, v1) != 186 || quadratic(d1, v1) != 155 ||
        quadratic(g, v2) != 357 || quadratic(d2, v2) != 245)
        return EXIT_FAILURE;

    const Matrix3 gc = {{1,0,0, 0,2,0, 0,0,3}};
    const Matrix3 l = {{0,0,0, 0,1,0, 0,0,2}};
    const int64_t tc[6] = {1,0,0, 0,1,0};
    const int64_t jc[4] = {1,0,0,2};
    const int64_t mc[4] = {0,0,0,1};
    const Matrix3 hc = gram_2x3(tc, jc);
    const Matrix3 dc = matrix3_sub(gc, hc);
    const Matrix3 fd = {{0,0,0, 0,0,0, 0,0,3}};
    const int64_t f[3] = {0,0,1};
    int64_t mt[6], tl[6], fl[3], mdf[3];

    if (!matrix3_equal(matrix3_multiply(gc, l),
                       matrix3_multiply(matrix3_transpose(l), gc)))
        return EXIT_FAILURE;
    multiply_2x2_2x3(mc, tc, mt);
    multiply_2x3_3x3(tc, l, tl);
    if (!array_equal(mt, tl, 6u)) return EXIT_FAILURE;
    if (!matrix3_equal(dc, fd) ||
        !matrix3_equal(matrix3_multiply(dc, l),
                       matrix3_multiply(matrix3_transpose(l), dc)) ||
        !matrix3_psd(matrix3_multiply(dc, l)))
        return EXIT_FAILURE;

    for (size_t column = 0u; column < 3u; ++column) {
        fl[column] = 0;
        for (size_t k = 0u; k < 3u; ++k)
            fl[column] += f[k] * l.x[3u * k + column];
        mdf[column] = 2 * f[column];
    }
    if (!array_equal(fl, mdf, 3u) ||
        !matrix3_equal(outer_weighted(f, 3), dc) ||
        !matrix3_equal(matrix3_add(hc, dc), gc))
        return EXIT_FAILURE;

    puts("PASS relative defect/clock filtration: rational pencils, nested tail, covariant completion");
    puts("eta_sequence=1,5/6,35/51,0");
    return EXIT_SUCCESS;
}
