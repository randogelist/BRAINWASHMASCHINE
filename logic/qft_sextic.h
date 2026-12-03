#ifndef QFT_SEXTIC_H
#define QFT_SEXTIC_H

#include "qft_halley.h"
#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_SIX_INLINE static __attribute__((device)) inline
#define QFT_SIX_SQRT(x) __builtin_sqrt(x)
#define QFT_SIX_FINITE(x) __builtin_isfinite(x)
#define QFT_SIX_ABS(x) __builtin_fabs(x)
#else
#define QFT_SIX_INLINE static inline
#define QFT_SIX_SQRT(x) sqrt(x)
#define QFT_SIX_FINITE(x) isfinite(x)
#define QFT_SIX_ABS(x) fabs(x)
#endif

typedef struct {
    QftHalleyComplex roots[6],factors[3];
    double central_capture2;
} QftSexticMap;

/* Principal square root: nonnegative real part; on the negative real axis
   choose the positive imaginary root for either sign of floating-point zero. */
QFT_SIX_INLINE QftHalleyComplex qft_six_sqrt(QftHalleyComplex z) {
    double size=qft_h_max(z);
    if (size==0.) return (QftHalleyComplex){0.,0.};
    double x=z.re/size,y=z.im/size;
    double t=QFT_SIX_SQRT(size)*QFT_SIX_SQRT(.5*(QFT_SIX_SQRT(x*x+y*y)+QFT_SIX_ABS(x)));
    if (z.re>=0.) return (QftHalleyComplex){t,.5*(z.im/t)};
    return (QftHalleyComplex){.5*(QFT_SIX_ABS(z.im)/t),z.im<0.?-t:t};
}

QFT_SIX_INLINE QftSexticMap qft_sextic_map_offset(double linear,double quadratic,double offset_re,double offset_im) {
    QftSexticMap map;
    QftHalleyComplex parameter={offset_re,offset_im};
    double c=.5*(1.+linear),height=.5*(1.+quadratic);
    map.factors[0]=qft_h_scale(parameter,.25);
    map.factors[1]=(QftHalleyComplex){-.5-c,height};
    map.factors[2]=(QftHalleyComplex){-.5-c,-height};
    /* Taking the root before dividing preserves subnormal loop offsets. */
    map.roots[0]=qft_h_scale(qft_six_sqrt(parameter),.5);
    map.roots[2]=qft_six_sqrt(map.factors[1]);
    map.roots[4]=qft_six_sqrt(map.factors[2]);
    for (int j=0;j<3;++j) map.roots[2*j+1]=qft_h_scale(map.roots[2*j],-1.);
    double cap=.25*qft_h_norm(map.roots[0]);
    map.central_capture2=(offset_re!=0. || offset_im!=0.) && cap<1./256. ? cap : 1./256.;
    return map;
}

QFT_SIX_INLINE QftSexticMap qft_sextic_map(double linear,double quadratic,double tau_re,double tau_im) {
    return qft_sextic_map_offset(linear,quadratic,tau_re-1.,tau_im);
}

/* Q(w)=G(w²), where G(s)=prod(s-a_j). The descent uses the sextic's
   derivatives in w. Six lifted roots supply distances and capture labels. */
QFT_SIX_INLINE QftHalleySample qft_sextic_evaluate(const QftSexticMap *map,double x,double y,int depth,
                                                    double cos_phase,double sin_phase) {
    QftHalleySample result={-1,0,0,0,0.,0.};
    if (!map || !QFT_SIX_FINITE(x) || !QFT_SIX_FINITE(y) || depth<0 || depth>16 ||
        !(QFT_SIX_ABS(cos_phase*cos_phase+sin_phase*sin_phase-1.)<=0x1p-49) ||
        !(map->central_capture2>=0. && map->central_capture2<=1./256.)) return result;
    QftHalleyComplex seed={x,y};
    double extent=qft_h_max(seed);
    for (int j=0;j<3;++j) {
        if (!QFT_SIX_FINITE(map->factors[j].re) || !QFT_SIX_FINITE(map->factors[j].im)) return result;
    }
    for (int j=0;j<6;++j) {
        if (!QFT_SIX_FINITE(map->roots[j].re) || !QFT_SIX_FINITE(map->roots[j].im)) return result;
        double size=qft_h_max(map->roots[j]);
        if (size>extent) extent=size;
    }
    double scale=1.,inverse=1.;
    while (extent>0x1p32) {scale*=0x1p32;inverse*=0x1p-32;extent*=0x1p-32;}
    QftHalleyComplex roots[6],factors[3];
    for (int j=0;j<6;++j) roots[j]=qft_h_scale(map->roots[j],inverse);
    for (int j=0;j<3;++j) factors[j]=qft_h_scale(qft_h_scale(map->factors[j],inverse),inverse);
    QftHalleyComplex w=qft_h_mul(qft_h_scale(seed,inverse),(QftHalleyComplex){cos_phase,-sin_phase});
    result.valid=1;
    for (;;) {
        QftHalleyComplex closest={0.,0.};
        for (int j=0;j<6;++j) {
            QftHalleyComplex delta=qft_h_sub(w,roots[j]);
            double distance=qft_h_norm(qft_h_scale(delta,scale));
            if (j==0 || distance<result.distance2 ||
                (distance==result.distance2 && qft_h_closer(w,roots[result.root],roots[j]))) {
                closest=delta; result.distance2=distance; result.root=j;
            }
        }
        double cutoff=result.root<2 ? map->central_capture2 : 1./256.;
        result.admitted=result.distance2<cutoff;
        if (cutoff<0x1p-1022 && result.root<2) {
            /* The strict disk can be narrower than the smallest representable
               squared distance. Compare in units of its central root. */
            double size=qft_h_max(map->roots[0]);
            if (size>0.) {
                QftHalleyComplex delta=qft_h_scale(closest,scale);
                QftHalleyComplex d={delta.re/size,delta.im/size};
                QftHalleyComplex r={map->roots[0].re/size,map->roots[0].im/size};
                result.admitted=qft_h_norm(d)<.25*qft_h_norm(r);
            }
        }
        if (result.admitted || result.steps==depth) return result;

        QftHalleyComplex num,den,unit={1.,0.};
        if (qft_h_max(w)<=0x1p34 && qft_h_max(closest)>=0x1p-32) {
            QftHalleyComplex s=qft_h_mul(w,w);
            QftHalleyComplex d0=qft_h_sub(s,factors[0]),d1=qft_h_sub(s,factors[1]),d2=qft_h_sub(s,factors[2]);
            QftHalleyComplex d12=qft_h_mul(d1,d2),sum12=qft_h_add(d1,d2);
            QftHalleyComplex g=qft_h_mul(d0,d12);
            QftHalleyComplex gp=qft_h_add(d12,qft_h_mul(d0,sum12));
            QftHalleyComplex qp=qft_h_scale(qft_h_mul(w,gp),2.);
            QftHalleyComplex half_qpp=qft_h_add(gp,qft_h_scale(qft_h_mul(s,qft_h_add(d0,sum12)),4.));
            num=qft_h_mul(g,qp);
            den=qft_h_sub(qft_h_mul(qp,qp),qft_h_mul(g,half_qpp));
        } else {
            /* Scale the six reciprocal factors by the nearest displacement.
               S tracks Q'/Q and H tracks Q''/(2Q) in those units. */
            QftHalleyComplex sum={1.,0.},half_second={0.,0.};
            unit=closest;
            for (int j=0;j<6;++j) if (j!=result.root) {
                QftHalleyComplex ratio=qft_h_div(unit,qft_h_sub(w,roots[j]));
                half_second=qft_h_add(half_second,qft_h_mul(sum,ratio));
                sum=qft_h_add(sum,ratio);
            }
            num=sum;
            den=qft_h_sub(qft_h_mul(sum,sum),half_second);
        }
        if (den.re==0. && den.im==0.) { result.valid=0; return result; }
        QftHalleyComplex correction=qft_h_mul(unit,qft_h_div(num,den));
        w=qft_h_sub(w,correction);
        if (!QFT_SIX_FINITE(w.re) || !QFT_SIX_FINITE(w.im)) {
            result.valid=0;result.root=-1;return result;
        }
        result.correction2=qft_h_norm(qft_h_scale(correction,scale));
        if (correction.re==0. && correction.im==0.) {result.steps=depth;return result;}
        ++result.steps;
    }
}

#undef QFT_SIX_INLINE
#undef QFT_SIX_SQRT
#undef QFT_SIX_FINITE
#undef QFT_SIX_ABS
#endif
