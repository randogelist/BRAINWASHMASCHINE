#include "actual_prime_gram.h"
#include <stdio.h>
#include <stdlib.h>

#define PHASE_COUNT 3u
#define HARMONIC_COUNT 3u
#define PRIME_FIELD 16927u
#define ROOT 64u

static int require(int condition, const char *message) {
    if (!condition) fprintf(stderr, "FAIL: %s\n", message);
    return condition;
}

static int check_phases(OziApgFraction phases[PHASE_COUNT],
                        uint64_t residues[PHASE_COUNT], uint64_t *denominator) {
    const uint32_t primes[PHASE_COUNT] = {2u,3u,5u};
    const uint64_t expected_num[PHASE_COUNT] = {2u,51u,2770u};
    const uint64_t expected_den[PHASE_COUNT] = {7u,91u,2821u};
    const uint64_t expected_res[PHASE_COUNT] = {806u,1581u,2770u};
    for (size_t i=0u;i<PHASE_COUNT;++i) {
        if (!require(ozi_apg_phase(1u, primes[i], phases+i), "phase compute")) return 0;
        if (!require(phases[i].numerator == expected_num[i], "phase numerator") ||
            !require(phases[i].denominator == expected_den[i], "phase denominator")) return 0;
    }
    if (!require(ozi_apg_common_residues(phases,PHASE_COUNT,denominator,residues),
                 "common residues")) return 0;
    if (!require(*denominator == 2821u, "common denominator")) return 0;
    for (size_t i=0u;i<PHASE_COUNT;++i)
        if (!require(residues[i] == expected_res[i], "common residue")) return 0;
    return 1;
}

static int check_sparse(const uint64_t residues[PHASE_COUNT], uint64_t denominator) {
    OziApgSparseEntry zero, plus, minus, star;
    if (!ozi_apg_sparse_entry(denominator,residues,PHASE_COUNT,0,&zero) ||
        !ozi_apg_sparse_entry(denominator,residues,PHASE_COUNT,1,&plus) ||
        !ozi_apg_sparse_entry(denominator,residues,PHASE_COUNT,-1,&minus) ||
        !ozi_apg_sparse_star(&plus,&star)) return 0;
    if (!require(zero.term_count==1u && zero.terms[0].residue==0u &&
                 zero.terms[0].coefficient==1u && zero.coefficient_denominator==1u,
                 "diagonal identity")) return 0;
    if (!require(plus.term_count==3u && plus.coefficient_denominator==3u,
                 "positive sparse form")) return 0;
    if (!require(ozi_apg_sparse_equal(&minus,&star),"sparse involution")) return 0;
    return 1;
}

static int check_modular(const uint64_t residues[PHASE_COUNT], uint64_t denominator) {
    const int32_t harmonics[HARMONIC_COUNT] = {0,1,2};
    uint64_t b[PHASE_COUNT*HARMONIC_COUNT];
    uint64_t g[HARMONIC_COUNT*HARMONIC_COUNT];
    uint64_t det_b, det_g;
    if (!require(ozi_apg_is_prime_u32(PRIME_FIELD),"field prime") ||
        !require(ozi_apg_root_exact_order(ROOT,denominator,PRIME_FIELD),"root exact order"))
        return 0;
    if (!ozi_apg_analysis_matrix_mod(residues,PHASE_COUNT,denominator,harmonics,
                                     HARMONIC_COUNT,ROOT,PRIME_FIELD,b) ||
        !ozi_apg_matrix_mod(residues,PHASE_COUNT,denominator,harmonics,
                           HARMONIC_COUNT,ROOT,PRIME_FIELD,g) ||
        !ozi_apg_mod_determinant(b,HARMONIC_COUNT,PRIME_FIELD,&det_b) ||
        !ozi_apg_mod_determinant(g,HARMONIC_COUNT,PRIME_FIELD,&det_g)) return 0;
    if (!require(det_b==15979u,"analysis determinant")) return 0;
    if (!require(det_g==15312u,"Gram determinant")) return 0;
    for (size_t i=0u;i<HARMONIC_COUNT;++i)
        if (!require(g[i*HARMONIC_COUNT+i]==1u,"Gram diagonal")) return 0;
    return 1;
}

static int check_failure_boundary(void) {
    OziApgFraction phase;
    return require(!ozi_apg_phase(4u,43u,&phase),"overflow safe stop");
}

int main(void) {
    OziApgFraction phases[PHASE_COUNT];
    uint64_t residues[PHASE_COUNT], denominator;
    if (!check_phases(phases,residues,&denominator) ||
        !check_sparse(residues,denominator) ||
        !check_modular(residues,denominator) ||
        !check_failure_boundary()) return EXIT_FAILURE;
    puts("PASS actual prime Gram: Euler phases, sparse Q[C_D], modular B and G, safe stop");
    return EXIT_SUCCESS;
}
