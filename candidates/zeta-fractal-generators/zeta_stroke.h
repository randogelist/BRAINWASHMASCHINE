/* Discrete disk/line union for one revision-bound stroke.
 * Screen coordinates are row-major, clipped to the square, not wrapped.
 * Caller discards the ENTIRE stroke on capacity or coordinate failure.
 */
#ifndef ZETA_STROKE_H
#define ZETA_STROKE_H
#include "zeta_brush.h"
enum { ZST_MAX_RADIUS=16, ZST_SEEN_BYTES=(ZPT_COUNT+7u)/8u };
typedef struct {
    unsigned char seen[ZST_SEEN_BYTES];
    ZbrList covered;
    int x,y,radius,failed,started;
    uint16_t mask;
} Zstroke;
static inline int zst_inside(int x,int y) {
    return x>=0 && x<ZPT_SIDE && y>=0 && y<ZPT_SIDE;
}
static inline int zst_disk(Zstroke *s,int x,int y) {
    if(!s || !s->started || s->failed || !zst_inside(x,y)) return 0;
    int r=s->radius;
    for(int dy=-r;dy<=r;++dy) for(int dx=-r;dx<=r;++dx) {
        if(dx*dx+dy*dy>r*r || !zst_inside(x+dx,y+dy)) continue;
        unsigned k=(unsigned)(y+dy)*ZPT_SIDE+(unsigned)(x+dx);
        unsigned char bit=(unsigned char)(1u<<(k%8u));
        if(s->seen[k/8u]&bit) continue;
        if(s->covered.n==ZBR_MAX) {s->failed=1;return 0;}
        s->seen[k/8u]|=bit;
        s->covered.item[s->covered.n++]=(ZtxEdit){k,s->mask};
    }
    return 1;
}
static inline int zst_begin(Zstroke *s,int x,int y,int radius,uint16_t mask) {
    if(!s || !zst_inside(x,y) || radius<0 || radius>ZST_MAX_RADIUS || !mask) return 0;
    memset(s->seen,0,sizeof(s->seen));
    s->covered.n=0;s->x=x;s->y=y;s->radius=radius;
    s->mask=mask;s->failed=0;s->started=1;
    return zst_disk(s,x,y);
}
/* Integer Bresenham between successive sampled pointer positions.
 * Each sampled center adds a disk; duplicates are unioned, not XORed.
 * A failed stroke cannot be resumed or partially submitted.
 */
static inline int zst_extend(Zstroke *s,int x,int y) {
    if(!s || !s->started || s->failed) return 0;
    if(!zst_inside(x,y)) {s->failed=1;return 0;}
    int a=s->x,b=s->y,dx=abs(x-a),dy=-abs(y-b);
    int sx=a<x?1:-1,sy=b<y?1:-1,err=dx+dy;
    for(;;) {
        if(!zst_disk(s,a,b)) return 0;
        if(a==x && b==y) break;
        int e=2*err;
        if(e>=dy) {err+=dy;a+=sx;}
        if(e<=dx) {err+=dx;b+=sy;}
    }
    s->x=x;s->y=y;return 1;
}
static inline void zst_cancel(Zstroke *s) {
    if(s) {s->started=0;s->failed=1;s->covered.n=0;}
}
#endif
