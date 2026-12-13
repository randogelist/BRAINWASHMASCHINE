/* zeta-brush-v1: bounded sparse XOR transactions with exact replica debt.
 * CPU planner only. Single owner; do not mix with ordinary ztx staging.
 * At idle both host banks agree, active device is current, spare equals
 * active XOR debt. The caller must establish/verify this on the device.
 * All buffers/records are disjoint and stay alive through retirement.
 */
#ifndef ZETA_BRUSH_H
#define ZETA_BRUSH_H
#include <stdlib.h>
#include "zeta_transaction.h"

enum { ZBR_MAX=4096, ZBR_REPAIR_MAX=2*ZBR_MAX };
typedef struct { size_t n; ZtxEdit item[ZBR_MAX]; } ZbrList;
typedef struct { size_t n; uint32_t index[ZBR_REPAIR_MAX]; } ZbrPlan;
typedef struct {
    ZtxState tx;
    ZbrList debt,edit;
    ZbrPlan repair;
} ZbrState;

static inline int zbr_init(ZbrState *s,uint16_t *active,uint16_t *scratch,
        uint16_t protect,unsigned tick,int bend) {
    if(!s || !ztx_init(&s->tx,active,scratch,protect,tick,bend)) return 0;
    memcpy(scratch,active,(size_t)ZPT_COUNT*sizeof(uint16_t));
    s->debt.n=0;s->edit.n=0;s->repair.n=0;
    return 1;
}
static inline int zbr_compare(const void *p,const void *q) {
    uint32_t a=((const ZtxEdit *)p)->index,b=((const ZtxEdit *)q)->index;
    return (a>b)-(a<b);
}
/* Validate every raw edit before reduction: a protected edit may not
 * be hidden by canceling it with a second protected edit. */
static inline int zbr_normalize(const ZctlState *old,ZtxSpace space,
        const ZtxEdit *raw,size_t count,ZbrList *out) {
    if(!old || !old->canonical || !out || count>ZBR_MAX || (count && !raw) ||
       (space!=ZTX_CANONICAL && space!=ZTX_DISPLAY)) return 0;
    for(size_t j=0;j<count;++j)
        if(raw[j].index>=ZPT_COUNT || (raw[j].mask&old->protected_mask)) return 0;
    out->n=count;
    for(size_t j=0;j<count;++j) {
        size_t k=raw[j].index;
        if(space==ZTX_DISPLAY &&
           !zctl_locate(old,k,&k)) return 0;
        out->item[j]=(ZtxEdit){(uint32_t)k,raw[j].mask};
    }
    qsort(out->item,count,sizeof(out->item[0]),zbr_compare);
    size_t i=0,n=0;
    while(i<count) {
        uint32_t k=out->item[i].index;
        uint16_t mask=0;
        do {mask^=out->item[i++].mask;}
        while(i<count && out->item[i].index==k);
        if(mask) out->item[n++]=(ZtxEdit){k,mask};
    }
    out->n=n;
    return 1;
}
/* Inputs are sorted, unique, nonzero sparse fields. The repair indices
 * are exactly supp(debt XOR edit), not the union of their supports. */
static inline void zbr_plan(const ZbrList *d,const ZbrList *a,ZbrPlan *out) {
    size_t i=0,j=0;
    out->n=0;
    while(i<d->n || j<a->n) {
        uint32_t x=i<d->n?d->item[i].index:UINT32_MAX;
        uint32_t y=j<a->n?a->item[j].index:UINT32_MAX;
        if(x<y) {out->index[out->n++]=x;++i;}
        else if(y<x) {out->index[out->n++]=y;++j;}
        else {
            if(d->item[i].mask!=a->item[j].mask) out->index[out->n++]=x;
            ++i;++j;
        }
    }
}
/* A zero net edit uses the already-current active device and leaves
 * spare debt untouched. A nonzero net edit stages only its support
 * in the mirrored scratch host bank, then uses the existing swap commit.
 * Rejected stage never modifies committed or scratch host words. */
static inline uint64_t zbr_stage(ZbrState *s,uint64_t base,
        unsigned tick,int bend,ZtxSpace space,const ZtxEdit *raw,size_t count) {
    ZbrList a={0};ZbrPlan plan={0};
    if(!s || !s->tx.active.canonical || !s->tx.staged.canonical ||
       s->tx.pending || base!=s->tx.revision ||
       !zbr_normalize(&s->tx.active,space,raw,count,&a)) return 0;
    for(size_t j=0;j<a.n;++j) {
        size_t k=a.item[j].index;
        if(s->tx.active.canonical[k]!=s->tx.staged.canonical[k]) return 0;
    }
    if(a.n) zbr_plan(&s->debt,&a,&plan);
    uint64_t t=ztx_stage_view(&s->tx,base,tick,bend);
    if(!t) return 0;
    s->edit=a;s->repair=plan;
    if(a.n) {
        s->tx.view_only=0;
        for(size_t j=0;j<a.n;++j)
            s->tx.staged.canonical[a.item[j].index]^=a.item[j].mask;
    }
    return t;
}
/* Cursor is an offset in the sparse plan, initially zero.
 * Return maximal contiguous changed-word runs, no unchanged writes.
 * Upload ABSOLUTE values from ztx_pending_source, never XOR the device. */
static inline int zbr_next_run(const ZbrState *s,uint64_t token,size_t *cursor,ZtxRun *run) {
    if(!s || !token || s->tx.pending!=token || !cursor || !run || *cursor>s->repair.n)
        return -1;
    size_t i=*cursor;
    if(i==s->repair.n) return 0;
    size_t first=s->repair.index[i],j=i+1;
    while(j<s->repair.n && s->repair.index[j]==first+j-i) ++j;
    *run=(ZtxRun){first,j-i};*cursor=j;
    return 1;
}
/* Call ONLY after completing/verifying all planned absolute writes and
 * retiring all users of the staged source. For an edit, the spare must
 * now equal F XOR edit; for a view, the active source must be unchanged.
 * If commit!=0, the caller must also have verified the pending frame.
 * This is a CPU reference boundary, not a GPU fence or UI mailbox.
 * The caller switches its active device slot iff commit and edit.n>0.
 */
static inline int zbr_finish_prepared(ZbrState *s,uint64_t token,int commit) {
    if(!s || !token || s->tx.pending!=token) return 0;
    if(commit ? !ztx_commit(&s->tx,token) : !ztx_abort(&s->tx,token)) return 0;
    if(s->edit.n) {
        for(size_t j=0;j<s->edit.n;++j) {
            size_t k=s->edit.item[j].index;
            s->tx.staged.canonical[k]=s->tx.active.canonical[k];
        }
        s->debt=s->edit;
    }
    s->edit.n=0;s->repair.n=0;
    return 1;
}
#endif
