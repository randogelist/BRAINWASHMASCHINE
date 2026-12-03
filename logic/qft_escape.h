#ifndef QFT_ESCAPE_H
#define QFT_ESCAPE_H

#include "qft_field.h"

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_ESCAPE_INLINE static __attribute__((device)) inline
#define QFT_E_FINITE(x) __builtin_isfinite(x)
#define QFT_E_ABS(x) __builtin_fabs(x)
#else
#define QFT_ESCAPE_INLINE static inline
#define QFT_E_FINITE(x) isfinite(x)
#define QFT_E_ABS(x) fabs(x)
#endif

QFT_ESCAPE_INLINE int qft_escape_quadrant(QftHalleyComplex w) {
    if (w.im<0.) return w.re<0.?2:3;
    return w.re<0.?1:0;
}

/* McMullen near a pole. Write w=m*u with a finite, nonzero direction u.
   The normalized cube determines the signs even when w^3 underflows. */
QFT_ESCAPE_INLINE QftHalleyComplex qft_escape_reciprocal(QftHalleyComplex c,QftHalleyComplex u,double m) {
    double amplitude=qft_h_max(c);
    QftHalleyComplex normal_c={c.re/amplitude,c.im/amplitude};
    QftHalleyComplex unit_cube=qft_h_mul(qft_h_mul(u,u),u);
    QftHalleyComplex direction=qft_h_div(normal_c,unit_cube);
    int divided=0;
    while (divided<3) {
        double next=amplitude/m;
        if (!QFT_E_FINITE(next)) break;
        amplitude=next;
        ++divided;
    }
    QftHalleyComplex term=qft_h_scale(direction,amplitude);
    for (;divided<3;++divided) {term.re/=m;term.im/=m;}
    return term;
}

/* IDs 4, 5 and 6 respectively select quadratic Julia, McMullen and Phoenix.
   Label is the CCW terminal quadrant for finite dynamics or 4 for an exact
   McMullen pole. A resolved pole adds no update to the successful step count. */
QFT_ESCAPE_INLINE QftFieldSample qft_escape_evaluate_pair(const QftFieldMap *map,unsigned id,
                                                          double x,double y,int depth,double cos_phase,double sin_phase,
                                                          int *opposite_label) {
    QftFieldSample out={0};
    if (opposite_label) *opposite_label=0;
    if (!map || id<QFT_BASE_JULIA || id>QFT_BASE_PHOENIX || !QFT_E_FINITE(map->c.re) || !QFT_E_FINITE(map->c.im) ||
        (id==QFT_BASE_PHOENIX && !QFT_E_FINITE(map->a)) || !QFT_E_FINITE(x) || !QFT_E_FINITE(y) ||
        !(QFT_E_ABS(cos_phase*cos_phase+sin_phase*sin_phase-1.)<=0x1p-49) ||
        depth<0 || depth>16 || (id==QFT_BASE_MCMULLEN && map->c.re==0. && map->c.im==0.)) return out;

    QftHalleyComplex seed={x,y},rotation={cos_phase,-sin_phase},previous={0.,0.};
    QftHalleyComplex w=qft_h_mul(qft_h_scale(seed,.625),rotation);
    double first_scale=0.;
    QftHalleyComplex first_direction={0.,0.};
    if (id==QFT_BASE_MCMULLEN) {
        double m=qft_h_max(seed);
        if (m>0. && m<0x1p-80) {
            /* Preserve a subnormal input's direction through rotation. */
            QftHalleyComplex unit={x/m,y/m};
            first_direction=qft_h_scale(qft_h_mul(unit,rotation),.625);
            first_scale=m;
            w=qft_h_scale(first_direction,m);
        }
    }
    double previous2=0.,closest=QFT_E_ABS(qft_h_norm(w)-1.);
    out.valid=1;
    for (;;) {
        double radius2=qft_h_norm(w),error=QFT_E_ABS(radius2-1.);
        if (error<closest) closest=error;
        int pole=id==QFT_BASE_MCMULLEN && w.re==0. && w.im==0. && first_scale==0.;
        int escaped=radius2>16. && (id!=QFT_BASE_PHOENIX || radius2>=previous2);
        if (pole || escaped || out.steps==depth) {
            out.resolved=pole || escaped;
            out.label=pole?4:qft_escape_quadrant(w);
            /* For odd McMullen dynamics the opposite seed ends at -w. Test
               the coordinates directly: both signs of zero lie on an axis. */
            if (opposite_label)
                *opposite_label=pole?4:qft_escape_quadrant((QftHalleyComplex){-w.re,-w.im});
            out.strength=pole || !QFT_E_FINITE(radius2) ? 1. : radius2/(4.+radius2);
            out.detail=1./(1.+4.*closest);
            return out;
        }
        QftHalleyComplex square=qft_h_mul(w,w),next;
        if (id==QFT_BASE_MCMULLEN) {
            QftHalleyComplex cube=qft_h_mul(square,w),term;
            double m=qft_h_max(w);
            if (first_scale>0.) {
                term=qft_escape_reciprocal(map->c,first_direction,first_scale);
                first_scale=0.;
            } else if (m<0x1p-80 || qft_h_max(map->c)>0x1p500) {
                QftHalleyComplex unit={w.re/m,w.im/m};
                term=qft_escape_reciprocal(map->c,unit,m);
            } else {
                term=qft_h_div(map->c,cube);
            }
            next=qft_h_add(cube,term);
        } else {
            next=qft_h_add(square,map->c);
            if (id==QFT_BASE_PHOENIX) next=qft_h_add(next,qft_h_scale(previous,map->a));
        }
        previous=w;previous2=radius2;w=next;
        ++out.steps;
    }
}

QFT_ESCAPE_INLINE QftFieldSample qft_escape_evaluate(const QftFieldMap *map,unsigned id,
                                                      double x,double y,int depth,double cos_phase,double sin_phase) {
    return qft_escape_evaluate_pair(map,id,x,y,depth,cos_phase,sin_phase,0);
}

#undef QFT_E_ABS
#undef QFT_E_FINITE
#undef QFT_ESCAPE_INLINE
#endif
