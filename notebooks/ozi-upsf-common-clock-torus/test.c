#include "qft_torus_clock.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static QftTorusClockComplex direct_value(unsigned n,unsigned x,double b,double t) {
    QftTorusClockComplex sum={0.0,0.0};
    for (unsigned k=0;k<n;++k) {
        int frequency=k<n/2u?(int)k:(int)k-(int)n;
        int magnitude=frequency<0?-frequency:frequency;
        double angle=2.0*QFT_TORUS_CLOCK_PI*(double)frequency*(double)x/(double)n-
                     t*(double)magnitude;
        double amplitude=exp(-b*(double)magnitude);
        sum.re+=amplitude*cos(angle);
        sum.im+=amplitude*sin(angle);
    }
    return sum;
}

static int close_enough(double actual,double expected,double tolerance) {
    double scale=1.0+fabs(actual)+fabs(expected);
    return fabs(actual-expected)<=tolerance*scale;
}

static int check_closed_form(void) {
    const unsigned sizes[]={8u,10u,16u};
    const double real_times[]={0.0,0.01,0.2,1.3};
    const double imaginary_times[]={0.0,0.17,1.0};
    for (size_t ni=0;ni<sizeof sizes/sizeof sizes[0];++ni) {
        unsigned n=sizes[ni];
        for (size_t bi=0;bi<sizeof real_times/sizeof real_times[0];++bi)
            for (size_t ti=0;ti<sizeof imaginary_times/sizeof imaginary_times[0];++ti)
                for (unsigned x=0;x<n;++x) {
                    QftTorusClockComplex actual=qft_torus_clock_value(
                        n,x,real_times[bi],imaginary_times[ti]);
                    QftTorusClockComplex expected=direct_value(
                        n,x,real_times[bi],imaginary_times[ti]);
                    if (!close_enough(actual.re,expected.re,2.0e-12) ||
                        !close_enough(actual.im,expected.im,2.0e-12)) {
                        fprintf(stderr,
                                "closed form mismatch n=%u x=%u b=%.17g t=%.17g: "
                                "got %.17g%+.17gi expected %.17g%+.17gi\n",
                                n,x,real_times[bi],imaginary_times[ti],
                                actual.re,actual.im,expected.re,expected.im);
                        return 0;
                    }
                }
    }
    return 1;
}

static int check_mass_and_symmetry(void) {
    enum { N=1080 };
    const double times[]={1.0/N,0.01,0.1,0.5,1.0,6.984716320118266};
    for (size_t bi=0;bi<sizeof times/sizeof times[0];++bi) {
        double sum=0.0;
        for (unsigned x=0;x<N;++x) {
            double value=qft_torus_clock_density(N,x,times[bi]);
            if (!(value>=-2.0e-10) || !isfinite(value)) {
                fprintf(stderr,"invalid density at b=%.17g x=%u: %.17g\n",times[bi],x,value);
                return 0;
            }
            sum+=value;
            unsigned reflected=x?N-x:0u;
            double mirror=qft_torus_clock_density(N,reflected,times[bi]);
            if (!close_enough(value,mirror,5.0e-11)) {
                fprintf(stderr,"symmetry mismatch at b=%.17g x=%u\n",times[bi],x);
                return 0;
            }
        }
        if (!close_enough(sum/(double)N,1.0,2.0e-12)) {
            fprintf(stderr,"mass mismatch at b=%.17g: %.17g\n",times[bi],sum/(double)N);
            return 0;
        }
    }
    return 1;
}

static int check_launch_and_schedule(void) {
    enum { N=1080 };
    for (unsigned x=0;x<N;++x) {
        double expected=x?0.0:(double)N;
        if (qft_torus_clock_density(N,x,0.0)!=expected) {
            fprintf(stderr,"delta mismatch at x=%u\n",x);
            return 0;
        }
    }
    double previous=qft_torus_clock_row_time(0,N);
    if (previous!=0.0) return 0;
    for (unsigned row=1;row<N;++row) {
        double current=qft_torus_clock_row_time(row,N);
        if (!(current>previous) || !isfinite(current)) {
            fprintf(stderr,"time schedule failure at row=%u\n",row);
            return 0;
        }
        previous=current;
    }
    if (!close_enough(previous,log((double)N),2.0e-14)) {
        fprintf(stderr,"last time mismatch: %.17g\n",previous);
        return 0;
    }
    return 1;
}

int main(void) {
    if (!check_closed_form() || !check_mass_and_symmetry() || !check_launch_and_schedule())
        return EXIT_FAILURE;
    puts("PASS qft_torus_clock: closed form, mass, symmetry, delta launch, schedule");
    return EXIT_SUCCESS;
}
