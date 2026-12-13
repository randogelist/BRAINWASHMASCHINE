/* zeta-transaction-v1: revision-bound frame transactions.
 * C17 CPU reference only, no GPU synchronization or durable journal.
 * Single owner. Both canonical buffers contain ZPT_COUNT uint16_t words.
 * Buffers, records, state and output must not overlap. Caller must not
 * mutate canonical storage or reuse any slot while a device/UI reads it.
 */
#ifndef ZETA_TRANSACTION_H
#define ZETA_TRANSACTION_H
#include <string.h>
#include "zeta_control.h"

typedef enum { ZTX_DISPLAY=0, ZTX_CANONICAL=1 } ZtxSpace;
typedef struct { uint32_t index; uint16_t mask; } ZtxEdit;
typedef struct { size_t first,count; } ZtxRun;
typedef struct {
    ZctlState active, staged;
    uint64_t revision, issued, pending;
    int view_only;
} ZtxState;

/* Initialize a fresh session. The initial committed revision is zero;
 * tokens are unique within this session, not across process restarts.
 */
static inline int ztx_init(ZtxState *s,uint16_t *active,uint16_t *scratch,
        uint16_t protect,unsigned tick,int bend) {
    ZctlState a={0},b={0};
    if(!s || !active || !scratch || active==scratch ||
       !zctl_init(&a,active,protect,tick,bend) ||
       !zctl_init(&b,scratch,protect,tick,bend)) return 0;
    *s=(ZtxState){a,b,0,0,0,0};
    return 1;
}

/* Stage a complete transaction expressed against the committed revision.
 * For DISPLAY edits, resolve every index using the OLD active map.
 * CANONICAL edits are already pulled back (e.g. intentional undo).
 * Within a request duplicate edits are deliberately XOR-combined.
 * Validation precedes all writes. Zero edits is a setting-only request.
 * Return a fresh nonzero token, or zero with no state/buffer mutation.
 */
static inline uint64_t ztx_stage(ZtxState *s,uint64_t expected_revision,
        unsigned tick,int bend,ZtxSpace space,const ZtxEdit *edits,size_t count) {
    ZptMap next;
    if(!s || !s->active.canonical || !s->staged.canonical ||
       s->pending || expected_revision!=s->revision || s->issued==UINT64_MAX ||
       (space!=ZTX_DISPLAY && space!=ZTX_CANONICAL) ||
       count>ZPT_COUNT || (count && !edits) || !zpt_prepare(&next,tick,bend))
        return 0;
    for(size_t j=0;j<count;++j)
        if(edits[j].index>=ZPT_COUNT || (edits[j].mask&s->active.protected_mask))
            return 0;
    memcpy(s->staged.canonical,s->active.canonical,
           (size_t)ZPT_COUNT*sizeof(uint16_t));
    for(size_t j=0;j<count;++j) {
        size_t k=edits[j].index;
        if(space==ZTX_DISPLAY)
            k=zpt_index(zpt_inverse(&s->active.map,zpt_point(k)));
        s->staged.canonical[k]^=edits[j].mask;
    }
    s->staged.tick=tick;s->staged.bend=bend;s->staged.map=next;
    s->view_only=0;
    s->pending=++s->issued;
    return s->pending;
}
/* Explicit view-only transaction: both canonical banks remain untouched.
 * The staged canonical pointer still names scratch, not the source!
 * Use ztx_pending_source()/ztx_pending_frame() for a pending view.
 * The existing edit/GPU diagnostic stage retains its copy semantics.
 */
static inline uint64_t ztx_stage_view(ZtxState *s,uint64_t expected_revision,
        unsigned tick,int bend) {
    ZptMap next;
    if(!s || !s->active.canonical || !s->staged.canonical || s->pending ||
       expected_revision!=s->revision || s->issued==UINT64_MAX ||
       !zpt_prepare(&next,tick,bend)) return 0;
    s->staged.tick=tick;s->staged.bend=bend;s->staged.map=next;
    s->view_only=1;
    s->pending=++s->issued;
    return s->pending;
}
static inline const uint16_t *ztx_pending_source(const ZtxState *s,uint64_t token) {
    if(!s || !token || token!=s->pending) return NULL;
    return s->view_only?s->active.canonical:s->staged.canonical;
}
static inline int ztx_committed_frame(const ZtxState *s,uint16_t *dst) {
    if(!s || !dst || dst==s->active.canonical || dst==s->staged.canonical) return 0;
    return zctl_render(&s->active,dst);
}
static inline int ztx_pending_frame(const ZtxState *s,uint64_t token,uint16_t *dst) {
    if(!s || !token || token!=s->pending || !dst ||
       dst==s->active.canonical || dst==s->staged.canonical) return 0;
    if(s->view_only) {
        zpt_gather(&s->staged.map,s->active.canonical,dst);
        return 1;
    }
    return zctl_render(&s->staged,dst);
}
/* Enumerate maximal contiguous changed-word runs in canonical row-major
 * order. Start cursor=0. Return 1/run, 0/end, -1/stale or invalid.
 * This assumes the destination device slot is known to hold the active
 * canonical field; otherwise it needs a full refresh or explicit repair.
 */
static inline int ztx_dirty_next(const ZtxState *s,uint64_t token,
        size_t *cursor,ZtxRun *run) {
    if(!s || !token || token!=s->pending || !cursor || !run || *cursor>ZPT_COUNT)
        return -1;
    if(s->view_only) { *cursor=ZPT_COUNT;return 0; }
    size_t i=*cursor;
    while(i<ZPT_COUNT && s->active.canonical[i]==s->staged.canonical[i]) ++i;
    if(i==ZPT_COUNT) { *cursor=i;return 0; }
    size_t first=i;
    while(i<ZPT_COUNT && s->active.canonical[i]!=s->staged.canonical[i]) ++i;
    *run=(ZtxRun){first,i-first};*cursor=i;
    return 1;
}
/* Commit only at a caller-verified publication boundary. Matching token
 * prevents stale/duplicate acknowledgments from mutating CPU state.
 * Token alone does not establish that a device completed a correct frame.
 * Caller must retire all readers of the old active slot before reusing it.
 */
static inline int ztx_commit(ZtxState *s,uint64_t token) {
    if(!s || !token || token!=s->pending) return 0;
    if(s->view_only) {
        s->active.tick=s->staged.tick;s->active.bend=s->staged.bend;
        s->active.map=s->staged.map;
    } else {
        ZctlState old=s->active;
        s->active=s->staged;s->staged=old;
    }
    s->revision=token;s->pending=0;s->view_only=0;
    return 1;
}
/* Abort consumes the token. Staged bytes are scratch, not committed.
 * Caller must first retire/cancel all users of the staged slot.
 */
static inline int ztx_abort(ZtxState *s,uint64_t token) {
    if(!s || !token || token!=s->pending) return 0;
    s->pending=0;s->view_only=0;
    return 1;
}
#endif
