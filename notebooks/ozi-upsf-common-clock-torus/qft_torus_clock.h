#ifndef QFT_TORUS_CLOCK_H
#define QFT_TORUS_CLOCK_H

#include <math.h>
#include <stddef.h>

#define QFT_TORUS_CLOCK_PI 3.141592653589793238462643383279502884

typedef struct {
    double re;
    double im;
} QftTorusClockComplex;

static inline QftTorusClockComplex qft_torus_clock_add(QftTorusClockComplex a,
                                                        QftTorusClockComplex b) {
    QftTorusClockComplex r={a.re+b.re,a.im+b.im};
    return r;
}

static inline QftTorusClockComplex qft_torus_clock_sub(QftTorusClockComplex a,
                                                        QftTorusClockComplex b) {
    QftTorusClockComplex r={a.re-b.re,a.im-b.im};
    return r;
}

static inline QftTorusClockComplex qft_torus_clock_mul(QftTorusClockComplex a,
                                                        QftTorusClockComplex b) {
    QftTorusClockComplex r={a.re*b.re-a.im*b.im,a.re*b.im+a.im*b.re};
    return r;
}

static inline QftTorusClockComplex qft_torus_clock_scale(QftTorusClockComplex a,double s) {
    QftTorusClockComplex r={a.re*s,a.im*s};
    return r;
}

static inline QftTorusClockComplex qft_torus_clock_pow(QftTorusClockComplex z,unsigned exponent) {
    QftTorusClockComplex result={1.0,0.0};
    while (exponent) {
        if (exponent&1u) result=qft_torus_clock_mul(result,z);
        exponent>>=1u;
        if (exponent) z=qft_torus_clock_mul(z,z);
    }
    return result;
}

/* Return z + z^2 + ... + z^terms. The recurrence branch avoids loss of
   significance when z is too close to one for the quotient formula. */
static inline QftTorusClockComplex qft_torus_clock_geometric(QftTorusClockComplex z,
                                                              unsigned terms) {
    QftTorusClockComplex zero={0.0,0.0};
    if (!terms) return zero;
    QftTorusClockComplex one_minus_z={1.0-z.re,-z.im};
    double denominator=one_minus_z.re*one_minus_z.re+one_minus_z.im*one_minus_z.im;
    if (denominator<1.0e-20) {
        QftTorusClockComplex sum=zero,power={1.0,0.0};
        for (unsigned k=0;k<terms;++k) {
            power=qft_torus_clock_mul(power,z);
            sum=qft_torus_clock_add(sum,power);
        }
        return sum;
    }
    QftTorusClockComplex z_to_terms=qft_torus_clock_pow(z,terms);
    QftTorusClockComplex numerator=qft_torus_clock_mul(
        z,qft_torus_clock_sub((QftTorusClockComplex){1.0,0.0},z_to_terms));
    QftTorusClockComplex result={
        (numerator.re*one_minus_z.re+numerator.im*one_minus_z.im)/denominator,
        (numerator.im*one_minus_z.re-numerator.re*one_minus_z.im)/denominator
    };
    return result;
}

/* Exact finite cyclic compression of exp(-(b+i t)|D|) delta_0.

   The even-N frequency set matches an N-point DFT:
       0,1,...,N/2-1,-N/2,...,-1.

   The value is evaluated with two finite geometric sums, not an FFT and not
   numerical integration. */
static inline QftTorusClockComplex qft_torus_clock_value(unsigned n,unsigned x,
                                                          double b,double t) {
    QftTorusClockComplex invalid={NAN,NAN};
    if (n<2u || (n&1u) || x>=n || !isfinite(b) || b<0.0 || !isfinite(t)) return invalid;
    if (b==0.0 && t==0.0) {
        QftTorusClockComplex delta={x?0.0:(double)n,0.0};
        return delta;
    }

    unsigned half=n/2u;
    double theta=2.0*QFT_TORUS_CLOCK_PI*(double)x/(double)n;
    double radius=exp(-b);
    QftTorusClockComplex q={radius*cos(t),-radius*sin(t)};
    QftTorusClockComplex phase_plus={cos(theta),sin(theta)};
    QftTorusClockComplex phase_minus={phase_plus.re,-phase_plus.im};
    QftTorusClockComplex positive=qft_torus_clock_mul(q,phase_plus);
    QftTorusClockComplex negative=qft_torus_clock_mul(q,phase_minus);
    QftTorusClockComplex sum={1.0,0.0};

    sum=qft_torus_clock_add(sum,qft_torus_clock_geometric(positive,half-1u));
    sum=qft_torus_clock_add(sum,qft_torus_clock_geometric(negative,half-1u));

    QftTorusClockComplex nyquist=qft_torus_clock_pow(q,half);
    if (x&1u) nyquist=qft_torus_clock_scale(nyquist,-1.0);
    return qft_torus_clock_add(sum,nyquist);
}

static inline double qft_torus_clock_density(unsigned n,unsigned x,double b) {
    return qft_torus_clock_value(n,x,b,0.0).re;
}

/* Row zero is the exact delta state. Later rows are logarithmically spaced
   from 1/N to log(N), which resolves both the singular launch and the Haar
   limit on one square raster. */
static inline double qft_torus_clock_row_time(unsigned row,unsigned n) {
    if (!row) return 0.0;
    if (n<=2u) return log((double)n);
    double minimum=1.0/(double)n;
    double maximum=log((double)n);
    double s=(double)(row-1u)/(double)(n-2u);
    return minimum*pow(maximum/minimum,s);
}

static inline double qft_torus_clock_display(double density,unsigned n) {
    if (!(density>0.0)) return 0.0;
    double value=log1p(density)/log1p((double)n);
    if (value<0.0) return 0.0;
    if (value>1.0) return 1.0;
    return value;
}

#endif
