#include "reference_kernel.h"
#include <stdio.h>
#include <stdlib.h>

#define N 1080u
#define PRIME 2161u
#define ROOT 529u

static int require(int condition, const char *message) {
    if (!condition) fprintf(stderr, "FAIL: %s\n", message);
    return condition;
}

static int check_root_order(void) {
    return require(ozi_exact_mod_pow(ROOT, N, PRIME) == 1u, "root^1080") &&
           require(ozi_exact_mod_pow(ROOT, N / 2u, PRIME) != 1u, "root order factor 2") &&
           require(ozi_exact_mod_pow(ROOT, N / 3u, PRIME) != 1u, "root order factor 3") &&
           require(ozi_exact_mod_pow(ROOT, N / 5u, PRIME) != 1u, "root order factor 5");
}

static int check_semigroup(void) {
    OziExactClock a = {N, 7u, 119u};
    OziExactClock b = {N, 11u, 1007u};
    OziExactClock c;
    if (!require(ozi_exact_clock_compose(a, b, &c), "clock compose")) return 0;
    for (uint32_t k = 0; k < N; ++k) {
        OziExactMonomial ma, mb, mc, product;
        if (!ozi_exact_clock_multiplier(a, k, &ma) ||
            !ozi_exact_clock_multiplier(b, k, &mb) ||
            !ozi_exact_clock_multiplier(c, k, &mc) ||
            !ozi_exact_monomial_multiply(N, ma, mb, &product)) return 0;
        if (!require(product.denominator_power_two == mc.denominator_power_two,
                     "semigroup dyadic exponent") ||
            !require(product.root_exponent == mc.root_exponent,
                     "semigroup root exponent")) return 0;
        uint32_t left = ozi_exact_monomial_residue(product, ROOT, PRIME);
        uint32_t right = ozi_exact_monomial_residue(mc, ROOT, PRIME);
        if (!require(left == right, "semigroup residue")) return 0;
    }
    return 1;
}

static void fill_state(OziExactClock clock, uint32_t output[N]) {
    uint32_t multipliers[N];
    for (uint32_t k = 0; k < N; ++k) {
        OziExactMonomial term = {0u, 0u};
        if (!ozi_exact_clock_multiplier(clock, k, &term)) {
            multipliers[k] = 0u;
            continue;
        }
        multipliers[k] = ozi_exact_monomial_residue(term, ROOT, PRIME);
    }
    for (uint32_t x = 0; x < N; ++x) {
        uint32_t root_x = ozi_exact_mod_pow(ROOT, x, PRIME);
        uint32_t phase = 1u;
        uint32_t sum = 0u;
        for (uint32_t k = 0; k < N; ++k) {
            sum = (sum + ozi_exact_mod_mul(multipliers[k], phase, PRIME)) % PRIME;
            phase = ozi_exact_mod_mul(phase, root_x, PRIME);
        }
        output[x] = sum;
    }
}

static int check_delta_and_mass(void) {
    uint32_t state[N];
    OziExactClock zero = {N, 0u, 0u};
    fill_state(zero, state);
    for (uint32_t x = 0; x < N; ++x) {
        uint32_t expected = x ? 0u : (N % PRIME);
        if (!require(state[x] == expected, "finite-field delta launch")) return 0;
    }

    OziExactClock clock = {N, 9u, 0u};
    fill_state(clock, state);
    uint32_t sum = 0u;
    for (uint32_t x = 0; x < N; ++x) {
        sum = (sum + state[x]) % PRIME;
        uint32_t mirror = x ? N - x : 0u;
        if (!require(state[x] == state[mirror], "real-time reflection")) return 0;
    }
    return require(sum == (N % PRIME), "mass equals N in unnormalised inverse DFT");
}

static int check_vacuum(void) {
    OziExactClock clock = {N, 123456u, 777u};
    OziExactMonomial term;
    if (!ozi_exact_clock_multiplier(clock, 0u, &term)) return 0;
    return require(term.denominator_power_two == 0u && term.root_exponent == 0u,
                   "vacuum mode invariant");
}

int main(void) {
    if (!check_root_order() || !check_semigroup() ||
        !check_delta_and_mass() || !check_vacuum()) return EXIT_FAILURE;
    puts("PASS exact clock monomial: root, semigroup, delta, mass, reflection, vacuum");
    return EXIT_SUCCESS;
}
