#ifndef QFT_ORBIT_INTERNAL_H
#define QFT_ORBIT_INTERNAL_H

#include "qft_critical_dual.h"
#include <math.h>

typedef struct { double re, im; } Pair;
typedef struct {
    Pair x, dx;
    int inverted; /* -1 denotes an undefined orbit in a batch tile. */
} Orbit;
typedef struct {
    Pair n, d, dn, dd;
    double norm;
} Lift;

static inline int qft_parameters_valid(int depth, double phase, double linear, double quadratic) {
    return depth >= 0 && depth <= QFT_CRITICAL_MAX_DEPTH && isfinite(phase) &&
           linear >= 0 && linear <= 2 && quadratic >= 0 && quadratic <= 2;
}

static inline Pair product(Pair a, Pair b) {
    return (Pair){a.re*b.re - a.im*b.im, a.re*b.im + a.im*b.re};
}

static inline double dot(Pair a, Pair b) {
    return a.re*b.re + a.im*b.im;
}

static inline Pair quotient(Pair a, Pair b) {
    /* Scale by the larger component. Squaring a very large input seed
       directly would discard its reciprocal when entering the second chart. */
    if (fabs(b.re) >= fabs(b.im)) {
        double r = b.im/b.re, scale = 1.0 + r*r;
        double x = a.re/b.re, y = a.im/b.re;
        return (Pair){(x+y*r)/scale, (y-x*r)/scale};
    }
    double r = b.re/b.im, scale = 1.0 + r*r;
    double x = a.re/b.im, y = a.im/b.im;
    return (Pair){(x*r+y)/scale, (y*r-x)/scale};
}

static inline Orbit initial_orbit(double re, double im) {
    Orbit o = {{re,im},{0,0},-1};
    if (!isfinite(re) || !isfinite(im)) return o;
    o.inverted = fabs(re)>1 || fabs(im)>1 || dot(o.x,o.x)>1;
    if (o.inverted) o.x = quotient((Pair){1,0},o.x);
    return o;
}

static inline Lift orbit_lift(Orbit o, double linear, double quadratic) {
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

static inline int valid_lift(Lift h) {
    return h.norm > 0 && isfinite(h.norm);
}

static inline Orbit advance_orbit(Lift h, Pair rotation) {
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

static inline QftCriticalResponse orbit_response(Orbit o, Lift h) {
    double scale = 1 + dot(o.x,o.x);
    double radius = h.norm/(scale*scale);
    double d_scale = 2*dot(o.x,o.dx);
    double d_norm = 2*(dot(h.n,h.dn) + dot(h.d,h.dd));
    double dual = d_norm/(scale*scale) - 2*radius*d_scale/scale;
    return (QftCriticalResponse){radius - 1, dual, isfinite(dual) != 0};
}

#endif
