/* gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -fno-fast-math
       -ffp-contract=off logic/test_zg_phase.c -o build/test_deep_phase.exe */
#include "zg_phase.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CHECK(test) do { if (!(test)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #test); \
    exit(EXIT_FAILURE); \
} } while (0)

/* Separately sum positive powers through M=8192=2^13. Euler-Maclaurin
   gives the remaining tail as
     M^(1-s)/(s-1) - M^-s/2 + s M^(-s-1)/12 + R,
   |R| <= 2 s(s+1)(s+2) M^(-s-3)/720 < 1024 M^(-s-3).
   This bounds the omitted B4 term and the B4 remainder separately.
   Floors lose <8194 units combined. For the B2 term an exponent
   13(s+1)>384 is >=390, making even s/12 times it <1 unit. */
static zgp_fraction independent_tail(unsigned j, unsigned *radius)
{
    unsigned s = 2*j+1;
    zgp_fraction a = {{0}};
    for (unsigned n = 2; n <= 8192; ++n) {
        zgp_fraction t = {{0}};
        zgp_div(&t, 1, n);
        for (unsigned k = 1; k < s; ++k) zgp_div(&t, 0, n);
        CHECK(!zgp_add(&a, &t));
    }
    if (13*(s-1) <= ZGP_BITS) {
        zgp_fraction t = zgp_unit(ZGP_BITS - 13*(s-1));
        zgp_div(&t, 0, s-1);
        CHECK(!zgp_add(&a, &t));
    }
    if (13*s+1 <= ZGP_BITS) {
        zgp_fraction t = zgp_unit(ZGP_BITS - 13*s-1);
        CHECK(!zgp_sub(&a, &t));
    }
    if (13*(s+1) <= ZGP_BITS) {
        zgp_fraction t = zgp_unit(ZGP_BITS - 13*(s+1));
        zgp_fraction scaled = {{0}};
        for (unsigned k = 0; k < s; ++k) CHECK(!zgp_add(&scaled, &t));
        zgp_div(&scaled, 0, 12);
        CHECK(!zgp_add(&a, &scaled));
    }
    int rem_bit = ZGP_BITS + 10 - 13*((int)s+3);
    *radius = (unsigned)(rem_bit > 14 ? rem_bit : 14) + 1;
    return a;
}

/* BRAINWASHMASCHINE-render-route/phase_check.txt: 96-bit lower
   numerators, with upper numerators larger by 1024 units. */
static void route_case(unsigned n, const uint16_t high[6], const double *turns)
{
    zgp_fraction lo = {{0}};
    for (unsigned i = 0; i < 6; ++i) lo.w[ZGP_WORDS-1-i] = high[i];
    zgp_fraction hi = lo, width = zgp_unit(ZGP_BITS-96+10);
    CHECK(!zgp_add(&hi, &width));
    CHECK(zgp_round(&lo) == turns[512+n] && zgp_round(&hi) == turns[512+n]);
    printf("j=9 n=%u: %.17g turns, route interval PASS\n", n, turns[512+n]);
}

int main(void)
{
    static double turns[131072], defects[32];
    double old_turns[1024], old_defects[18];
    CHECK(!zg_phase_prepare(NULL, old_defects));
    CHECK(!zg_phase_prepare(old_turns, NULL));
    CHECK(zg_phase_prepare(old_turns, old_defects));
    CHECK(!zg_phase_prepare16(NULL, defects));
    CHECK(!zg_phase_prepare16(turns, NULL));
    clock_t start = clock();
    CHECK(zg_phase_prepare16(turns, defects));
    printf("Depth 16 phase preparation %.3f ms\n",
           1000.0*(double)(clock()-start)/(double)CLOCKS_PER_SEC);
    CHECK(!memcmp(old_turns, turns, sizeof old_turns));
    CHECK(!memcmp(old_defects, defects, sizeof old_defects));
    CHECK(!turns[0] && !turns[1] && !defects[0]);
    unsigned count = 0;
    for (unsigned j = 1; j <= 31; ++j) {
        unsigned radius;
        zgp_fraction values[17] = {0};
        values[0] = independent_tail(j, &radius);
        double check;
        CHECK(zgp_checked(values[0], radius, &check));
        CHECK(check == defects[j] && defects[j] > 0.0);
        CHECK(j == 1 || defects[j] < defects[j-1]);
        if (j > 16) continue;

        /* values[k] = n^k delta_j mod 1. Shift n to n+1 using Pascal
           additions only. Overflow is the discarded integral part. */
        unsigned base = 1u << j;
        for (unsigned n = 0; n < base; ++n) {
            double t = turns[base+n];
            if (n == 0) CHECK(t == 0.0 && copysign(1.0, t) == 1.0);
            else {
                CHECK(zgp_checked(values[j], radius+j*j, &check));
                CHECK(check == t && t > 0.0 && t < 1.0);
            }
            ++count;
            for (unsigned pass = 0; pass < j; ++pass)
                for (unsigned k = j; k > pass; --k)
                    (void)zgp_add(&values[k], &values[k-1]);
        }
    }
    CHECK(count == 131070);
    printf("j=16 n=65535: %.17g turns. delta_31 = %.17g\n", turns[131071], defects[31]);
    const uint16_t prime[6] = {0x69be,0x367f,0xd29e,0xe335,0x875c,0xf516};
    const uint16_t largest[6] = {0x7a46,0x3c75,0xdddd,0x3e84,0x9ed5,0x21b3};
    route_case(23, prime, turns);
    route_case(511, largest, turns);
    /* Exact halfway cases at 1/2, plus an unseen sticky bit. */
    zgp_fraction mid = zgp_unit(ZGP_BITS-1), half_ulp = zgp_unit(ZGP_BITS-54);
    zgp_fraction sticky = zgp_unit(0);
    CHECK(!zgp_add(&mid, &half_ulp));
    CHECK(zgp_round(&mid) == 0.5);
    CHECK(!zgp_add(&mid, &sticky));
    CHECK(zgp_round(&mid) == 0x1.0000000000001p-1);
    CHECK(!zgp_sub(&mid, &sticky));
    CHECK(!zgp_add(&mid, &half_ulp) && !zgp_add(&mid, &half_ulp));
    CHECK(zgp_round(&mid) == 0x1.0000000000002p-1);
    CHECK(!zgp_checked(mid, 14, &turns[0]));
    printf("PASS 31 positive defects, %u turns, independent Euler-Maclaurin "
           "and Pascal shifts, nearest-even boundaries\n", count);
    return EXIT_SUCCESS;
}
