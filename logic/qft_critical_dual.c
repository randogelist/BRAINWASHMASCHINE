#include "qft_critical_dual.h"
#include <math.h>

typedef struct { double re, im; } Pair;

static Pair product(Pair a, Pair b) {
    return (Pair){a.re*b.re - a.im*b.im, a.re*b.im + a.im*b.re};
}

static double dot(Pair a, Pair b) {
    return a.re*b.re + a.im*b.im;
}

static Pair quotient(Pair a, Pair b) {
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

QftCriticalResponse qft_critical_evaluate(double seed_re, double seed_im,
                                           int depth, double phase,
                                           double linear, double quadratic) {
    const QftCriticalResponse invalid = {0, 0, 0};
    if (depth < 0 || depth > QFT_CRITICAL_MAX_DEPTH || !isfinite(seed_re) ||
        !isfinite(seed_im) || !isfinite(phase) || !(linear >= 0 && linear <= 2) ||
        !(quadratic >= 0 && quadratic <= 2))
        return invalid;

    Pair x = {seed_re, seed_im}, dx = {0, 0};
    int inverted = fabs(x.re) > 1 || fabs(x.im) > 1 || dot(x,x) > 1;
    if (inverted) x = quotient((Pair){1,0}, x);
    const Pair rotation = {cos(phase), sin(phase)};

    for (int step = 0; ; ++step) {
        Pair square = product(x,x);
        Pair n, d, dn, dd;
        if (inverted) {
            /* U=1, V=x.  n=x+L*x*x/2-B/2, d=x*x-x. */
            n = (Pair){x.re + 0.5*linear*square.re - 0.5*quadratic,
                       x.im + 0.5*linear*square.im};
            d = (Pair){square.re - x.re, square.im - x.im};
            dn = product((Pair){1 + linear*x.re, linear*x.im}, dx);
            dd = product((Pair){2*x.re - 1, 2*x.im}, dx);
        } else {
            /* U=x, V=1.  n=x+L/2-B*x*x/2, d=1-x. */
            n = (Pair){x.re + 0.5*linear - 0.5*quadratic*square.re,
                       x.im - 0.5*quadratic*square.im};
            d = (Pair){1 - x.re, -x.im};
            dn = product((Pair){1 - quadratic*x.re, -quadratic*x.im}, dx);
            dd = (Pair){-dx.re, -dx.im};
        }

        double lift_norm = dot(n,n) + dot(d,d);
        if (!(lift_norm > 0) || !isfinite(lift_norm)) return invalid;
        if (step == depth) {
            double scale = 1 + dot(x,x);
            double radius = lift_norm/(scale*scale);
            double d_scale = 2*dot(x,dx);
            double d_norm = 2*(dot(n,dn) + dot(d,dd));
            double dual = d_norm/(scale*scale) - 2*radius*d_scale/scale;
            return (QftCriticalResponse){radius - 1, dual, isfinite(dual) != 0};
        }

        Pair a = product(rotation,n);
        Pair da = product(rotation,(Pair){dn.re - n.im, dn.im + n.re});
        /* Divide by the larger component of the projective pair. The inverse
           chart represents a pole with the finite coordinate x=0. */
        inverted = dot(a,a) > dot(d,d);
        Pair numerator = inverted ? d : a, denominator = inverted ? a : d;
        Pair d_numerator = inverted ? dd : da, d_denominator = inverted ? da : dd;
        x = quotient(numerator,denominator);
        Pair term = product(x,d_denominator);
        dx = quotient((Pair){d_numerator.re - term.re, d_numerator.im - term.im}, denominator);
    }
}
