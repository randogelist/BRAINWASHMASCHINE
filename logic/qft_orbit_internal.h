#ifndef QFT_ORBIT_INTERNAL_H
#define QFT_ORBIT_INTERNAL_H

#include "qft_critical_dual.h"
#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_ORBIT_INLINE static __attribute__((device)) inline
#define QFT_FINITE(a) __builtin_isfinite(a)
#define QFT_ABS(a) __builtin_fabs(a)
#else
#include <math.h>
#define QFT_ORBIT_INLINE static inline
#define QFT_FINITE(a) isfinite(a)
#define QFT_ABS(a) fabs(a)
#endif

typedef struct { double re, im; } Pair;
typedef struct {
    Pair x, dx;
    int inverted; /* -1 denotes an undefined orbit in a batch tile. */
} Orbit;
typedef struct {
    Pair n, d, dn, dd;
    double norm;
} Lift;

QFT_ORBIT_INLINE int qft_parameters_valid(int depth, double phase, double linear, double quadratic) {
    return depth >= 0 && depth <= QFT_CRITICAL_MAX_DEPTH && QFT_FINITE(phase) &&
           linear >= 0 && linear <= 2 && quadratic >= 0 && quadratic <= 2;
}

QFT_ORBIT_INLINE Pair product(Pair a, Pair b) {
    return (Pair){a.re*b.re - a.im*b.im, a.re*b.im + a.im*b.re};
}

QFT_ORBIT_INLINE double dot(Pair a, Pair b) {
    return a.re*b.re + a.im*b.im;
}

QFT_ORBIT_INLINE Pair quotient(Pair a, Pair b) {
    /* Scale by the larger component. Squaring a very large input seed
       directly would discard its reciprocal when entering the second chart. */
    if (QFT_ABS(b.re) >= QFT_ABS(b.im)) {
        double r = b.im/b.re, scale = 1.0 + r*r;
        double x = a.re/b.re, y = a.im/b.re;
        return (Pair){(x+y*r)/scale, (y-x*r)/scale};
    }
    double r = b.re/b.im, scale = 1.0 + r*r;
    double x = a.re/b.im, y = a.im/b.im;
    return (Pair){(x*r+y)/scale, (y*r-x)/scale};
}

QFT_ORBIT_INLINE Orbit initial_orbit(double re, double im) {
    Orbit o = {{re,im},{0,0},-1};
    if (!QFT_FINITE(re) || !QFT_FINITE(im)) return o;
    o.inverted = QFT_ABS(re)>1 || QFT_ABS(im)>1 || dot(o.x,o.x)>1;
    if (o.inverted) o.x = quotient((Pair){1,0},o.x);
    return o;
}

QFT_ORBIT_INLINE Lift orbit_lift(Orbit o, double linear, double quadratic) {
    Pair x=o.x, dx=o.dx, square=product(x,x);
    Lift h;
    if (o.inverted) {
        /* U=1, V=x.  n=x+L*x*x/2-B/2, d=x*x-x. */
        h.n = (Pair){x.re + 0.5*linear*square.re - 0.5*quadratic,
                     x.im + 0.5*linear*square.im};
        h.d = (Pair){square.re - x.re, square.im - x.im};
        h.dn = product((Pair){1 + linear*x.re, linear*x.im}, dx);
        h.dd = product((Pair){2*x.re - 1, 2*x.im}, dx);
    } else {
        /* U=x, V=1.  n=x+L/2-B*x*x/2, d=1-x. */
        h.n = (Pair){x.re + 0.5*linear - 0.5*quadratic*square.re,
                     x.im - 0.5*quadratic*square.im};
        h.d = (Pair){1 - x.re, -x.im};
        h.dn = product((Pair){1 - quadratic*x.re, -quadratic*x.im}, dx);
        h.dd = (Pair){-dx.re, -dx.im};
    }
    h.norm = dot(h.n,h.n) + dot(h.d,h.d);
    return h;
}

QFT_ORBIT_INLINE int valid_lift(Lift h) {
    return h.norm > 0 && QFT_FINITE(h.norm);
}

QFT_ORBIT_INLINE Orbit advance_orbit(Lift h, Pair rotation) {
    Pair a = product(rotation,h.n);
    Pair da = product(rotation,(Pair){h.dn.re - h.n.im, h.dn.im + h.n.re});
    /* The larger component of the projective pair is the denominator.
       The reciprocal chart represents a pole with the finite coordinate x=0. */
    Orbit o;
    o.inverted = dot(a,a) > dot(h.d,h.d);
    Pair numerator = o.inverted ? h.d : a, denominator = o.inverted ? a : h.d;
    Pair d_numerator = o.inverted ? h.dd : da, d_denominator = o.inverted ? da : h.dd;
    o.x = quotient(numerator,denominator);
    Pair term = product(o.x,d_denominator);
    o.dx = quotient((Pair){d_numerator.re - term.re, d_numerator.im - term.im}, denominator);
    return o;
}

QFT_ORBIT_INLINE QftCriticalResponse orbit_response(Orbit o, Lift h) {
    double scale = 1 + dot(o.x,o.x);
    double radius = h.norm/(scale*scale);
    double d_scale = 2*dot(o.x,o.dx);
    double d_norm = 2*(dot(h.n,h.dn) + dot(h.d,h.dd));
    double dual = d_norm/(scale*scale) - 2*radius*d_scale/scale;
    return (QftCriticalResponse){radius - 1, dual, QFT_FINITE(dual) != 0};
}

/* N=UV+tau*(L*V^2-B*U^2)/2, D=V^2-tau*UV. The seed chart and
   tau stay fixed while differentiating along the common output phase. */
QFT_ORBIT_INLINE Lift orbit_time_lift(Orbit o,double linear,double quadratic,Pair tau) {
    Pair x=o.x,square=product(x,x),tx=product(tau,x);
    Pair drive,n_slope,d_slope;
    Lift h;
    if (o.inverted) {
        drive=(Pair){.5*(linear*square.re-quadratic),.5*linear*square.im};
        h.d=(Pair){square.re-tx.re,square.im-tx.im};
        n_slope=(Pair){1.+linear*tx.re,linear*tx.im};
        d_slope=(Pair){2.*x.re-tau.re,2.*x.im-tau.im};
    } else {
        drive=(Pair){.5*(linear-quadratic*square.re),-.5*quadratic*square.im};
        h.d=(Pair){1.-tx.re,-tx.im};
        n_slope=(Pair){1.-quadratic*tx.re,-quadratic*tx.im};
        d_slope=(Pair){-tau.re,-tau.im};
    }
    Pair kick=product(tau,drive);
    h.n=(Pair){x.re+kick.re,x.im+kick.im};
    h.dn=product(n_slope,o.dx);
    h.dd=product(d_slope,o.dx);
    h.norm=dot(h.n,h.n)+dot(h.d,h.d);
    return h;
}

QFT_ORBIT_INLINE QftCriticalResponse orbit_time_evaluate(Orbit o,int depth,Pair rotation,
                                                         double linear,double quadratic,Pair tau) {
    if (tau.re==0. && tau.im==0.) {
        /* (N,D)=V*(U,V): rotation preserves magnitude. The uncancelled
           normalized lift has radius |V|^2, including its limit at infinity. */
        double mag2=dot(o.x,o.x);
        return (QftCriticalResponse){-(o.inverted?1.:mag2)/(1.+mag2),0.,1};
    }
    for (int step=0;;++step) {
        Lift h=orbit_time_lift(o,linear,quadratic,tau);
        if (!valid_lift(h)) return (QftCriticalResponse){0.,0.,0};
        if (step==depth) return orbit_response(o,h);
        o=advance_orbit(h,rotation);
    }
}

#undef QFT_ABS
#undef QFT_FINITE
#undef QFT_ORBIT_INLINE
#endif
