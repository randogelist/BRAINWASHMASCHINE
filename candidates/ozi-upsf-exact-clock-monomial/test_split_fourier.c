#include "exact_split_fourier.h"
#include <stdio.h>
#include <stdlib.h>

#define N 1080u
#define PRIME 2161u
#define ROOT 529u

static int require(int condition, const char *message) {
    if (!condition) fprintf(stderr, "FAIL: %s\n", message);
    return condition;
}

static int check_full_rank_family(void) {
    const OziExactClock clocks[4] = {
        {N, 0u, 0u},
        {N, 1u, 0u},
        {N, 2u, 0u},
        {N, 3u, 0u}
    };
    OziExactSplitGramCertificate certificate;
    if (!require(ozi_exact_split_gram_certificate(
                     clocks, 4u, ROOT, PRIME, &certificate),
                 "construct split certificate")) return 0;
    return require(certificate.character_count == N,
                   "all characters visited") &&
           require(certificate.zero_determinant_count == 0u,
                   "no singular character block") &&
           require(certificate.first_zero_character == N,
                   "no first zero character") &&
           require(certificate.nonzero_determinant_product == 1u,
                   "published regular determinant residue") &&
           require(ozi_exact_split_gram_full_rank(&certificate),
                   "full regular rank");
}

static int check_dependent_family(void) {
    const OziExactClock clocks[2] = {
        {N, 1u, 0u},
        {N, 1u, 1u}
    };
    OziExactSplitGramCertificate certificate;
    if (!require(ozi_exact_split_gram_certificate(
                     clocks, 2u, ROOT, PRIME, &certificate),
                 "construct dependent certificate")) return 0;
    return require(certificate.zero_determinant_count > 0u,
                   "singular characters detected") &&
           require(certificate.first_zero_character == 0u,
                   "trivial character detects dependence") &&
           require(!ozi_exact_split_gram_full_rank(&certificate),
                   "dependent family rejected");
}

int main(void) {
    if (!require(ozi_exact_split_root_valid(N, ROOT, PRIME),
                 "exact split root") ||
        !check_full_rank_family() ||
        !check_dependent_family()) return EXIT_FAILURE;
    puts("PASS exact split Fourier: root, all characters, full rank, dependence");
    return EXIT_SUCCESS;
}
