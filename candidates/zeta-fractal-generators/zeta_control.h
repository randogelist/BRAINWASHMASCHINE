/* zeta-control-v1: canonical RGB565 state + reversible XOR interventions.
 * C17, independent of display, scheduler, and HIP. Caller owns buffers.
 * State and buffers are single-owner; no concurrent calls or aliasing
 * between state, canonical storage, output, target, delta or event records.
 * Every field buffer has ZPT_COUNT uint16_t entries. Protection is fixed
 * for the initialized session. The caller retains events/deltas for undo.
 */
#ifndef ZETA_CONTROL_H
#define ZETA_CONTROL_H
#include "pixel_transport.h"

typedef struct {
    uint16_t *canonical;
    uint16_t protected_mask;
    unsigned tick;
    int bend;
    ZptMap map;
} ZctlState;

typedef struct {
    uint32_t canonical_index;
    uint16_t xor_mask;
} ZctlEvent;

/* A rejected initialization or setting change leaves the state untouched. */
static inline int zctl_init(ZctlState *s,uint16_t *canonical,
        uint16_t protected_mask,unsigned tick,int bend) {
    ZptMap m;
    if(!s || !canonical || !zpt_prepare(&m,tick,bend)) return 0;
    s->canonical=canonical;s->protected_mask=protected_mask;
    s->tick=tick;s->bend=bend;s->map=m;
    return 1;
}
static inline int zctl_set(ZctlState *s,unsigned tick,int bend) {
    ZptMap m;
    if(!s || !s->canonical || !zpt_prepare(&m,tick,bend)) return 0;
    s->tick=tick;s->bend=bend;s->map=m;
    return 1;
}
static inline int zctl_render(const ZctlState *s,uint16_t *dst) {
    if(!s || !s->canonical || !dst || dst==s->canonical) return 0;
    zpt_gather(&s->map,s->canonical,dst);
    return 1;
}
/* Canonical-coordinate lookup for a current row-major display location. */
static inline int zctl_locate(const ZctlState *s,size_t display_index,size_t *out) {
    if(!s || !s->canonical || !out || display_index>=ZPT_COUNT) return 0;
    *out=zpt_index(zpt_inverse(&s->map,zpt_point(display_index)));
    return 1;
}
/* Replay and undo are the same operation on a retained canonical event.
 * Never reinterpret its canonical index as a display location.
 */
static inline int zctl_replay(ZctlState *s,ZctlEvent e) {
    if(!s || !s->canonical || e.canonical_index>=ZPT_COUNT ||
       (e.xor_mask&s->protected_mask)) return 0;
    s->canonical[e.canonical_index]^=e.xor_mask;
    return 1;
}
static inline int zctl_xor_at(ZctlState *s,size_t display_index,
        uint16_t xor_mask,ZctlEvent *record) {
    size_t i;
    if(!record || !zctl_locate(s,display_index,&i)) return 0;
    ZctlEvent e={(uint32_t)i,xor_mask};
    if(!zctl_replay(s,e)) return 0;
    *record=e;
    return 1;
}
/* Prepare a complete reversible intervention which reaches desired[]
 * at the current setting. Output delta[] is CANONICAL, not display
 * ordered. If a desired protected bit differs, neither state nor delta
 * is modified. Caller retains delta for exact subsequent undo.
 * The two passes require stable nonoverlapping buffers.
 */
static inline int zctl_prepare_target(const ZctlState *s,
        const uint16_t *desired,uint16_t *delta) {
    if(!s || !s->canonical || !desired || !delta ||
       desired==s->canonical || delta==s->canonical || delta==desired) return 0;
    for(size_t i=0;i<ZPT_COUNT;++i) {
        size_t p=zpt_index(zpt_forward(&s->map,zpt_point(i)));
        uint16_t d=(uint16_t)(s->canonical[i]^desired[p]);
        if(d&s->protected_mask) return 0;
    }
    for(size_t i=0;i<ZPT_COUNT;++i) {
        size_t p=zpt_index(zpt_forward(&s->map,zpt_point(i)));
        delta[i]=(uint16_t)(s->canonical[i]^desired[p]);
    }
    return 1;
}
/* Atomic validation (under the single-owner contract) before any writes. */
static inline int zctl_apply_delta(ZctlState *s,const uint16_t *delta) {
    if(!s || !s->canonical || !delta || delta==s->canonical) return 0;
    for(size_t i=0;i<ZPT_COUNT;++i)
        if(delta[i]&s->protected_mask) return 0;
    for(size_t i=0;i<ZPT_COUNT;++i) s->canonical[i]^=delta[i];
    return 1;
}
/* Independent incremental transition of an already transported frame.
 * T_(new,old)=P_new P_old^-1; gather at dest p from P_old(P_new^-1 p).
 * This is a reference alternative, not a change to the GPU kernel.
 */
static inline int zctl_reframe(const ZptMap *old_map,const ZptMap *new_map,
        const uint16_t *src,uint16_t *dst) {
    if(!old_map || !new_map || !src || !dst || src==dst) return 0;
    for(size_t i=0;i<ZPT_COUNT;++i) {
        ZptPoint q=zpt_inverse(new_map,zpt_point(i));
        dst[i]=src[zpt_index(zpt_forward(old_map,q))];
    }
    return 1;
}
#endif
