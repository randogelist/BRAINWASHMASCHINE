#ifndef QFT_QG_RENDER_MAP_H
#define QFT_QG_RENDER_MAP_H
#ifdef __HIP_DEVICE_COMPILE__
#include "qft_quantum_pulses.h"
#define QFT_QG_RENDER_FN static __attribute__((device)) inline
#else
#include "../logic/qft_quantum_pulses.h"
#define QFT_QG_RENDER_FN static inline
#endif

typedef struct {
    QftQgMap kick;
    double seed_bend;
    QftQgSqueeze squeeze;
    unsigned pulse_kind;
    double pulse_strength;
} QftQgRenderMap;

/* Compact C2 displacements in the native six-unit chart. Both centers
   and directions are fixed in the lab frame. */
QFT_QG_RENDER_FN Pair qg_bend_displacement(Pair z,double bend) {
    if (bend==0.) return (Pair){0.,0.};
    double x=z.re-.46,y=z.im+.26;
    double taper=1.-(x*x+y*y)/(.42*.42);
    if (taper>0.) {
        double shift=bend*taper*taper*taper;
        return (Pair){shift,.28*shift};
    }
    x=z.re+1.93;y=z.im-.97;
    taper=1.-(x*x+y*y)/(.56*.56);
    if (taper<=0.) return (Pair){0.,0.};
    double shift=bend*taper*taper*taper;
    return (Pair){-.38*shift,.88*shift};
}
#undef QFT_QG_RENDER_FN
#endif
