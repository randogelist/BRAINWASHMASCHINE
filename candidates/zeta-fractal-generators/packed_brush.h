/* zeta-packed-pair-v1: one record for each distinct aligned RGB565 pair.
 * Absolute values from the staged canonical field; pair index in high
 * 32 bits, words 2j and 2j+1 in low/high 16 bits of the low 32 bits.
 * No host endian-dependent struct layout or unchecked device XOR.
 */
#ifndef ZETA_PACKED_BRUSH_H
#define ZETA_PACKED_BRUSH_H
#include "zeta_brush.h"

_Static_assert(ZPT_COUNT%2u==0 && ZPT_COUNT/2u<(1u<<20) &&
               sizeof(uint64_t)==8,"packed pair format");
static inline int zbp_pack(const ZbrState *s,uint64_t token,
        uint64_t *records,size_t capacity,unsigned *count) {
    if(!s || !records || !count || !token || s->tx.pending!=token ||
       s->repair.n>ZBR_REPAIR_MAX) return 0;
    const uint16_t *src=ztx_pending_source(&s->tx,token);
    if(!src) return 0;
    size_t n=0;
    uint32_t previous=UINT32_MAX;
    for(size_t i=0;i<s->repair.n;++i) {
        uint32_t k=s->repair.index[i];
        if(k>=ZPT_COUNT || (i && k<=s->repair.index[i-1])) return 0;
        uint32_t j=k/2u;
        if(j==previous) continue;
        if(n>=capacity) return 0;
        records[n++]=((uint64_t)j<<32) |
            ((uint64_t)src[2u*j+1u]<<16) | (uint64_t)src[2u*j];
        previous=j;
    }
    *count=(unsigned)n;
    return 1;
}
#endif
