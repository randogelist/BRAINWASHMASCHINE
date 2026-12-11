#include "exact_gram.h"
#include <stdio.h>
#include <stdlib.h>

#define N 1080u
#define PRIME 2161u
#define ROOT 529u

static int require(int condition, const char *message) {
    if (!condition) fprintf(stderr, "FAIL: %s\n", message);
    return condition;
}

static uint32_t direct_gram_residue(OziExactClock left, OziExactClock right) {
    uint32_t sum = 0u;
    for (uint32_t k = 0u; k < N; ++k) {
        OziExactMonomial a,b;
        if (!ozi_exact_clock_multiplier(left,k,&a) || !ozi_exact_clock_multiplier(right,k,&b))
            return 0u;
        a.root_exponent = a.root_exponent ? N - a.root_exponent : 0u;
        OziExactMonomial product;
        if (!ozi_exact_monomial_multiply(N,a,b,&product)) return 0u;
        sum = (sum + ozi_exact_monomial_residue(product,ROOT,PRIME)) % PRIME;
    }
    return sum;
}

static int check_descriptor_and_residue(void) {
    OziExactClock left={N,7u,119u},right={N,11u,1007u};
    OziExactGramDescriptor descriptor;
    if (!require(ozi_exact_gram_descriptor(left,right,&descriptor),"gram descriptor")) return 0;
    if (!require(descriptor.dissipative_sum==18u,"gram dissipative sum") ||
        !require(descriptor.phase_difference==(119u+N-1007u)%N,"gram phase difference")) return 0;
    uint32_t compact=ozi_exact_gram_residue(descriptor,ROOT,PRIME);
    uint32_t direct=direct_gram_residue(left,right);
    return require(compact==direct,"compact gram equals direct monomial sum");
}

static int check_translation_and_adjoint(void) {
    OziExactClock a={N,3u,41u},b={N,5u,700u};
    OziExactClock shifted_a=a,shifted_b=b;
    shifted_a.unitary_steps=(shifted_a.unitary_steps+333u)%N;
    shifted_b.unitary_steps=(shifted_b.unitary_steps+333u)%N;
    OziExactGramDescriptor ab,shifted,ba;
    if (!ozi_exact_gram_descriptor(a,b,&ab) ||
        !ozi_exact_gram_descriptor(shifted_a,shifted_b,&shifted) ||
        !ozi_exact_gram_descriptor(b,a,&ba)) return 0;
    if (!require(ab.dissipative_sum==shifted.dissipative_sum &&
                 ab.phase_difference==shifted.phase_difference,"unitary translation invariance")) return 0;
    uint32_t root_inverse=ozi_exact_mod_pow(ROOT,PRIME-2u,PRIME);
    uint32_t left=ozi_exact_gram_residue(ab,root_inverse,PRIME);
    uint32_t right=ozi_exact_gram_residue(ba,ROOT,PRIME);
    return require(left==right,"formal adjoint under inverse root");
}

static int check_fixed_limb_numerator(void) {
    OziExactClock a={8u,2u,1u},b={8u,1u,6u};
    OziExactGramDescriptor descriptor;
    size_t limbs;
    uint64_t denominator;
    if (!ozi_exact_gram_descriptor(a,b,&descriptor) ||
        !ozi_exact_gram_layout(descriptor,&limbs,&denominator)) return 0;
    size_t words=(size_t)descriptor.modulus_n*limbs;
    uint32_t *buffer=calloc(words,sizeof *buffer);
    if (!buffer) return 0;
    int ok=ozi_exact_gram_numerator(descriptor,buffer,words,NULL,NULL);
    uint32_t root8=ozi_exact_mod_pow(ROOT,N/8u,PRIME);
    uint32_t from_limbs=ozi_exact_gram_numerator_residue(
        buffer,descriptor.modulus_n,limbs,denominator,root8,PRIME);
    uint32_t compact=ozi_exact_gram_residue(descriptor,root8,PRIME);
    free(buffer);
    if (!require(ok,"fixed-limb numerator build") ||
        !require(from_limbs==compact,"fixed-limb numerator residue")) return 0;

    OziExactGramDescriptor full={N,64u,0u};
    if (!ozi_exact_gram_layout(full,&limbs,&denominator)) return 0;
    return require(limbs==1081u,"1080 sigma=64 fixed-limb count") &&
           require(denominator==34560u,"1080 sigma=64 common denominator");
}

static int check_modular_minor(void) {
    const OziExactClock clocks[4]={
        {N,0u,0u},{N,1u,0u},{N,1u,1u},{N,2u,3u}
    };
    uint32_t matrix[16],determinant;
    if (!ozi_exact_gram_matrix_residue(clocks,4u,ROOT,PRIME,matrix) ||
        !ozi_exact_mod_determinant(matrix,4u,PRIME,&determinant)) return 0;
    return require(determinant==1937u,"published modular Gram minor") &&
           require(determinant!=0u,"nonzero minor certificate");
}

static int check_zero_clock_norm(void) {
    OziExactClock zero={N,0u,0u};
    OziExactGramDescriptor descriptor;
    if (!ozi_exact_gram_descriptor(zero,zero,&descriptor)) return 0;
    return require(ozi_exact_gram_residue(descriptor,ROOT,PRIME)==N%PRIME,
                   "zero-clock norm N");
}

int main(void) {
    if (!check_descriptor_and_residue() || !check_translation_and_adjoint() ||
        !check_fixed_limb_numerator() || !check_modular_minor() ||
        !check_zero_clock_norm()) return EXIT_FAILURE;
    puts("PASS exact clock Gram: descriptor, adjoint, fixed limbs, residue, nonzero minor");
    return EXIT_SUCCESS;
}
