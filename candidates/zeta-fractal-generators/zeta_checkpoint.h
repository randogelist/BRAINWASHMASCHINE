/* zeta-checkpoint-v1: exact little-endian serialization, no native
 * struct dumps, no hashing. Only idle, single-owner snapshots.
 * Caller owns nonoverlapping buffers and a stable input during decode.
 * Restore creates a fresh session; no old token or device debt survives.
 */
#ifndef ZETA_CHECKPOINT_H
#define ZETA_CHECKPOINT_H
#include <stdio.h>
#include "zeta_history.h"

enum { ZCK_HEADER=24, ZCK_RECORD=5,
       ZCK_MAX=ZCK_HEADER+2*ZPT_COUNT+ZJH_CAP*(2+ZBR_MAX*ZCK_RECORD) };
typedef struct {
    unsigned tick,length,cursor;
    int bend;
    uint16_t protect;
} ZckMeta;
static const unsigned char zck_magic[8]={'Z','E','T','A','C','K','P','1'};
static inline unsigned zck_get16(const unsigned char *p) {
    return (unsigned)p[0]|((unsigned)p[1]<<8);
}
static inline void zck_put16(unsigned char *p,unsigned v) {
    p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);
}
static inline uint64_t zck_get40(const unsigned char *p) {
    uint64_t v=0;
    for(unsigned i=0;i<5;++i) v|=(uint64_t)p[i]<<(8u*i);
    return v;
}
static inline void zck_put40(unsigned char *p,uint64_t v) {
    for(unsigned i=0;i<5;++i) p[i]=(unsigned char)(v>>(8u*i));
}
_Static_assert(ZPT_COUNT<(1u<<21) && ZJH_CAP<=UINT16_MAX &&
               ZBR_MAX<=UINT16_MAX && ZCK_MAX==2988248,
               "checkpoint v1 format dimensions");
/* Check an entire live history and mirrored host state before writing
 * any output. Device slots and their debt are deliberately not saved.
 */
static inline size_t zck_size(const ZbrState *s,const Zjh *h) {
    if(!s || !h || !s->tx.active.canonical || !s->tx.staged.canonical ||
       s->tx.pending || h->pending || s->tx.view_only || s->edit.n || s->repair.n ||
       h->head>=ZJH_CAP || h->cursor>h->length || h->length>ZJH_CAP ||
       s->tx.active.tick>1024 || s->tx.active.bend<-256 || s->tx.active.bend>256 ||
       s->tx.active.protected_mask!=s->tx.staged.protected_mask ||
       memcmp(s->tx.active.canonical,s->tx.staged.canonical,
              (size_t)ZPT_COUNT*sizeof(uint16_t))) return 0;
    size_t bytes=ZCK_HEADER+2u*ZPT_COUNT;
    for(unsigned i=0;i<h->length;++i) {
        const ZbrList *e=&h->entry[(h->head+i)%ZJH_CAP];
        if(!e->n || e->n>ZBR_MAX) return 0;
        for(size_t j=0;j<e->n;++j) {
            ZtxEdit a=e->item[j];
            if(a.index>=ZPT_COUNT || !a.mask ||
               (a.mask&s->tx.active.protected_mask) ||
               (j && e->item[j-1].index>=a.index)) return 0;
        }
        bytes+=2u+ZCK_RECORD*e->n;
    }
    return bytes;
}
static inline int zck_encode(const ZbrState *s,const Zjh *h,
        unsigned char *out,size_t cap,size_t *written) {
    size_t need=zck_size(s,h);
    if(!need || !out || !written || cap<need) return 0;
    memcpy(out,zck_magic,8);
    zck_put16(out+8,1);zck_put16(out+10,ZPT_SIDE);
    zck_put16(out+12,s->tx.active.tick);
    zck_put16(out+14,(unsigned)(s->tx.active.bend+256));
    zck_put16(out+16,s->tx.active.protected_mask);
    zck_put16(out+18,h->length);zck_put16(out+20,h->cursor);
    zck_put16(out+22,0);
    size_t at=ZCK_HEADER;
    for(size_t i=0;i<ZPT_COUNT;++i,at+=2)
        zck_put16(out+at,s->tx.active.canonical[i]);
    for(unsigned i=0;i<h->length;++i) {
        const ZbrList *e=&h->entry[(h->head+i)%ZJH_CAP];
        zck_put16(out+at,(unsigned)e->n);at+=2;
        for(size_t j=0;j<e->n;++j,at+=ZCK_RECORD)
            zck_put40(out+at,((uint64_t)e->item[j].index<<16)|e->item[j].mask);
    }
    *written=at;
    return at==need;
}
/* Complete structural validation before modifying caller output.
 * The file is not authenticated: valid-but-changed word values cannot
 * be detected by syntax alone. No checksum or hash is computed.
 */
static inline int zck_validate(const unsigned char *in,size_t bytes,ZckMeta *out) {
    if(!in || !out || bytes<ZCK_HEADER+2u*ZPT_COUNT || bytes>ZCK_MAX ||
       memcmp(in,zck_magic,8) || zck_get16(in+8)!=1 ||
       zck_get16(in+10)!=ZPT_SIDE || zck_get16(in+22)!=0) return 0;
    unsigned tick=zck_get16(in+12),bend=zck_get16(in+14),
        protect=zck_get16(in+16),length=zck_get16(in+18),cursor=zck_get16(in+20);
    if(tick>1024 || bend>512 || length>ZJH_CAP || cursor>length) return 0;
    size_t at=ZCK_HEADER+2u*ZPT_COUNT;
    for(unsigned i=0;i<length;++i) {
        if(bytes-at<2) return 0;
        unsigned n=zck_get16(in+at);at+=2;
        if(!n || n>ZBR_MAX || n>(bytes-at)/ZCK_RECORD) return 0;
        uint64_t last=0;
        for(unsigned j=0;j<n;++j,at+=ZCK_RECORD) {
            uint64_t v=zck_get40(in+at),k=v>>16;
            unsigned mask=(unsigned)(v&UINT64_C(65535));
            if(k>=ZPT_COUNT || (j && k<=last) || !mask || (mask&protect)) return 0;
            last=k;
        }
    }
    if(at!=bytes) return 0;
    *out=(ZckMeta){tick,length,cursor,(int)bend-256,(uint16_t)protect};
    return 1;
}
/* Restore only into a NEW, disconnected session. All outputs, input,
 * and buffers must be disjoint; no in-flight device/UI users allowed.
 * After successful syntax validation, initialization cannot fail under
 * these checked pointer/control conditions. Old revisions are retired.
 */
static inline int zck_decode(const unsigned char *in,size_t bytes,
        ZbrState *s,Zjh *h,uint16_t *active,uint16_t *scratch) {
    ZckMeta m;
    if(!s || !h || !active || !scratch || active==scratch ||
       !zck_validate(in,bytes,&m)) return 0;
    size_t at=ZCK_HEADER;
    for(size_t i=0;i<ZPT_COUNT;++i,at+=2)
        active[i]=(uint16_t)zck_get16(in+at);
    if(!zbr_init(s,active,scratch,m.protect,m.tick,m.bend)) return 0;
    memset(h,0,sizeof(*h));
    h->length=m.length;h->cursor=m.cursor;
    for(unsigned i=0;i<m.length;++i) {
        ZbrList *e=&h->entry[i];
        e->n=zck_get16(in+at);at+=2;
        for(size_t j=0;j<e->n;++j,at+=ZCK_RECORD) {
            uint64_t v=zck_get40(in+at);
            e->item[j]=(ZtxEdit){(uint32_t)(v>>16),(uint16_t)v};
        }
    }
    return at==bytes;
}
/* I/O helpers operate on streams opened and owned by the caller.
 * A write success is not a durable filesystem commit. Close/flush and
 * application-level publication/readback are caller responsibilities.
 */
static inline int zck_write(FILE *f,const unsigned char *in,size_t bytes) {
    ZckMeta meta;
    if(!f || !zck_validate(in,bytes,&meta)) return 0;
    return fwrite(in,1,bytes,f)==bytes && fflush(f)==0 && !ferror(f);
}
/* Read from beginning/current stream position until EOF, bounded by
 * cap. A failed read may alter only caller scratch bytes; written is
 * assigned only after complete structural validation.
 */
static inline int zck_read(FILE *f,unsigned char *out,size_t cap,size_t *written) {
    if(!f || !out || !written || cap>ZCK_MAX || cap<ZCK_HEADER+2u*ZPT_COUNT) return 0;
    size_t n=fread(out,1,cap,f);
    if(ferror(f) || (n==cap && (fgetc(f)!=EOF || ferror(f)))) return 0;
    ZckMeta meta;
    if(!zck_validate(out,n,&meta)) return 0;
    *written=n;
    return 1;
}
#endif
