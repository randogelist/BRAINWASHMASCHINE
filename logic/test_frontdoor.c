#include "frontdoor_bigint.h"
#include "frontdoor_model.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition, message) do { \
    if (!(condition)) { \
        fprintf(stderr, "TEST_FAIL: %s (line %d)\n", (message), __LINE__); \
        return 1; \
    } \
} while (0)

static int expect_decimal(const fd_big *value, const char *expected) {
    char *text = fd_big_to_decimal(value);
    int ok = text && strcmp(text, expected) == 0;
    if (!ok) {
        fprintf(stderr, "Expected %s, got %s\n", expected, text ? text : "<null>");
    }
    free(text);
    return ok;
}

static int test_bigint(void) {
    fd_big a;
    fd_big b;
    fd_big c;
    fd_big q;
    fd_big r;
    fd_big root;
    fd_big_init(&a);
    fd_big_init(&b);
    fd_big_init(&c);
    fd_big_init(&q);
    fd_big_init(&r);
    fd_big_init(&root);
    CHECK(fd_big_set_u64(&a, UINT64_C(4294967297)), "set a");
    CHECK(fd_big_set_u64(&b, UINT64_C(4294967299)), "set b");
    CHECK(fd_big_mul(&c, &a, &b), "multiply");
    CHECK(expect_decimal(&c, "18446744090889420803"), "multiply decimal");
    CHECK(fd_big_divmod(&q, &r, &c, &a), "divmod");
    CHECK(fd_big_cmp(&q, &b) == 0 && fd_big_is_zero(&r), "division inverse");
    CHECK(fd_big_set_u64(&a, 10U), "set root target");
    CHECK(fd_big_ceil_nth_root(&root, &a, 2U), "ceil sqrt");
    CHECK(expect_decimal(&root, "4"), "ceil sqrt 10 = 4");
    fd_big_free(&a);
    fd_big_free(&b);
    fd_big_free(&c);
    fd_big_free(&q);
    fd_big_free(&r);
    fd_big_free(&root);
    return 0;
}

static int test_model_s0(void) {
    fd_model model;
    fd_fraction s = {0U, 1U};
    char error[256] = {0};
    CHECK(fd_model_build(&model, 2U, s, 2U, error, sizeof(error)), error);
    CHECK(expect_decimal(&model.level[0].q, "9"), "q0");
    CHECK(expect_decimal(&model.level[0].ratio, "57"), "r0");
    CHECK(expect_decimal(&model.level[0].alphabet, "2"), "M0(s=0)");
    CHECK(expect_decimal(&model.level[1].q, "513"), "q1");
    CHECK(expect_decimal(&model.level[1].ratio, "261633"), "r1");
    CHECK(expect_decimal(&model.level[1].alphabet, "2"), "M1(s=0)");
    CHECK(expect_decimal(&model.level[2].q, "134217729"), "q2");
    CHECK(expect_decimal(&model.level[2].alphabet, "2"), "M2(s=0)");
    fd_model_free(&model);
    return 0;
}

static int test_model_s_half(void) {
    fd_model model;
    fd_plot_packet packet;
    fd_fraction s = {1U, 2U};
    char error[256] = {0};
    CHECK(fd_model_build(&model, 2U, s, 2U, error, sizeof(error)), error);
    CHECK(model.theta.numerator == 1U && model.theta.denominator == 2U,
          "theta(1/2)=1/2");
    CHECK(expect_decimal(&model.level[0].power_ceiling, "3"), "ceil sqrt q0");
    CHECK(expect_decimal(&model.level[0].weight, "9"), "w0");
    CHECK(expect_decimal(&model.level[0].alphabet, "6"), "M0");
    CHECK(expect_decimal(&model.level[1].power_ceiling, "23"), "ceil sqrt q1");
    CHECK(expect_decimal(&model.level[1].alphabet, "11375"), "M1");
    CHECK(expect_decimal(&model.level[2].power_ceiling, "11586"), "ceil sqrt q2");
    CHECK(expect_decimal(&model.level[2].alphabet, "1554841910518"), "M2");
    CHECK(fd_plot_packet_build(&packet, &model, 0U, 3U, error, sizeof(error)), error);
    CHECK(fabsl(packet.coefficient[0] - 1.0L) < 1e-18L, "A0=1");
    CHECK(packet.coefficient[1] > 0.008L && packet.coefficient[1] < 0.0095L,
          "A1 visible scale");
    CHECK(packet.coefficient_sum > 1.0L, "positive packet sum");
    fd_model_free(&model);
    return 0;
}

static int test_prefix_recurrence(void) {
    unsigned long long p0 = 4ULL;
    unsigned long long r0 = 57ULL;
    unsigned long long q0 = 9ULL;
    unsigned long long q1 = 513ULL;
    unsigned long long c0 = 1ULL;
    unsigned long long p1 = r0 * p0 + c0;
    CHECK(p1 == 229ULL, "P1=229");
    CHECK(p1 * q0 == p0 * q1 + c0 * q0, "P1/q1=p0/q0+c0/q1");
    return 0;
}

static int test_model_bounds(void) {
    fd_model model;
    fd_plot_packet packet;
    char error[256] = {0};
    fd_fraction out_of_range = {1U, 33U};
    fd_fraction endpoint = {32U, 32U};
    CHECK(!fd_model_build(&model, 16U, out_of_range, 0U, error, sizeof(error)),
          "reject a denominator beyond the finite-stage bound");
    CHECK(fd_model_build(&model, 16U, endpoint, FD_MAX_LEVEL, error, sizeof(error)), error);
    CHECK(model.s.numerator == 1U && model.s.denominator == 1U, "reduce s");
    CHECK(model.theta.numerator == 0U && model.theta.denominator == 1U, "theta(1)=0");
    CHECK(expect_decimal(&model.level[FD_MAX_LEVEL].power_ceiling, "1"), "q^0 = 1 at level 4");
    CHECK(!fd_plot_packet_build(&packet, &model, UINT32_MAX, 2U, error, sizeof(error)),
          "reject a level that would overflow when added to a tail");
    CHECK(!fd_plot_packet_build(&packet, &model, FD_MAX_LEVEL, 2U, error, sizeof(error)),
          "reject a tail extending past the last built level");
    CHECK(fd_plot_packet_build(&packet, &model, FD_MAX_LEVEL, 1U, error, sizeof(error)), error);
    CHECK(packet.coefficient_sum == 1.0L, "last-level singleton packet");
    fd_model_free(&model);
    return 0;
}

static int test_sampling(void) {
    fd_model model;
    fd_plot_packet packet;
    fd_fraction s = {0U, 1U};
    fd_big digit;
    uint64_t state = UINT64_C(441);
    char error[256] = {0};
    int i;
    CHECK(fd_model_build(&model, 2U, s, 2U, error, sizeof(error)), error);
    CHECK(fd_plot_packet_build(&packet, &model, 0U, 3U, error, sizeof(error)), error);
    fd_big_init(&digit);
    for (i = 0; i < 1000; ++i) {
        long double x = fd_model_sample_coordinate(&model, &packet, &state, &digit);
        CHECK(x >= 0.0L && x <= 1.0L, "sample in [0,1]");
    }
    fd_big_free(&digit);
    fd_model_free(&model);
    return 0;
}

int main(void) {
    CHECK(test_bigint() == 0, "bigint suite");
    CHECK(test_model_s0() == 0, "s=0 suite");
    CHECK(test_model_s_half() == 0, "s=1/2 suite");
    CHECK(test_prefix_recurrence() == 0, "prefix recurrence suite");
    CHECK(test_model_bounds() == 0, "model and packet bounds");
    CHECK(test_sampling() == 0, "sampling suite");
    puts("FRONTDOOR_2D_TEST_PASS");
    return 0;
}
