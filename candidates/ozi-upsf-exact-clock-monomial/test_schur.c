#include "exact_schur.h"
#include <stdio.h>
#include <stdlib.h>

#define N 1080u
#define PRIME 2161u
#define ROOT 529u

static int require(int condition, const char *message) {
    if (!condition) fprintf(stderr, "FAIL: %s\n", message);
    return condition;
}

static int check_full_family(void) {
    OziExactClock clocks[4] = {
        {N, 0u, 0u},
        {N, 1u, 0u},
        {N, 2u, 0u},
        {N, 3u, 0u}
    };
    uint32_t matrix[16];
    uint32_t schur[9];
    uint32_t determinant = 0u;
    uint32_t pivot_determinant = 0u;
    uint32_t schur_determinant = 0u;
    uint32_t character_root = ozi_exact_mod_pow(ROOT, 17u, PRIME);

    if (!ozi_exact_gram_matrix_residue(
            clocks, 4u, character_root, PRIME, matrix) ||
        !ozi_exact_mod_determinant(
            matrix, 4u, PRIME, &determinant) ||
        !ozi_exact_mod_schur_complement(
            matrix, 4u, 1u, PRIME, schur, &pivot_determinant) ||
        !ozi_exact_mod_determinant(
            schur, 3u, PRIME, &schur_determinant)) return 0;

    return require(
               determinant == ozi_exact_mod_mul(
                   pivot_determinant, schur_determinant, PRIME),
               "Schur determinant factorization") &&
           require(determinant != 0u, "full family nonsingular");
}

static int check_dependent_family(void) {
    OziExactClock clocks[2] = {
        {N, 0u, 0u},
        {N, 0u, 0u}
    };
    uint32_t matrix[4];
    uint32_t schur[1];
    uint32_t determinant = 1u;
    uint32_t pivot_determinant = 0u;

    if (!ozi_exact_gram_matrix_residue(
            clocks, 2u, 1u, PRIME, matrix) ||
        !ozi_exact_mod_determinant(
            matrix, 2u, PRIME, &determinant) ||
        !ozi_exact_mod_schur_complement(
            matrix, 2u, 1u, PRIME, schur, &pivot_determinant)) return 0;

    return require(determinant == 0u, "dependent determinant zero") &&
           require(schur[0] == 0u, "dependent Schur complement zero");
}

int main(void) {
    if (!check_full_family() || !check_dependent_family())
        return EXIT_FAILURE;
    puts("PASS exact Schur: determinant factorization, inverse pivot, dependence");
    return EXIT_SUCCESS;
}
