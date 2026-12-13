/* zeta-history-v1: bounded session-local canonical stroke history.
 * Single producer owner. No allocation, I/O, or hash during a request.
 * Allocate this object off the thread stack. Never mix with outside edits.
 * A journal token is resolved only after the actual brush transaction.
 */
#ifndef ZETA_HISTORY_H
#define ZETA_HISTORY_H
#include "zeta_brush.h"
enum { ZJH_CAP=32 };
typedef enum { ZJH_VIEW=0,ZJH_NEW,ZJH_UNDO,ZJH_REDO } ZjhKind;
typedef struct {
    ZbrList entry[ZJH_CAP], staged;
    unsigned head,length,cursor;
    uint64_t base,pending;
    ZjhKind kind;
} Zjh;
static inline const ZbrList *zjh_undo(const Zjh *h) {
    if(!h || h->pending || !h->cursor) return NULL;
    return &h->entry[(h->head+h->cursor-1u)%ZJH_CAP];
}
static inline const ZbrList *zjh_redo(const Zjh *h) {
    if(!h || h->pending || h->cursor==h->length) return NULL;
    return &h->entry[(h->head+h->cursor)%ZJH_CAP];
}
static inline int zjh_equal(const ZbrList *a,const ZbrList *b) {
    if(!a || !b || a->n!=b->n) return 0;
    for(size_t i=0;i<a->n;++i)
        if(a->item[i].index!=b->item[i].index || a->item[i].mask!=b->item[i].mask) return 0;
    return 1;
}
/* Prepare only after successful brush staging, before any device writes.
 * Bind the canonical list and command kind to the pending token.
 * The new/edit list must already be normalized by zbr_stage.
 */
static inline int zjh_prepare(Zjh *h,const ZbrState *s,uint64_t t,ZjhKind kind) {
    if(!h || !s || h->pending || !t || s->tx.pending!=t ||
       h->head>=ZJH_CAP || h->cursor>h->length || h->length>ZJH_CAP ||
       s->edit.n>ZBR_MAX || (!!s->edit.n)==(!!s->tx.view_only)) return 0;
    const ZbrList *a=&s->edit;
    for(size_t i=0;i<a->n;++i)
        if(a->item[i].index>=ZPT_COUNT || !a->item[i].mask ||
           (a->item[i].mask&s->tx.active.protected_mask) ||
           (i && a->item[i-1].index>=a->item[i].index)) return 0;
    switch(kind) {
    case ZJH_VIEW:if(a->n) return 0;break;
    case ZJH_NEW:if(!a->n) kind=ZJH_VIEW;break;
    case ZJH_UNDO:if(!zjh_equal(a,zjh_undo(h))) return 0;break;
    case ZJH_REDO:if(!zjh_equal(a,zjh_redo(h))) return 0;break;
    default:return 0;
    }
    h->staged.n=a->n;
    if(a->n) memcpy(h->staged.item,a->item,a->n*sizeof(a->item[0]));
    h->base=s->tx.revision;h->pending=t;h->kind=kind;
    return 1;
}
/* Requires actual zbr_finish_prepared/zbh_resolve to have completed.
 * A failed attempt or wrong token cannot move the history cursor.
 * Abort leaves all logical history entries and cursor unchanged.
 */
static inline int zjh_resolve(Zjh *h,const ZtxState *tx,uint64_t t,int commit) {
    if(!h || !tx || !t || t!=h->pending || tx->pending ||
       tx->issued!=t || tx->revision!=(commit?t:h->base)) return 0;
    if(commit) switch(h->kind) {
    case ZJH_VIEW:break;
    case ZJH_UNDO:--h->cursor;break;
    case ZJH_REDO:++h->cursor;break;
    case ZJH_NEW: {
        /* Discard redo branch; if full, forget only the oldest entry.
         * Its already-applied effect remains in the canonical field.
         */
        h->length=h->cursor;
        if(h->length==ZJH_CAP) {
            h->head=(h->head+1u)%ZJH_CAP;
            --h->length;--h->cursor;
        }
        ZbrList *dst=&h->entry[(h->head+h->length)%ZJH_CAP];
        dst->n=h->staged.n;
        memcpy(dst->item,h->staged.item,dst->n*sizeof(dst->item[0]));
        ++h->length;++h->cursor;
        break;
    }
    }
    h->pending=0;h->staged.n=0;
    return 1;
}
#endif
