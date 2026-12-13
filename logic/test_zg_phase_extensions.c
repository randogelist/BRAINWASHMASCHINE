/* gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -fno-fast-math
       -ffp-contract=off logic/test_zg_phase_extensions.c -o build/test_deep_phase_extensions.exe */
#include "zg_phase_extensions.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CHECK(test) do { if (!(test)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #test); \
    exit(EXIT_FAILURE); \
} } while (0)

/* Independent oracle: sum positive inverse powers through M=8192.
   Euler-Maclaurin beyond M gives M^(1-s)/(s-1) - M^-s/2 +
   s M^(-s-1)/12 + R. The B4 term and the B4 integral remainder
   together cost <= 2 s(s+1)(s+2) M^(-s-3)/720 < 128 M^(-s-3).
   All floors cost <8194 fixed-point units. */
static void direct_sums(unsigned s, zgp_fraction *d, zgp_fraction *r, unsigned *radius)
{
    zgp_fraction sum = {{0}};
    if (13*(s-1) <= ZGP_BITS) {
        sum = zgp_unit(ZGP_BITS - 13*(s-1));
        zgp_div(&sum, 0, s-1);
    }
    if (13*s+1 <= ZGP_BITS) {
        zgp_fraction t = zgp_unit(ZGP_BITS - 13*s-1);
        CHECK(!zgp_sub(&sum, &t));
    }
    /* The next possible 13(s+1)>384 is 390. The whole term then
       rounds down to zero, even including the s/12 factor. */
    if (13*(s+1) <= ZGP_BITS) {
        zgp_fraction t = zgp_unit(ZGP_BITS - 13*(s+1)), scaled = {{0}};
        for (unsigned k = 0; k < s; ++k) CHECK(!zgp_add(&scaled, &t));
        zgp_div(&scaled, 0, 12);
        CHECK(!zgp_add(&sum, &scaled));
    }
    for (unsigned n = 8192; n >= 2; --n) {
        zgp_fraction t = {{0}};
        zgp_div(&t, 1, n);
        for (unsigned k = 1; k < s; ++k) zgp_div(&t, 0, n);
        CHECK(!zgp_add(&sum, &t));
        if (n == 4) *r = sum;
    }
    *d = sum;
    int rem = ZGP_BITS + 7 - 13*((int)s+3);
    *radius = (unsigned)(rem > 14 ? rem : 14) + 1;
}

/* Independently evaluate each integer product using only shift-and-add.
   Each factor costs at most its bit length, even when the full power
   (e.g. 53^16) exceeds 64 bits. */
static double scaled_turn(zgp_fraction x, unsigned radius, unsigned base, unsigned exponent)
{
    for (unsigned k = 0; k < exponent; ++k) {
        zgp_fraction y = {{0}};
        for (unsigned q = base; q; q >>= 1) {
            if (q & 1u) (void)zgp_add(&y, &x);
            (void)zgp_add(&x, &x);
            ++radius;
        }
        x = y;
    }
    double turn;
    CHECK(radius < ZGP_BITS && zgp_checked(x, radius, &turn));
    return turn;
}

static unsigned next_prime(unsigned p)
{
    for (;;) {
        ++p;
        unsigned d = 2;
        while (d*d <= p && p % d) ++d;
        if (d*d > p) return p;
    }
}

int main(void)
{
    double prime[16], resonance[16], old_prime[9], old_resonance[9];
    CHECK(!zg_prepare_extensions(NULL, resonance));
    CHECK(!zg_prepare_extensions(prime, NULL));
    CHECK(!zg_prepare_extensions(prime, prime));
    CHECK(!zgx_turns(0, prime, resonance));
    CHECK(!zgx_turns(17, prime, resonance));
    CHECK(zg_prepare_extensions(old_prime, old_resonance));
    CHECK(!zg_prepare_extensions16(NULL, resonance));
    CHECK(!zg_prepare_extensions16(prime, NULL));
    CHECK(!zg_prepare_extensions16(prime, prime));
    clock_t start = clock();
    CHECK(zg_prepare_extensions16(prime, resonance));
    printf("Depth 16 extension preparation %.3f ms\n",
           1000.0*(double)(clock()-start)/(double)CLOCKS_PER_SEC);
    CHECK(!memcmp(prime, old_prime, sizeof old_prime));
    CHECK(!memcmp(resonance, old_resonance, sizeof old_resonance));
    const long double pi = 0x1.921fb54442d18469898cc51701b8p+1L;
    unsigned p = 1;
    long double worst = 0.0L;
    double previous = 1.5;
    for (unsigned j = 1; j <= 16; ++j) {
        double a, b;
        CHECK(zgx_turns(j, &a, &b));
        unsigned s = 2*j+1, radius;
        zgp_fraction d, r;
        direct_sums(s, &d, &r, &radius);
        p = next_prime(p);
        CHECK(a == scaled_turn(d, radius, p, j));
        CHECK(b == scaled_turn(r, radius, 3, s));
        /* First level crosses one turn: terms n=4..13 alone suffice.
           Thereafter the integral bound 3/(s-1) is <1. */
        double remainder = b + (j == 1 ? 1.0 : 0.0);
        CHECK(remainder > 0.0 && remainder < previous && remainder <= 3.0/(s-1));
        previous = remainder;
        long double e1 = fabsl(prime[j-1] - (pi/7 + (pi/5)*sinl(2*pi*a)));
        long double e2 = fabsl(resonance[j-1] - (pi/7 + (pi/5)*sinl(2*pi*b)));
        worst = fmaxl(worst, fmaxl(e1, e2));
        CHECK(e1 < 8*DBL_EPSILON && e2 < 8*DBL_EPSILON);
        printf("j=%u p=%u prime=%.17g resonance=%.17g turns\n", j, p, a, b);
        if (j == 9) {
            /* Exact lower and upper 96-bit bounds from phase_check.txt. */
            zgp_fraction lo = {{0}};
            const uint16_t high[6]={0x69be,0x367f,0xd29e,0xe335,0x875c,0xf516};
            for (unsigned i=0;i<6;++i) lo.w[ZGP_WORDS-1-i]=high[i];
            zgp_fraction hi = lo, width = zgp_unit(ZGP_BITS-96+10);
            CHECK(!zgp_add(&hi, &width));
            CHECK(p == 23 && a == zgp_round(&lo) && a == zgp_round(&hi));
        }
    }
    printf("PASS 16 prime and 16 positive-tail m=3 turns, 23^9 route fixture, "
           "max angle difference %.3g rad\n", (double)worst);
    return EXIT_SUCCESS;
}
