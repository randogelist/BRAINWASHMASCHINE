#ifndef QFT_FIELD_H
#define QFT_FIELD_H

#include "qft_base.h"
#include "qft_halley.h"

typedef struct { QftHalleyComplex c; double a; } QftFieldMap;
typedef struct {
    int label,steps,resolved,valid;
    double strength,detail;
} QftFieldSample;

/* The host prepares one coefficient packet for the whole frame. */
#ifndef __HIP_DEVICE_COMPILE__
static inline QftFieldMap qft_field_map(unsigned id,double linear,double quadratic,double off_re,double off_im) {
    double l=linear-1.,b=quadratic-1.;
    QftFieldMap map={{0.,0.},0.};
    switch (id) {
    case QFT_BASE_JULIA:
        map.c=(QftHalleyComplex){-.125+.25*l+.125*off_re,.75+.125*b+.125*off_im};
        break;
    case QFT_BASE_MCMULLEN:
        map.c=(QftHalleyComplex){.03125+.015625*l+.0078125*off_re,.03125*b+.015625*off_im};
        break;
    case QFT_BASE_PHOENIX:
        map.c=(QftHalleyComplex){.5625+.125*l+.125*off_re,.125*off_im};
        map.a=-.5+.25*b;
        break;
    case QFT_BASE_GASKET:
        map.c=(QftHalleyComplex){.625*b+.375*off_re,2.5+.5*off_im};
        map.a=.5-.125*l*l;
        break;
    case QFT_BASE_LATTES:
        map.c=(QftHalleyComplex){.5+.5*l+.25*off_re,.75+.25*b+.125*off_im};
        break;
    case QFT_BASE_CAYLEY:
        map.c=(QftHalleyComplex){.1875*b+.125*off_re,-2.5+.125*off_im};
        map.a=1.875+.125*l;
        break;
    case QFT_BASE_LINKED_TWIST:
        /* Signed strengths of the horizontal and vertical torus shears. */
        map.c=(QftHalleyComplex){2.5+.625*l+.5*off_re,-2.25-.875*b-.625*off_im};
        break;
    case QFT_BASE_PASCAL_CARRY:
        /* Zoom and lateral slide of the Pascal triangle. Complex time
           translates each oblique lattice coordinate independently. */
        map.a=.09375*(1.+.625*l);
        map.c=(QftHalleyComplex){.25+.09375*b+.1875*off_re,.25-.09375*b+.1875*off_im};
        break;
    case QFT_BASE_FORCED_LOGISTIC:
        /* Zoom and diagonal displacement through the (A,B) parameter plane. */
        map.a=.234375*(1.+.625*l);
        map.c=(QftHalleyComplex){3.28125+.3125*b+.25*off_re,3.28125-.1875*b+.25*off_im};
        break;
    }
    return map;
}
#endif
#endif
