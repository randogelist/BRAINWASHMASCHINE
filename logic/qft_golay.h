#ifndef QFT_GOLAY_H
#define QFT_GOLAY_H

#include "qft_talbot.h"

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_GOLAY_INLINE static __attribute__((device,always_inline)) inline
#else
#define QFT_GOLAY_INLINE static inline
#endif

enum { QFT_GOLAY_OVERLAP,QFT_GOLAY_SPLIT,QFT_GOLAY_VISIBILITY };
typedef struct { QftWave p,q; } QftGolayAxis;
typedef struct { QftWave mix[4]; double zoom; } QftGolayMap;
typedef struct { double overlap,split,quadrature; } QftGolayReadout;

#ifndef __HIP_DEVICE_COMPILE__
/* A stage mixes P and z^(2^j) Q through [c s; s -c]. Every mixer is
   orthogonal. The balanced zero-time, zero-phase setting reproduces the
   Rudin–Shapiro pair, rescaled to |P|²+|Q|²=1. The four independent stage
   angles change complex coefficient magnitudes even at fixed coordinates. */
static inline QftGolayMap qft_golay_map(double linear,double quadratic,double c,double s,double tr,double ti) {
    QftGolayMap map={0};
    map.zoom=.01875+.015625*linear;
    double u=c*tr-s*ti,v=s*tr+c*ti;
    const double drive[4]={u,v,-u,-v};
    double center=.125+.0390625*(quadratic-1.)+.015625*s;
    for (unsigned j=0;j<4;++j) map.mix[j]=qft_talbot_unit(center+.0859375*drive[j]);
    return map;
}
#endif

/* At high degree, keep the same resolved neighborhood of a fixed point in
   each circle. Depth adds polynomial stages; the scale is an exact dyadic
   magnification. Every pixel is evaluated at its own coordinate. */
QFT_GOLAY_INLINE double qft_golay_turn(const QftGolayMap *map,unsigned axis,double seed,unsigned depth) {
    unsigned level=depth>16?16:depth;
    unsigned magnification=level>8 ? 1u<<(level-8) : 1u;
    double center=axis ? -.2136383056640625 : .1721649169921875;
    return center+seed*(map->zoom/(double)magnification);
}

QFT_GOLAY_INLINE QftGolayAxis qft_golay_axis(const QftGolayMap *map,unsigned axis,double seed,unsigned depth) {
    const double inverse_root_two=0x1.6a09e667f3bcdp-1;
    QftGolayAxis state={{inverse_root_two,0.},{inverse_root_two,0.}};
    double turn=qft_golay_turn(map,axis,seed,depth);
    QftWave unit={1.,0.};
    for (unsigned j=0;j<depth && j<16;++j) {
        /* Reanchor on the binary-scaled angle every four stages, leaving
           at most three consecutive complex squarings between anchors. */
        if (!(j&3u)) { unit=qft_talbot_unit(turn); turn*=16.; }
        else unit=qft_talbot_double(unit);
        QftWave q={unit.re*state.q.re-unit.im*state.q.im,
                   unit.re*state.q.im+unit.im*state.q.re};
        QftWave p=state.p,cs=map->mix[(j+axis)&3u];
        state.p=(QftWave){cs.re*p.re+cs.im*q.re,cs.re*p.im+cs.im*q.im};
        state.q=(QftWave){cs.im*p.re-cs.re*q.re,cs.im*p.im-cs.re*q.im};
    }
    return state;
}

/* Project x onto y and its orthogonal partner (-conj(q_y),conj(p_y)).
   The resulting ports A and B have |A|²+|B|²=1. The signed difference
   after a balanced analyzer and its quarter-turn version are the real and
   imaginary parts of the complex fringe visibility, 2 A conj(B). */
QFT_GOLAY_INLINE QftGolayReadout qft_golay_readout(QftGolayAxis x,QftGolayAxis y) {
    QftWave a={x.p.re*y.p.re+x.p.im*y.p.im+x.q.re*y.q.re+x.q.im*y.q.im,
               x.p.im*y.p.re-x.p.re*y.p.im+x.q.im*y.q.re-x.q.re*y.q.im};
    QftWave b={x.q.re*y.p.re-x.q.im*y.p.im-x.p.re*y.q.re+x.p.im*y.q.im,
               x.q.re*y.p.im+x.q.im*y.p.re-x.p.re*y.q.im-x.p.im*y.q.re};
    return (QftGolayReadout){a.re*a.re+a.im*a.im,2.*(a.re*b.re+a.im*b.im),
                             2.*(a.im*b.re-a.re*b.im)};
}
#undef QFT_GOLAY_INLINE
#endif
