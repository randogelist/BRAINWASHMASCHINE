/* zeta-brush-transfer-v1: exact additive-cost coalescing.
 * A run may include unchanged words. Its payload is ALWAYS the absolute
 * staged field, including the intervening gap. Sorted repair indices.
 */
#ifndef ZETA_BRUSH_TRANSFER_H
#define ZETA_BRUSH_TRANSFER_H
#include "zeta_brush.h"

/* cursor counts required indices, not transferred words.
 * Ties are merged to minimize calls among equal-cost plans.
 * The threshold is in words, not bytes, and must not exceed the grid.
 */
static inline int zbt_next(const ZbrState *s,uint64_t token,size_t gap_limit,
        size_t *cursor,ZtxRun *run) {
    if(!s || !token || s->tx.pending!=token || !cursor || !run ||
       *cursor>s->repair.n || gap_limit>ZPT_COUNT) return -1;
    size_t i=*cursor;
    if(i==s->repair.n) return 0;
    size_t j=i+1;
    while(j<s->repair.n &&
          (size_t)s->repair.index[j]-s->repair.index[j-1]-1<=gap_limit) ++j;
    *run=(ZtxRun){s->repair.index[i],
                  (size_t)s->repair.index[j-1]-s->repair.index[i]+1};
    *cursor=j;
    return 1;
}
#endif
