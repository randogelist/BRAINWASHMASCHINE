#include "qft_critical_dual.h"
#include <complex.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static const long double threshold=15.L/16.L;
typedef struct {
    long double excess;
    unsigned active;
    int valid;
} Reference;

static void check(int ok,const char *label) {
    if (!ok) { fprintf(stderr,"Forced base: %s\n",label);exit(1); }
}

static int near(double actual,long double expected,long double tolerance) {
    return isfinite(actual) && isfinite(expected) &&
           fabsl(actual-expected)<=tolerance*(1.L+fabsl(expected));
}

/* Independent unit homogeneous lift. Carry the actual forced pair through
   normalization; the public implementation can use any projective chart. */
static Reference reference(long double complex seed,int depth,long double phase,double linear,
                           double quadratic,long double complex tau) {
    long double complex u=seed,v=1.L,rotation=cosl(phase)+I*sinl(phase);
    Reference result={0};
    for (int step=0;step<=depth;++step) {
        long double length=hypotl(cabsl(u),cabsl(v));
        if (length==0.L) return result;
        u/=length;v/=length;
        long double complex a=rotation*(u*v+.5L*tau*(linear*v*v-quadratic*u*u));
        long double complex b=v*v-tau*u*v;
        long double aa=creall(a*conjl(a)),bb=creall(b*conjl(b)),r=aa+bb;
        result.excess=r-threshold;
        if (step==depth) {result.valid=1;break;}
        if (r==0.L) return result;
        long double t=1.L;
        if (r>threshold) {result.active|=1u<<step;t=threshold/r;}
        u=t*t*a;v=t*b;
        long double forced=creall(u*conjl(u)+v*conjl(v));
        check(forced<=threshold+16.L*LDBL_EPSILON && forced<1.L,"post-force radial cap");
        if (r>threshold+32.L*LDBL_EPSILON) check(forced<threshold,"strict cap in active region");
    }
    return result;
}

static void limits(void) {
    for (int n=0;n<=16;++n) {
        QftCriticalResponse origin=qft_forced_evaluate_time(0,0,n,0,0,0,1,0);
        check(origin.valid && origin.drift==1./16. && origin.dual==0.,"axis fixed by force");
        QftCriticalResponse pole=qft_forced_evaluate_time(1,0,n,0,1,1,1,0);
        check(pole.valid && pole.drift==-11./16. && pole.dual==0.,"finite seed reaches projective pole");
        QftCriticalResponse stopped=qft_forced_evaluate_time(.125,0,n,.63,.3,1.8,0,0);
        Reference exact=reference(.125L,n,0,.3,1.8,0);
        check(stopped.valid && near(stopped.drift,exact.excess,3.e-15L) && near(stopped.dual,0.,1.e-14L),
              "zero duration keeps radial feedback active and removes phase dependence");
    }
    QftCriticalResponse raw=qft_forced_evaluate_time(0,0,0,0,2,0,1,0);
    check(raw.valid && raw.drift==17./16. && raw.dual==0.,"terminal excess is measured before forcing");
    /* H=(1,1); the force changes the next ratio from 1 to 15/32.
       The next raw R is 2/(1+(15/32)^2). A uniform rescale gives R=1. */
    QftCriticalResponse next=qft_forced_evaluate_time(0,0,1,0,2,0,1,0);
    check(next.valid && near(next.drift,2048.L/1249.L-threshold,2.e-15L) && next.dual==0.,
          "asymmetric force changes the next projective direction");
    QftCriticalResponse base_point=qft_forced_evaluate_time(1,0,0,.75,0,2,1,0);
    check(base_point.valid && base_point.drift==-(double)threshold && base_point.dual==0.,
          "terminal vanishing raw pair has defined excess");
    check(!qft_forced_evaluate_time(1,0,1,.75,0,2,1,0).valid,"cannot advance vanishing pair");
    QftCriticalResponse far=qft_forced_evaluate_time(DBL_MAX,DBL_MAX,16,.5,1,1,0,0);
    check(far.valid && far.drift==-(double)threshold && near(far.dual,0.,1.e-13L),
          "zero duration at a large finite seed");
    check(!qft_forced_evaluate_time(NAN,0,0,0,1,1,1,0).valid &&
          !qft_forced_evaluate_time(0,INFINITY,0,0,1,1,1,0).valid &&
          !qft_forced_evaluate_time(0,0,-1,0,1,1,1,0).valid &&
          !qft_forced_evaluate_time(0,0,17,0,1,1,1,0).valid &&
          !qft_forced_evaluate_time(0,0,0,NAN,1,1,1,0).valid &&
          !qft_forced_evaluate_time(0,0,0,0,-.01,1,1,0).valid &&
          !qft_forced_evaluate_time(0,0,0,0,1,2.01,1,0).valid &&
          !qft_forced_evaluate_time(0,0,0,0,1,1,NAN,0).valid &&
          !qft_forced_evaluate_time(0,0,0,0,1,1,1,INFINITY).valid,"invalid parameters");
}

static void threshold_tangents(void) {
    /* With z=1, tau=(1+i)/2 and L=B=s, the first kick is inactive
       and has ratio 1+i. R at the next kick is (4+s+5*s*s/8)/9.
       The positive solution (sqrt(3096)-16)/20 has this binary64
       representative on the exact switch. Conjugation swaps the two sides. */
    const double s=0x1.fb69f5615207dp+0;
    const long double h=1.e-6L;
    for (int sign=-1;sign<=1;sign+=2) {
        long double complex tau=.5L+I*(sign*.5L);
        QftCriticalResponse boundary=qft_forced_evaluate_time(1,0,1,0,s,s,.5,sign*.5);
        check(boundary.valid && boundary.drift==0. && fabs(boundary.dual)>.01,
              "binary64 fixture crosses the exact switch with nonzero slope");
        long double f0=reference(1,2,0,s,s,tau).excess;
        long double plus=reference(1,2,h,s,s,tau).excess,plus2=reference(1,2,2*h,s,s,tau).excess;
        long double minus=reference(1,2,-h,s,s,tau).excess,minus2=reference(1,2,-2*h,s,s,tau).excess;
        long double right=(-3*f0+4*plus-plus2)/(2*h),left=(3*f0-4*minus+minus2)/(2*h);
        QftCriticalResponse next=qft_forced_evaluate_time(1,0,2,0,s,s,.5,sign*.5);
        check(fabsl(left-right)>.01L && next.valid && near(next.dual,right,1.e-8L),
              "at the switch the next kick uses the right phase derivative");
    }
}

int main(void) {
    limits();
    threshold_tangents();
    const int depths[]={0,1,2,5,11,16};
    const long double h=1.e-7L;
    unsigned values=0,derivatives=0,mixed=0;
    for (int k=0;k<64;++k) {
        double re=((17*k)%61-29)/13., im=((13*k)%59-28)/15.;
        double phase=(k%13-6)*.19,linear=.35+(k%7)*.21,quadratic=.52+(k%5)*.24;
        double tr=.42+(k%8)*.16,ti=(k%2?1.:-1.)*(.04+(k%11)*.047);
        long double complex seed=re+I*(long double)im,tau=tr+I*(long double)ti;
        for (size_t j=0;j<sizeof depths/sizeof *depths;++j) {
            int n=depths[j];
            Reference base=reference(seed,n,phase,linear,quadratic,tau);
            QftCriticalResponse actual=qft_forced_evaluate_time(re,im,n,phase,linear,quadratic,tr,ti);
            if (!base.valid || !actual.valid || !near(actual.drift,base.excess,2.e-10L)) {
                fprintf(stderr,"Forced excess: seed %d depth %d got %.17g expected %.17Lg\n",k,n,actual.drift,base.excess);
                return 1;
            }
            ++values;
            if (n>1 && base.active!=0 && base.active!=(1u<<n)-1u) ++mixed;
            const int offsets[]={-2,-1,1,2};
            Reference shifted[4];
            int smooth=1;
            for (int i=0;i<4;i++) {
                shifted[i]=reference(seed,n,(long double)phase+offsets[i]*h,linear,quadratic,tau);
                smooth &= shifted[i].valid && shifted[i].active==base.active;
            }
            if (!smooth) continue;
            long double dual=(shifted[0].excess-8.L*shifted[1].excess+
                              8.L*shifted[2].excess-shifted[3].excess)/(12.L*h);
            if (!near(actual.dual,dual,2.e-7L)) {
                fprintf(stderr,"Forced phase derivative: seed %d depth %d got %.17g expected %.17Lg\n",k,n,actual.dual,dual);
                return 1;
            }
            ++derivatives;
        }
    }
    check(mixed>32 && derivatives>350,"active and inactive feedback branches exercised");
    printf("Forced base: %u raw excesses and %u phase derivatives passed, including %u mixed-branch orbits.\n",
           values,derivatives,mixed);
    return 0;
}
