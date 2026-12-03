#include <stdio.h>
#include "qft_seed.h"

int main(void) {
    uint64_t state=0;
    const uint64_t words[]={UINT64_C(0xe220a8397b1dcdaf),UINT64_C(0x6e789e6aa1b965f4),
                            UINT64_C(0x06c45d188009454f)};
    for (unsigned i=0;i<sizeof words/sizeof words[0];++i) {
        if (qft_seed_next(&state)!=words[i]) return 1;
    }
    const uint64_t seeds[]={0,1,UINT64_C(1)<<63,UINT64_MAX};
    for (unsigned i=0;i<sizeof seeds/sizeof seeds[0];++i) {
        uint64_t a=seeds[i],b=a,c=a;
        for (unsigned j=0;j<64;++j) {
            uint64_t word=qft_seed_next(&c);
            double u=qft_seed_unit(&a),signed_u=qft_seed_signed(&b);
            if (!(u>=0. && u<1. && u*0x1p53==(double)(word>>11) && signed_u==2.*u-1.)) return 1;
        }
    }
    puts("PASS SplitMix64 seed vectors and exact binary64 coefficient grids.");
    return 0;
}
