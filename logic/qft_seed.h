#ifndef QFT_SEED_H
#define QFT_SEED_H

#include <stdint.h>

/* SplitMix64 as implemented by Sebastiano Vigna (prng.di.unimi.it).
   Keep all 64 seed bits until each
   coefficient is drawn. The upper 53 bits give a uniform binary64 grid. */
static inline uint64_t qft_seed_next(uint64_t *state) {
    uint64_t z=(*state+=UINT64_C(0x9e3779b97f4a7c15));
    z=(z^(z>>30))*UINT64_C(0xbf58476d1ce4e5b9);
    z=(z^(z>>27))*UINT64_C(0x94d049bb133111eb);
    return z^(z>>31);
}

static inline double qft_seed_unit(uint64_t *state) {
    return (double)(qft_seed_next(state)>>11)*0x1p-53;
}

static inline double qft_seed_signed(uint64_t *state) {
    return 2.*qft_seed_unit(state)-1.;
}

#endif
