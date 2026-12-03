#ifndef QFT_HALLEY_H
#define QFT_HALLEY_H

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_HALLEY_INLINE static __attribute__((device)) inline
#define QFT_H_FINITE(x) __builtin_isfinite(x)
#define QFT_H_ABS(x) __builtin_fabs(x)
#else
#include <math.h>
#define QFT_HALLEY_INLINE static inline
#define QFT_H_FINITE(x) isfinite(x)
#define QFT_H_ABS(x) fabs(x)
#endif

typedef struct { double re,im; } QftHalleyComplex;
typedef struct { QftHalleyComplex roots[3]; } QftHalleyMap;
typedef struct {
    int root,steps,admitted,valid;
    double distance2,correction2;
} QftHalleySample;

QFT_HALLEY_INLINE QftHalleyMap qft_halley_map(double linear,double quadratic,double tau_re,double tau_im) {
    double height=(1.+quadratic)*.5;
    QftHalleyMap map={{{(1.+linear)*.5+(tau_re-1.)*.25,tau_im*.25},{-.5,height},{-.5,-height}}};
    return map;
}

QFT_HALLEY_INLINE QftHalleyComplex qft_h_add(QftHalleyComplex a,QftHalleyComplex b) {
    return (QftHalleyComplex){a.re+b.re,a.im+b.im};
}
QFT_HALLEY_INLINE QftHalleyComplex qft_h_sub(QftHalleyComplex a,QftHalleyComplex b) {
    return (QftHalleyComplex){a.re-b.re,a.im-b.im};
}
QFT_HALLEY_INLINE QftHalleyComplex qft_h_mul(QftHalleyComplex a,QftHalleyComplex b) {
    return (QftHalleyComplex){a.re*b.re-a.im*b.im,a.re*b.im+a.im*b.re};
}
QFT_HALLEY_INLINE QftHalleyComplex qft_h_scale(QftHalleyComplex a,double k) {
    return (QftHalleyComplex){k*a.re,k*a.im};
}
QFT_HALLEY_INLINE double qft_h_norm(QftHalleyComplex a) {
    return a.re*a.re+a.im*a.im;
}
QFT_HALLEY_INLINE double qft_h_max(QftHalleyComplex a) {
    double x=QFT_H_ABS(a.re),y=QFT_H_ABS(a.im);
    return x>y?x:y;
}
QFT_HALLEY_INLINE QftHalleyComplex qft_h_div(QftHalleyComplex a,QftHalleyComplex b) {
    double norm=qft_h_norm(b);
    if (norm>0x1p-500 && norm<0x1p500)
        return (QftHalleyComplex){(a.re*b.re+a.im*b.im)/norm,(a.im*b.re-a.re*b.im)/norm};
    /* Scaling by the larger component avoids both squaring a tiny divisor
       and overflow of a squared large divisor. */
    if (QFT_H_ABS(b.re)>=QFT_H_ABS(b.im)) {
        double t=b.im/b.re,u=a.re/b.re,v=a.im/b.re;
        return (QftHalleyComplex){(u+v*t)/(1.+t*t),(v-u*t)/(1.+t*t)};
    }
    double t=b.re/b.im,u=a.re/b.im,v=a.im/b.im;
    return (QftHalleyComplex){(u*t+v)/(1.+t*t),(v*t-u)/(1.+t*t)};
}

/* When rounded squared distances coincide (including two overflows), compare
   the signed distance to the perpendicular bisector directly. */
QFT_HALLEY_INLINE int qft_h_closer(QftHalleyComplex w,QftHalleyComplex chosen,QftHalleyComplex candidate) {
    QftHalleyComplex chord=qft_h_sub(candidate,chosen);
    double size=qft_h_max(chord);
    if (size==0.) return 0;
    QftHalleyComplex midpoint=qft_h_add(qft_h_scale(chosen,.5),qft_h_scale(candidate,.5));
    QftHalleyComplex from_mid=qft_h_sub(w,midpoint);
    return from_mid.re*(chord.re/size)+from_mid.im*(chord.im/size)>0.;
}

/* For a pole valid=0, root is its nearest finite root and the last
   measurements are retained. For invalid inputs root=-1. A finite orbit
   may have a squared distance or correction outside the binary64 range. */
QFT_HALLEY_INLINE QftHalleySample qft_halley_evaluate(const QftHalleyMap *map,double x,double y,int depth,
                                                      double cos_phase,double sin_phase) {
    QftHalleySample sample={-1,0,0,0,0.,0.};
    if (!map || !QFT_H_FINITE(x) || !QFT_H_FINITE(y) || depth<0 || depth>16 ||
        !(QFT_H_ABS(cos_phase*cos_phase+sin_phase*sin_phase-1.)<=0x1p-49)) return sample;
    QftHalleyComplex seed={x,y};
    double extent=qft_h_max(seed);
    for (int i=0;i<3;++i) {
        if (!QFT_H_FINITE(map->roots[i].re) || !QFT_H_FINITE(map->roots[i].im)) return sample;
        double size=qft_h_max(map->roots[i]);
        if (size>extent) extent=size;
    }
    /* Keep rotation and seed/root subtraction representable even when the
       physical real or imaginary coordinate would exceed DBL_MAX. */
    double scale=1.,inverse=1.;
    while (extent>0x1p64) {
        scale*=0x1p64; inverse*=0x1p-64; extent*=0x1p-64;
    }
    QftHalleyComplex roots[3];
    for (int i=0;i<3;++i) roots[i]=qft_h_scale(map->roots[i],inverse);
    QftHalleyComplex w=qft_h_mul(qft_h_scale(seed,inverse),(QftHalleyComplex){cos_phase,-sin_phase});
    sample.valid=1;
    for (;;) {
        QftHalleyComplex d[3];
        double largest=0.;
        for (int i=0;i<3;++i) {
            d[i]=qft_h_sub(w,roots[i]);
            double size=qft_h_max(d[i]);
            if (size>largest) largest=size;
            double distance=qft_h_norm(qft_h_scale(d[i],scale));
            if (i==0 || distance<sample.distance2 ||
                (distance==sample.distance2 && qft_h_closer(w,roots[sample.root],roots[i]))) {
                sample.distance2=distance;
                sample.root=i;
            }
        }
        sample.admitted=sample.distance2<1./256.;
        if (sample.admitted || sample.steps==depth) return sample;

        QftHalleyComplex num,den,unit={1.,0.};
        if (largest<=0x1p64 && qft_h_max(d[sample.root])>=0x1p-64) {
            QftHalleyComplex d01=qft_h_mul(d[0],d[1]);
            QftHalleyComplex p=qft_h_mul(d01,d[2]);
            QftHalleyComplex dsum=qft_h_add(d[0],d[1]);
            QftHalleyComplex dp=qft_h_add(d01,qft_h_mul(dsum,d[2]));
            num=qft_h_mul(p,dp);
            den=qft_h_sub(qft_h_mul(dp,dp),qft_h_mul(p,qft_h_add(dsum,d[2])));
        } else {
            /* Evaluate P'/P and P''/(2P) relative to the nearest factor.
               Ratios are bounded by one even for widely separated roots. */
            int j=sample.root;
            unit=d[j];
            QftHalleyComplex a=qft_h_div(unit,d[(j+1)%3]),b=qft_h_div(unit,d[(j+2)%3]);
            QftHalleyComplex sum=qft_h_add(a,b);
            num=(QftHalleyComplex){1.+sum.re,sum.im};
            den=qft_h_sub(qft_h_mul(num,num),qft_h_add(sum,qft_h_mul(a,b)));
        }
        if (den.re==0. && den.im==0.) { sample.valid=0; return sample; }
        QftHalleyComplex correction=qft_h_mul(unit,qft_h_div(num,den));
        /* In a rescaled far chart an imaginary rounding residual on an exact
           real orbit can break a tie between two conjugate roots. */
        if (scale!=1. && w.im==0. && roots[0].im==0. &&
            roots[1].re==roots[2].re && roots[1].im==-roots[2].im) correction.im=0.;
        w=qft_h_sub(w,correction);
        if (!QFT_H_FINITE(w.re) || !QFT_H_FINITE(w.im)) {
            sample.valid=0; sample.root=-1; return sample;
        }
        sample.correction2=qft_h_norm(qft_h_scale(correction,scale));
        ++sample.steps;
    }
}

#undef QFT_HALLEY_INLINE
#undef QFT_H_FINITE
#undef QFT_H_ABS
#endif
