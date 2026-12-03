#include <complex.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "qft_golay.h"

enum { MAX_TERMS=1<<16 };
static long double pp[MAX_TERMS],qq[MAX_TERMS];
static const long double tau=6.283185307179586476925286766559005768394L;

static void check(int ok,const char *label) {
    if (!ok) { fprintf(stderr,"Golay: %s\n",label); exit(1); }
}
static void close_to(long double observed,long double expected,long double tolerance,const char *label) {
    if (!(fabsl(observed-expected)<=tolerance)) {
        fprintf(stderr,"Golay %s: %.17g, expected %.17g\n",label,(double)observed,(double)expected);
        exit(1);
    }
}

/* Build real polynomial coefficients by concatenation. Horner's rule on
   these full coefficient lists is independent of the device phase cascade. */
static unsigned expand(const QftGolayMap *m,unsigned axis,unsigned depth) {
    pp[0]=qq[0]=sqrtl(.5L);
    unsigned length=1;
    for (unsigned j=0;j<depth;++j) {
        QftWave cs=m->mix[(j+axis)&3u];
        for (unsigned i=0;i<length;++i) {
            long double a=pp[i],b=qq[i];
            pp[i]=cs.re*a;        pp[i+length]=cs.im*b;
            qq[i]=cs.im*a;        qq[i+length]=-cs.re*b;
        }
        length*=2;
    }
    return length;
}

static void oracle(const QftGolayMap *m,unsigned axis,double seed,unsigned depth,
                   long double complex *p,long double complex *q) {
    unsigned length=expand(m,axis,depth);
    long double angle=tau*qft_golay_turn(m,axis,seed,depth);
    long double complex z=cosl(angle)+I*sinl(angle);
    *p=0.; *q=0.;
    for (unsigned i=length;i--;) { *p=*p*z+pp[i]; *q=*q*z+qq[i]; }
}

static void classical(void) {
    QftGolayMap m=qft_golay_map(1.,1.,1.,0.,0.,0.);
    for (unsigned depth=0;depth<=12;++depth) {
        unsigned length=expand(&m,0,depth);
        long double expected_abs=1./sqrtl(2.L*length);
        for (unsigned i=0;i<length;++i) {
            unsigned pairs=i&(i>>1),parity=0;
            while (pairs) { pairs&=pairs-1; parity^=1u; }
            long double p=parity?-expected_abs:expected_abs;
            long double q=depth && (i&(length>>1))?-p:p;
            close_to(pp[i],p,4e-15,"binary Rudin-Shapiro signs and magnitudes");
            close_to(qq[i],q,4e-15,"complement signs");
        }
    }
}

static void compare(const QftGolayMap *m,unsigned depth,double sx,double sy) {
    long double complex px,qx,py,qy;
    oracle(m,0,sx,depth,&px,&qx);
    oracle(m,1,sy,depth,&py,&qy);
    QftGolayAxis x=qft_golay_axis(m,0,sx,depth),y=qft_golay_axis(m,1,sy,depth);
    close_to(x.p.re,creall(px),4e-11,"axis polynomial P real");
    close_to(x.p.im,cimagl(px),4e-11,"axis polynomial P imaginary");
    close_to(y.q.re,creall(qy),4e-11,"axis polynomial Q real");
    close_to(y.q.im,cimagl(qy),4e-11,"axis polynomial Q imaginary");
    long double complex a=px*conjl(py)+qx*conjl(qy),b=qx*py-px*qy;
    long double complex visibility=2.L*a*conjl(b);
    QftGolayReadout sample=qft_golay_readout(x,y);
    close_to(sample.overlap,creall(a*conjl(a)),5e-11,"coherent power");
    close_to(sample.split,creall(visibility),5e-11,"analyzer split");
    close_to(sample.quadrature,cimagl(visibility),5e-11,"fringe quadrature");
    double z=2.*sample.overlap-1.;
    close_to(z*z+sample.split*sample.split+sample.quadrature*sample.quadrature,1.,2e-13,
             "pointwise unit Stokes sphere");
}

static long double upper_half_power(const QftGolayMap *m) {
    unsigned length=expand(m,0,5);
    long double power=0.;
    for (unsigned i=length/2;i<length;++i) power+=pp[i]*pp[i];
    return power;
}

int main(void) {
    classical();
    const unsigned depths[]={0,1,2,5,8,11,16};
    for (unsigned preset=0;preset<4;++preset) {
        double g=(double)preset/3.;
        QftGolayMap m=qft_golay_map(2.*g,2.*g,.8,.6,-.6*g,.8*g);
        for (unsigned i=0;i<sizeof depths/sizeof *depths;++i) {
            compare(&m,depths[i],-2.125,.3725);
            compare(&m,depths[i],.2345,-1.617);
        }
    }
    QftGolayMap left=qft_golay_map(1.,1.,1.,0.,-.5,0.);
    QftGolayMap right=qft_golay_map(1.,1.,1.,0.,.5,0.);
    long double first=upper_half_power(&left),last=upper_half_power(&right);
    check(fabsl(first-last)>.05,"time changes spectral power at fixed coordinates");
    printf("PASS Golay: complementary power and full 65536-term evaluations; upper-band power %.6f -> %.6f\n",
           (double)first,(double)last);
    return 0;
}
