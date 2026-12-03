#include "qft_qqrh.h"
#include <complex.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static void check(int ok,const char *label) {
    if (!ok) { fprintf(stderr,"QQRH pair: %s\n",label); exit(1); }
}

static void close_to(double actual,long double expected,double tolerance,const char *label) {
    if (!(fabsl(actual-expected)<=tolerance*(1.+fabsl(expected)))) {
        fprintf(stderr,"QQRH pair: %s: %.17g, expected %.17Lg\n",label,actual,expected);
        exit(1);
    }
}

static long double squared(long double complex z) {
    return creall(z)*creall(z)+cimagl(z)*cimagl(z);
}

/* Original w-coordinate polynomial and direct distance to BOTH model
   roots. This implementation never uses the compiled W-plane constants,
   angular half-plane predicate, or the evaluated W trajectory. */
static QftQqrhSample direct(const QftQqrhMap *map,double x,double y,unsigned depth,unsigned view) {
    long double complex g=(long double)map->gain.re+I*(long double)map->gain.im;
    long double complex w=((long double)x+I*(long double)y)/g+map->cutoff[0];
    QftQqrhSample out={0,0,0,0.,0.};
    for (unsigned n=0;n<depth && n<16;++n) {
        unsigned j=n%2,next=1-j;
        w=g*(1.L-2.L*map->cutoff[j]*w+w*w);
        out.steps=n+1;
        out.last2=(double)squared(g*(w-map->cutoff[next]));
        if (view==QFT_QQRH_WEDGE && cabsl(w)>0.L && creall(w)/cabsl(w)>map->cutoff[next]) ++out.visits;
        if (view==QFT_QQRH_ROOT) {
            long double complex alpha=(long double)map->cutoff[next]+I*(long double)map->root_im[next];
            long double distance=fminl(squared(w-alpha),squared(w-conjl(alpha)));
            if (!n || distance<out.closest2) out.closest2=(double)distance;
        }
        if (out.last2>16.) { out.escaped=1; break; }
    }
    return out;
}

static void factor_identity(const QftQqrhMap *map,unsigned j,long double q,long double angle) {
    long double c=map->cutoff[j],x=cosl(angle);
    long double complex z=q*(x+I*sinl(angle));
    long double complex alpha=c+I*(long double)map->root_im[j];
    long double whole=squared(1.L-2.L*c*z+z*z);
    long double source=(1.L-c*c)*(q*q-1.L)*(q*q-1.L)
                       +(2.L*q*x-c*(1.L+q*q))*(2.L*q*x-c*(1.L+q*q));
    close_to((double)whole,source,2e-15,"QQRH conjugate-factor sum of squares");
    close_to((double)squared((1.L-z/alpha)*(1.L-z/conjl(alpha))),source,3e-15,"model conjugate pair");
}

static void check_orbits(const QftQqrhMap *map) {
    const unsigned depths[]={0,1,2,7,16,19};
    for (int ix=-4;ix<=4;++ix) for (int iy=-3;iy<=3;++iy)
        for (unsigned d=0;d<sizeof(depths)/sizeof(*depths);++d)
            for (unsigned view=0;view<3;++view) {
                double x=.375*ix+.03125,y=.46875*iy;
                QftQqrhSample calc=qft_qqrh_evaluate(map,x,y,depths[d],view);
                QftQqrhSample opposite=qft_qqrh_evaluate(map,-x,-y,depths[d],view);
                QftQqrhSample reference=direct(map,x,y,depths[d],view);
                check(calc.escaped==reference.escaped && calc.steps==reference.steps &&
                      calc.visits==reference.visits,"original polynomial escape and wedge counts");
                close_to(calc.last2,reference.last2,2e-9,"terminal W modulus");
                close_to(calc.closest2,reference.closest2,2e-11,"physical w root distance");
                check(calc.steps==opposite.steps && calc.escaped==opposite.escaped &&
                      calc.visits==opposite.visits && calc.closest2==opposite.closest2 &&
                      calc.last2==opposite.last2,"exact reflection of post-step orbit");
                if (!depths[d]) check(!calc.steps && !calc.escaped && !calc.visits &&
                                      calc.closest2==0. && calc.last2==0.,"neutral depth zero");
            }
}

static void strict_wedges(const QftQqrhMap *map) {
    for (unsigned j=0;j<2;++j) {
        /* Rational rays use a common unnormalized denominator. */
        double x=-map->m2_minus_one[j],y=map->twice_m[j];
        check(!qft_qqrh_in_wedge(map,j,0.,0.) && !qft_qqrh_in_wedge(map,j,x,y) &&
              !qft_qqrh_in_wedge(map,j,x,-y),"open wedge excludes origin and both boundary rays");
        check(qft_qqrh_in_wedge(map,j,x+.01,y) && !qft_qqrh_in_wedge(map,j,x-.01,-y),
              "both sides of an angular boundary");
    }
}

int main(void) {
    QftQqrhMap base=qft_qqrh_map(1.,1.,1.,0.,0.,0.);
    check(base.cutoff[0]==-3./5. && base.cutoff[1]==-60./61.,"two named QQRH slopes");
    check(base.root_im[0]==4./5. && base.root_im[1]==11./61.,"conjugate model root directions");
    check_orbits(&base);
    strict_wedges(&base);
    QftQqrhMap zero_slope=qft_qqrh_map(0.,2.,.6,.8,-.8,.6);
    strict_wedges(&zero_slope);
    check_orbits(&zero_slope);
    double constant_bound=0.;
    for (unsigned a=0;a<5;++a) for (unsigned b=0;b<5;++b)
        for (unsigned p=0;p<16;++p) for (unsigned t=0;t<16;++t) {
            QftWave phase=qft_talbot_unit(p/16.),loop=qft_talbot_unit(t/16.);
            QftQqrhMap map=qft_qqrh_map(.5*a,.5*b,phase.re,phase.im,loop.re,loop.im);
            close_to(map.gain.re*map.inverse_gain.re-map.gain.im*map.inverse_gain.im,1.,2e-15,"regular gain chart");
            check(hypot(map.gain.re,map.gain.im)<1. && map.gain.im>.46,"gain remains bounded away from zero");
            for (unsigned j=0;j<2;++j) {
                double k=hypot(map.constant[j].re,map.constant[j].im);
                if (k>constant_bound) constant_bound=k;
                check(k<2.,"common escape radius for both parities");
                factor_identity(&map,j,t/8.,p/3.);
            }
        }
    QftQqrhMap first=qft_qqrh_map(1.,1.,1.,0.,.75,0.),second=qft_qqrh_map(1.,1.,1.,0.,0.,.75);
    for (unsigned j=0;j<2;++j)
        check(fabs(hypot(first.constant[j].re,first.constant[j].im)-
                   hypot(second.constant[j].re,second.constant[j].im))>.01,"clock changes both operator moduli");
    QftQqrhMap phase=qft_qqrh_map(1.,1.,0.,1.,0.,0.);
    check(base.gain.re!=phase.gain.re && base.gain.im!=phase.gain.im,"phase rail works with stationary loop");
    unsigned survived=0,late=0,changed=0;
    enum { N=64 };
    for (unsigned i=0;i<N;++i) for (unsigned j=0;j<N;++j) {
        double x=3.3*((i+.5)/N-.5),y=3.3*((j+.5)/N-.5);
        QftQqrhSample a=qft_qqrh_evaluate(&base,x,y,16,QFT_QQRH_ESCAPE);
        QftQqrhSample b=qft_qqrh_evaluate(&second,x,y,16,QFT_QQRH_ESCAPE);
        survived+=!a.escaped; late+=a.escaped && a.steps>=7; changed+=a.escaped!=b.escaped;
    }
    check(survived>N*N/20 && survived<N*N/4 && late>N*N/20 && changed>N*N/20,"initial boundary and time evolution");
    printf("PASS QQRH pair: %u/%d survive 16 steps, %u late escapes, %u classifications changed; max sampled |K| %.6f\n",
           survived,N*N,late,changed,constant_bound);
    return 0;
}
