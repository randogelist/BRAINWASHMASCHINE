#include "mixed_prime_shell_gram.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition, message) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "FAIL %s\n", message); \
            return EXIT_FAILURE; \
        } \
    } while (0)

int main(void) {
    static const uint32_t samples[OZI_MPS_ROW_COUNT] = {2u, 3u, 5u};
    static const uint64_t expected_numerators[OZI_MPS_ROW_COUNT] = {2u, 51u, 2770u};
    static const uint64_t expected_denominators[OZI_MPS_ROW_COUNT] = {7u, 91u, 2821u};
    static const uint64_t expected_residues[OZI_MPS_ROW_COUNT] = {806u, 1581u, 2770u};
    const uint64_t field_prime = 16927u;
    const uint64_t root = 64u;
    OziApgFraction phases[OZI_MPS_ROW_COUNT];
    uint64_t phase_residues[OZI_MPS_ROW_COUNT];
    uint64_t phase_modulus = 0u;
    uint64_t analysis[OZI_MPS_ROW_COUNT * OZI_MPS_COLUMN_COUNT];
    uint64_t gram[OZI_MPS_COLUMN_COUNT * OZI_MPS_COLUMN_COUNT];
    uint64_t ozi_matrix[OZI_MPS_OZI_COLUMNS * OZI_MPS_OZI_COLUMNS];
    uint64_t ozi_gram[OZI_MPS_OZI_COLUMNS * OZI_MPS_OZI_COLUMNS];
    uint64_t shell_gram[OZI_MPS_SHELL_COLUMNS * OZI_MPS_SHELL_COLUMNS];
    uint64_t determinant = 0u;
    size_t rank = 0u;
    int64_t shell_dots[4];

    for (size_t i = 0u; i < OZI_MPS_ROW_COUNT; ++i) {
        CHECK(ozi_apg_phase(1u, samples[i], &phases[i]), "Euler phase compilation");
        CHECK(phases[i].numerator == expected_numerators[i], "Euler phase numerator");
        CHECK(phases[i].denominator == expected_denominators[i], "Euler phase denominator");
    }
    CHECK(ozi_apg_common_residues(phases, OZI_MPS_ROW_COUNT,
                                  &phase_modulus, phase_residues),
          "common phase residues");
    CHECK(phase_modulus == 2821u, "phase modulus 2821");
    for (size_t i = 0u; i < OZI_MPS_ROW_COUNT; ++i)
        CHECK(phase_residues[i] == expected_residues[i], "phase residue");

    CHECK(ozi_apg_is_prime_u32((uint32_t)field_prime), "split field prime");
    CHECK(ozi_apg_root_exact_order(root, phase_modulus, field_prime),
          "root exact order");
    CHECK(ozi_mps_build_analysis_mod(phase_residues, phase_modulus, root,
                                     field_prime, analysis),
          "mixed analysis construction");

    for (size_t row = 0u; row < OZI_MPS_ROW_COUNT; ++row)
        for (size_t column = 0u; column < OZI_MPS_OZI_COLUMNS; ++column)
            ozi_matrix[row * OZI_MPS_OZI_COLUMNS + column] =
                analysis[row * OZI_MPS_COLUMN_COUNT + column];

    CHECK(ozi_apg_mod_determinant(ozi_matrix, OZI_MPS_OZI_COLUMNS,
                                  field_prime, &determinant),
          "OZI determinant computation");
    CHECK(determinant == 15979u, "published OZI determinant");

    CHECK(ozi_mps_rank_mod(analysis, OZI_MPS_ROW_COUNT, OZI_MPS_COLUMN_COUNT,
                           field_prime, &rank),
          "mixed analysis rank");
    CHECK(rank == 3u, "mixed analysis rank three");
    CHECK(ozi_mps_sample_rank_obstruction(OZI_MPS_ROW_COUNT,
                                          OZI_MPS_COLUMN_COUNT),
          "sample rank obstruction");
    CHECK(!ozi_mps_sample_rank_obstruction(5u, 5u),
          "square rank budget accepted");

    CHECK(ozi_mps_build_gram_mod(phase_residues, phase_modulus, root,
                                 field_prime, analysis, gram),
          "mixed Gram construction");
    CHECK(ozi_mps_rank_mod(gram, OZI_MPS_COLUMN_COUNT, OZI_MPS_COLUMN_COUNT,
                           field_prime, &rank),
          "mixed Gram rank");
    CHECK(rank == 3u, "mixed Gram rank three");
    CHECK(ozi_apg_mod_determinant(gram, OZI_MPS_COLUMN_COUNT,
                                  field_prime, &determinant),
          "mixed Gram determinant computation");
    CHECK(determinant == 0u, "mixed Gram determinant zero");

    for (size_t row = 0u; row < OZI_MPS_OZI_COLUMNS; ++row)
        for (size_t column = 0u; column < OZI_MPS_OZI_COLUMNS; ++column)
            ozi_gram[row * OZI_MPS_OZI_COLUMNS + column] =
                gram[row * OZI_MPS_COLUMN_COUNT + column];
    CHECK(ozi_apg_mod_determinant(ozi_gram, OZI_MPS_OZI_COLUMNS,
                                  field_prime, &determinant),
          "OZI Gram determinant computation");
    CHECK(determinant == 15312u, "published OZI Gram determinant");

    ozi_mps_shell_scaled_dot_matrix(shell_dots);
    CHECK(shell_dots[0] == 24 && shell_dots[1] == -10 &&
          shell_dots[2] == -10 && shell_dots[3] == 18,
          "integer shell dot matrix");

    CHECK(gram[3u * OZI_MPS_COLUMN_COUNT + 3u] ==
              ozi_mps_signed_fraction_mod(1, 2u, field_prime),
          "shell q3 norm");
    CHECK(gram[3u * OZI_MPS_COLUMN_COUNT + 4u] ==
              ozi_mps_signed_fraction_mod(-5, 24u, field_prime),
          "shell cross term");
    CHECK(gram[4u * OZI_MPS_COLUMN_COUNT + 3u] ==
              ozi_mps_signed_fraction_mod(-5, 24u, field_prime),
          "shell reverse cross term");
    CHECK(gram[4u * OZI_MPS_COLUMN_COUNT + 4u] ==
              ozi_mps_signed_fraction_mod(3, 8u, field_prime),
          "shell q5 norm");

    shell_gram[0] = gram[3u * OZI_MPS_COLUMN_COUNT + 3u];
    shell_gram[1] = gram[3u * OZI_MPS_COLUMN_COUNT + 4u];
    shell_gram[2] = gram[4u * OZI_MPS_COLUMN_COUNT + 3u];
    shell_gram[3] = gram[4u * OZI_MPS_COLUMN_COUNT + 4u];
    CHECK(ozi_apg_mod_determinant(shell_gram, OZI_MPS_SHELL_COLUMNS,
                                  field_prime, &determinant),
          "shell determinant computation");
    CHECK(determinant == ozi_mps_signed_fraction_mod(83, 576u, field_prime),
          "shell determinant 83/576");
    CHECK(determinant != 0u, "shell columns independent");

    CHECK(gram[0u * OZI_MPS_COLUMN_COUNT + 3u] == 0u,
          "constant/q3 shell cross zero");
    CHECK(gram[0u * OZI_MPS_COLUMN_COUNT + 4u] ==
              ozi_mps_signed_fraction_mod(-1, 6u, field_prime),
          "constant/q5 shell cross -1/6");

    {
        int32_t unsupported = 0;
        CHECK(!ozi_mps_shell_scaled_value(7u, 2u, &unsupported),
              "unsupported shell safe stop");
    }

    puts("PASS mixed prime shell Gram: exact shell block, cross terms, rank obstruction");
    return EXIT_SUCCESS;
}
