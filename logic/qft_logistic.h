#ifndef QFT_LOGISTIC_H
#define QFT_LOGISTIC_H

#include "qft_field.h"

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_L_INLINE static __attribute__((device,always_inline)) inline
#define QFT_L_ABS(x) __builtin_fabs(x)
#define QFT_L_TRUNC(x) __builtin_trunc(x)
#define QFT_L_FINITE(x) __builtin_isfinite(x)
#else
#define QFT_L_INLINE static inline
#define QFT_L_ABS(x) fabs(x)
#define QFT_L_TRUNC(x) trunc(x)
#define QFT_L_FINITE(x) isfinite(x)
#endif

enum { QFT_L_MULTIPLIER, QFT_L_RETURN, QFT_L_ITINERARY, QFT_L_ALL };
enum { QFT_L_BURN_WORDS=4 };
typedef struct { double a,b; int valid; } QftLogisticRates;
typedef struct {
    double multiplier,one_word,two_words,end;
    int exponent;
    unsigned word,right_visits;
} QftLogisticSample;

/* Reflect outward pans continuously at 0 and 4. Every sampled map therefore
   sends [0,1] into itself, even in a rotated or wide window. */
QFT_L_INLINE double qft_logistic_rate(double x) {
    double t=QFT_L_ABS(x);
    if (t<=4.) return t;
    t-=8.*QFT_L_TRUNC(t*.125);
    return t>4.?8.-t:t;
}

QFT_L_INLINE QftLogisticRates qft_logistic_rates(const QftFieldMap *map,double x,double y,double c,double s) {
    QftLogisticRates r={0};
    if (!map || !(map->a>0.) || !(QFT_L_ABS(c*c+s*s-1.)<=0x1p-49)) return r;
    double a=map->c.re+map->a*(x*c+y*s),b=map->c.im+map->a*(y*c-x*s);
    if (!QFT_L_FINITE(a) || !QFT_L_FINITE(b)) return r;
    r.a=qft_logistic_rate(a);r.b=qft_logistic_rate(b);r.valid=1;
    return r;
}

QFT_L_INLINE double qft_logistic_step(double t,double rate) {
    return rate*(t*(1.-t));
}

/* Exact powers of two keep nonzero tangent products out of underflow. The
   physical multiplier is multiplier*2^exponent. A zero mantissa means an
   actual zero derivative, including a visit to t=.5 or a zero forcing rate. */
QFT_L_INLINE double qft_logistic_factor_rate(double rate,int *e) {
    *e=0;
    if (rate>0.) while (rate<0x1p-32) {rate*=0x1p64;*e-=64;}
    return rate;
}

QFT_L_INLINE void qft_logistic_balance(QftLogisticSample *p,int delta) {
    p->exponent+=delta;
    if (p->multiplier>0. && p->multiplier<0x1p-256) {p->multiplier*=0x1p256;p->exponent-=256;}
    else if (p->multiplier>0x1p256) {p->multiplier*=0x1p-256;p->exponent+=256;}
}

/* Serial, phase-by-phase reference, including all observables. */
QFT_L_INLINE QftLogisticSample qft_logistic_reference(QftLogisticRates r,unsigned depth) {
    QftLogisticSample p={0};
    if (!r.valid || depth>16) return p;
    double t=.3125;
    for (unsigned j=0;j<3*QFT_L_BURN_WORDS;++j) t=qft_logistic_step(t,j%3==2?r.b:r.a);
    double recent=t,prior=t;
    int ea,eb;
    double ar=qft_logistic_factor_rate(r.a,&ea),br=qft_logistic_factor_rate(r.b,&eb);
    p.multiplier=1.;
    for (unsigned j=0;j<3*depth;++j) {
        unsigned phase=j%3;
        if (!phase) p.word=0;
        p.multiplier*=QFT_L_ABS((phase==2?br:ar)*(1.-2.*t));
        t=qft_logistic_step(t,phase==2?r.b:r.a);
        unsigned right=t>.5;
        p.word=2*p.word+right;p.right_visits+=right;
        if (phase==2) {
            qft_logistic_balance(&p,2*ea+eb);
            p.one_word=QFT_L_ABS(t-recent);
            if (j>=5) p.two_words=QFT_L_ABS(t-prior);
            prior=recent;recent=t;
        }
    }
    p.end=t;
    return p;
}

/* Unroll one AAB word. The same phase is observed after every third iterate.
   At depth zero there are no measured steps and the tangent is the identity. */
QFT_L_INLINE QftLogisticSample qft_logistic_observe(QftLogisticRates r,unsigned depth,unsigned view) {
    QftLogisticSample p={0};
    if (!r.valid || depth>16 || view>QFT_L_ALL) return p;
    double t=.3125;
    for (unsigned k=0;k<QFT_L_BURN_WORDS;++k)
        t=qft_logistic_step(qft_logistic_step(qft_logistic_step(t,r.a),r.a),r.b);
    double previous=t,before_previous=t;
    int ea=0,eb=0;
    double ar=r.a,br=r.b;
    if (view==QFT_L_MULTIPLIER || view==QFT_L_ALL) {
        ar=qft_logistic_factor_rate(r.a,&ea);br=qft_logistic_factor_rate(r.b,&eb);
    }
    p.multiplier=1.;
    for (unsigned k=0;k<depth;++k) {
        double u=qft_logistic_step(t,r.a),v=qft_logistic_step(u,r.a),w=qft_logistic_step(v,r.b);
        if (view==QFT_L_MULTIPLIER || view==QFT_L_ALL) {
            p.multiplier*=QFT_L_ABS(ar*(1.-2.*t));
            p.multiplier*=QFT_L_ABS(ar*(1.-2.*u));
            p.multiplier*=QFT_L_ABS(br*(1.-2.*v));
            qft_logistic_balance(&p,2*ea+eb);
        }
        if (view==QFT_L_RETURN || view==QFT_L_ALL) {
            before_previous=previous;previous=t;
        }
        if (view==QFT_L_ITINERARY || view==QFT_L_ALL) {
            unsigned x=u>.5,y=v>.5,z=w>.5;
            p.word=4*x+2*y+z;p.right_visits+=x+y+z;
        }
        t=w;
    }
    if (view==QFT_L_RETURN || view==QFT_L_ALL) {
        p.one_word=QFT_L_ABS(t-previous);
        if (depth>=2) p.two_words=QFT_L_ABS(t-before_previous);
    }
    p.end=t;
    return p;
}

#undef QFT_L_INLINE
#undef QFT_L_ABS
#undef QFT_L_TRUNC
#undef QFT_L_FINITE
#endif
