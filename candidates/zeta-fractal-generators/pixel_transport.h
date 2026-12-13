/* zeta-pixel-transport-v1: exact integer lifting on (Z/1080Z)^2.
 * Independent of renderer, palette, time scheduler and floating point.
 * C17. Shift tables can be copied to a plain integer device evaluator.
 */
#ifndef ZETA_PIXEL_TRANSPORT_H
#define ZETA_PIXEL_TRANSPORT_H
#include <stdint.h>
#include <stddef.h>

#define ZPT_SIDE 1080
#define ZPT_HALF 540
#define ZPT_COUNT (1080u*1080u)

typedef struct { int x,y; } ZptPoint;
typedef struct {
    int16_t quadratic[ZPT_SIDE], horizontal[ZPT_SIDE], vertical[ZPT_SIDE];
    unsigned quarter;
} ZptMap;

/* Centered residues [-540,539]. */
static inline int zpt_center(int x) {
    int r=(x+ZPT_HALF)%ZPT_SIDE;
    if(r<0) r+=ZPT_SIDE;
    return r-ZPT_HALF;
}
/* Nearest integer, exact halfway cases away from zero.
 * All callers use bounded numerators and positive denominators.
 */
static inline int zpt_round(int64_t a,int64_t d) {
    return a<0?-(int)((-a+d/2)/d):(int)((a+d/2)/d);
}
static inline int zpt_prepare(ZptMap *m,unsigned tick,int bend) {
    if(!m || tick>1024 || bend<-256 || bend>256) return 0;
    tick%=1024;
    unsigned n=tick%256;
    m->quarter=tick/256;
    for(int k=-ZPT_HALF;k<ZPT_HALF;++k) {
        size_t i=(size_t)(k+ZPT_HALF);
        m->quadratic[i]=(int16_t)zpt_round((int64_t)9*bend*k*k,2048000);
        m->horizontal[i]=(int16_t)zpt_round(-(int64_t)n*k,256);
        m->vertical[i]=(int16_t)zpt_round((int64_t)512*n*k,65536+(int64_t)n*n);
    }
    return 1;
}
static inline ZptPoint zpt_quarter(ZptPoint p,unsigned q) {
    switch(q%4) {
    case 1:return (ZptPoint){zpt_center(-p.y),p.x};
    case 2:return (ZptPoint){zpt_center(-p.x),zpt_center(-p.y)};
    case 3:return (ZptPoint){p.y,zpt_center(-p.x)};
    default:return p;
    }
}
/* Forward: S^-1 Q H V H S (rightmost acts first). */
static inline ZptPoint zpt_forward(const ZptMap *m,ZptPoint p) {
    p.x=zpt_center(p.x+m->quadratic[p.y+ZPT_HALF]);
    p.x=zpt_center(p.x+m->horizontal[p.y+ZPT_HALF]);
    p.y=zpt_center(p.y+m->vertical[p.x+ZPT_HALF]);
    p.x=zpt_center(p.x+m->horizontal[p.y+ZPT_HALF]);
    p=zpt_quarter(p,m->quarter);
    p.x=zpt_center(p.x-m->quadratic[p.y+ZPT_HALF]);
    return p;
}
/* Inverse: reverse every stage, subtracting its exact stored shift. */
static inline ZptPoint zpt_inverse(const ZptMap *m,ZptPoint p) {
    p.x=zpt_center(p.x+m->quadratic[p.y+ZPT_HALF]);
    p=zpt_quarter(p,4-m->quarter);
    p.x=zpt_center(p.x-m->horizontal[p.y+ZPT_HALF]);
    p.y=zpt_center(p.y-m->vertical[p.x+ZPT_HALF]);
    p.x=zpt_center(p.x-m->horizontal[p.y+ZPT_HALF]);
    p.x=zpt_center(p.x-m->quadratic[p.y+ZPT_HALF]);
    return p;
}
static inline size_t zpt_index(ZptPoint p) {
    unsigned row=(unsigned)(ZPT_HALF-p.y)%ZPT_SIDE;
    unsigned col=(unsigned)(p.x+ZPT_HALF);
    return (size_t)row*ZPT_SIDE+col;
}
static inline ZptPoint zpt_point(size_t index) {
    return (ZptPoint){(int)(index%ZPT_SIDE)-ZPT_HALF,
        zpt_center(ZPT_HALF-(int)(index/ZPT_SIDE))};
}
static inline int zpt_equal(ZptPoint a,ZptPoint b) {
    return a.x==b.x && a.y==b.y;
}
/* Gather, nonoverlapping arrays each holding ZPT_COUNT uint16_t values.
 * One independent destination pixel per work item.
 */
static inline void zpt_gather(const ZptMap *m,const uint16_t *src,uint16_t *dst) {
    for(size_t i=0;i<ZPT_COUNT;++i)
        dst[i]=src[zpt_index(zpt_inverse(m,zpt_point(i)))];
}
#endif
