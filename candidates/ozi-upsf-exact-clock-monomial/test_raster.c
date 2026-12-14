#include "reference_kernel.h"
#include <stdio.h>
#include <stdlib.h>

#define N 1080u

static int require(int condition, const char *message) {
    if (!condition) fprintf(stderr, "FAIL: %s\n", message);
    return condition;
}

int main(void) {
    OziExactClock clock = {N, 37u, 91u};
    OziExactMonomial positive;
    OziExactMonomial negative;

    if (!ozi_exact_clock_multiplier(clock, 17u, &positive) ||
        !ozi_exact_clock_multiplier(clock, N - 17u, &negative))
        return EXIT_FAILURE;

    if (!require(
            positive.denominator_power_two ==
            negative.denominator_power_two,
            "reflection attenuation") ||
        !require(
            positive.root_exponent == negative.root_exponent,
            "reflection phase magnitude")) return EXIT_FAILURE;

    OziExactClock zero = {N, 0u, 0u};
    for (uint32_t frequency = 0u; frequency < N; ++frequency) {
        OziExactMonomial term;
        if (!ozi_exact_clock_multiplier(zero, frequency, &term))
            return EXIT_FAILURE;
        if (!require(
                term.denominator_power_two == 0u &&
                term.root_exponent == 0u,
                "zero-time descriptor")) return EXIT_FAILURE;
    }

    puts("PASS exact descriptor raster: reflection and zero-time descriptors");
    return EXIT_SUCCESS;
}
