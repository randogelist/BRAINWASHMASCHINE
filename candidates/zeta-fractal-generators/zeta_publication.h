/* zeta-publication-v1: one producer, one leased display reader.
 * Windows SRWLOCK protects descriptors only; pixels are immutable while
 * published or leased. Caller owns three distinct full-size pixel banks.
 * Transaction state and GPU resources remain exclusively producer-owned.
 */
#ifndef ZETA_PUBLICATION_H
#define ZETA_PUBLICATION_H
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include "zeta_transaction.h"

enum { ZPUB_SLOTS=3, ZPUB_NONE=3 };
typedef struct {
    uint64_t revision;
    unsigned tick;
    int bend;
} ZpubMeta;
typedef struct {
    unsigned slot;
    uint64_t lease;
    ZpubMeta meta;
    const uint16_t *pixels;
} ZpubRead;
typedef struct {
    unsigned slot;
    uint64_t base;
    ZpubMeta meta;
    uint16_t *pixels;
} ZpubWrite;
typedef struct {
    SRWLOCK lock;
    uint16_t *pixels[ZPUB_SLOTS];
    ZpubMeta metadata[ZPUB_SLOTS];
    unsigned front, reader, writer;
    uint64_t lease_issued, lease_active, last_reserved;
    ZpubWrite pending;
} Zpub;

/* Call before starting either owner; first already contains the verified
 * initial frame. All three banks and the canonical banks must be disjoint.
 * The object must not be copied or reinitialized while any owner uses it.
 */
static inline int zpub_init(Zpub *p,uint16_t *first,uint16_t *second,uint16_t *third,
        unsigned tick,int bend) {
    if(!p || !first || !second || !third || first==second || first==third ||
       second==third || tick>1024 || bend<-256 || bend>256) return 0;
    memset(p,0,sizeof(*p));
    InitializeSRWLock(&p->lock);
    p->pixels[0]=first;p->pixels[1]=second;p->pixels[2]=third;
    p->metadata[0]=(ZpubMeta){0,tick,bend};
    p->front=0;p->reader=ZPUB_NONE;p->writer=ZPUB_NONE;
    return 1;
}
static inline int zpub_meta_equal(ZpubMeta a,ZpubMeta b) {
    return a.revision==b.revision && a.tick==b.tick && a.bend==b.bend;
}
static inline int zpub_write_equal(ZpubWrite a,ZpubWrite b) {
    return a.slot==b.slot && a.base==b.base && a.pixels==b.pixels &&
        zpub_meta_equal(a.meta,b.meta);
}

/* One outstanding reader lease. Release by the exact record. A reader
 * may use the immutable pointer outside the lock only until release.
 */
static inline int zpub_acquire(Zpub *p,ZpubRead *out) {
    if(!p || !out) return 0;
    int ok=0;
    AcquireSRWLockExclusive(&p->lock);
    if(p->reader==ZPUB_NONE && p->lease_issued!=UINT64_MAX) {
        unsigned i=p->front;
        p->reader=i;p->lease_active=++p->lease_issued;
        *out=(ZpubRead){i,p->lease_active,p->metadata[i],p->pixels[i]};
        ok=1;
    }
    ReleaseSRWLockExclusive(&p->lock);
    return ok;
}
static inline int zpub_release(Zpub *p,const ZpubRead *r) {
    if(!p || !r) return 0;
    int ok=0;
    AcquireSRWLockExclusive(&p->lock);
    if(r->slot<ZPUB_SLOTS && p->reader==r->slot && r->lease &&
       p->lease_active==r->lease && p->pixels[r->slot]==r->pixels &&
       zpub_meta_equal(p->metadata[r->slot],r->meta)) {
        p->reader=ZPUB_NONE;p->lease_active=0;ok=1;
    }
    ReleaseSRWLockExclusive(&p->lock);
    return ok;
}

/* Producer owns tx exclusively. Reserve a never-current, never-leased
 * bank for the exact pending token. Fill it outside the lock, after
 * reservation. No subsequent write to it is allowed after commit.
 */
static inline int zpub_reserve(Zpub *p,const ZtxState *tx,uint64_t token,ZpubWrite *out) {
    if(!p || !tx || !out || !token || tx->pending!=token || token<=tx->revision) return 0;
    int ok=0;
    AcquireSRWLockExclusive(&p->lock);
    if(p->writer==ZPUB_NONE && p->metadata[p->front].revision==tx->revision &&
       token>p->last_reserved &&
       p->metadata[p->front].tick==tx->active.tick &&
       p->metadata[p->front].bend==tx->active.bend) {
        for(unsigned i=0;i<ZPUB_SLOTS;++i) {
            if(i==p->front || i==p->reader) continue;
            p->writer=i;p->last_reserved=token;
            p->pending=(ZpubWrite){i,tx->revision,
                {token,tx->staged.tick,tx->staged.bend},p->pixels[i]};
            *out=p->pending;ok=1;break;
        }
    }
    ReleaseSRWLockExclusive(&p->lock);
    return ok;
}
/* Caller must have independently verified the completed pixels for
 * this exact reservation, and retired all writers of the reserved bank.
 * This is the descriptor/transaction commit gate, NOT a GPU verifier.
 * The producer remains the sole owner of tx and any device slot state.
 */
static inline int zpub_commit_verified(Zpub *p,ZtxState *tx,const ZpubWrite *w) {
    if(!p || !tx || !w) return 0;
    int ok=0;
    AcquireSRWLockExclusive(&p->lock);
    if(w->slot<ZPUB_SLOTS && p->writer==w->slot &&
       w->slot!=p->front && w->slot!=p->reader &&
       zpub_write_equal(*w,p->pending) && tx->revision==w->base &&
       p->metadata[p->front].revision==w->base &&
       tx->pending==w->meta.revision && tx->staged.tick==w->meta.tick &&
       tx->staged.bend==w->meta.bend &&
       ztx_commit(tx,w->meta.revision)) {
        p->metadata[w->slot]=w->meta;p->front=w->slot;
        p->writer=ZPUB_NONE;ok=1;
    }
    ReleaseSRWLockExclusive(&p->lock);
    return ok;
}
/* Abort both reservation and transaction; token remains consumed.
 * Caller must retire all writes to the reserved bank first.
 */
static inline int zpub_abort(Zpub *p,ZtxState *tx,const ZpubWrite *w) {
    if(!p || !tx || !w) return 0;
    int ok=0;
    AcquireSRWLockExclusive(&p->lock);
    if(w->slot<ZPUB_SLOTS && p->writer==w->slot &&
       zpub_write_equal(*w,p->pending) && tx->revision==w->base &&
       tx->pending==w->meta.revision && ztx_abort(tx,w->meta.revision)) {
        p->writer=ZPUB_NONE;ok=1;
    }
    ReleaseSRWLockExclusive(&p->lock);
    return ok;
}
#endif
