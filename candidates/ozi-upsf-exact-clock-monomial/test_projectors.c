#include "exact_projectors.h"
#include <stdio.h>
#include <stdlib.h>

#define N 1080u
#define PRIME 2161u
#define ROOT 529u

static int require(int condition, const char *message) {
    if (!condition) fprintf(stderr, "FAIL: %s\n", message);
    return condition;
}

int main(void) {
    uint32_t *coefficients = calloc(N, sizeof *coefficients);
    uint32_t *values = calloc(N, sizeof *values);
    uint32_t *roundtrip = calloc(N, sizeof *roundtrip);
    if (!coefficients || !values || !roundtrip) return EXIT_FAILURE;

    const uint32_t characters[] = {0u, 1u, 37u, 539u, 1079u};
    for (size_t index = 0u;
         index < sizeof characters / sizeof characters[0];
         ++index) {
        uint32_t character = characters[index];
        for (uint32_t exponent = 0u; exponent < N; ++exponent)
            if (!ozi_exact_projector_coefficient(
                    N, ROOT, PRIME, character, exponent,
                    &coefficients[exponent])) return EXIT_FAILURE;
        if (!ozi_exact_split_evaluate(
                coefficients, N, ROOT, PRIME, values)) return EXIT_FAILURE;
        for (uint32_t other = 0u; other < N; ++other)
            if (!require(
                    values[other] == (character == other ? 1u : 0u),
                    "projector delta evaluation")) return EXIT_FAILURE;
    }

    OziExactGramDescriptor descriptor = {N, 3u, 17u};
    if (!ozi_exact_gram_coefficients_residue(
            descriptor, PRIME, coefficients) ||
        !ozi_exact_split_evaluate(
            coefficients, N, ROOT, PRIME, values) ||
        !ozi_exact_split_reconstruct(
            values, N, ROOT, PRIME, roundtrip)) return EXIT_FAILURE;

    for (uint32_t exponent = 0u; exponent < N; ++exponent)
        if (!require(
                coefficients[exponent] == roundtrip[exponent],
                "split Fourier roundtrip")) return EXIT_FAILURE;

    uint32_t sum_constant = 0u;
    uint32_t sum_nonconstant = 0u;
    for (uint32_t character = 0u; character < N; ++character) {
        uint32_t constant_coefficient;
        uint32_t nonconstant_coefficient;
        if (!ozi_exact_projector_coefficient(
                N, ROOT, PRIME, character, 0u,
                &constant_coefficient) ||
            !ozi_exact_projector_coefficient(
                N, ROOT, PRIME, character, 1u,
                &nonconstant_coefficient)) return EXIT_FAILURE;
        sum_constant = (sum_constant + constant_coefficient) % PRIME;
        sum_nonconstant = (sum_nonconstant + nonconstant_coefficient) % PRIME;
    }

    if (!require(sum_constant == 1u, "projector completeness constant") ||
        !require(sum_nonconstant == 0u,
                 "projector completeness nonconstant")) return EXIT_FAILURE;

    free(coefficients);
    free(values);
    free(roundtrip);
    puts("PASS exact split projectors: delta, completeness, Fourier roundtrip");
    return EXIT_SUCCESS;
}
