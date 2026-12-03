#include "qft_orbit_internal.h"
#include <complex.h>
#include <float.h>
#include <stdio.h>
#include <string.h>

/* Independent reference: unit homogeneous coordinates, no affine chart or
   propagated derivative. Long-double finite differences vary only phase. */
static long double homogeneous(long double complex seed,int depth,long double phase,
                               double linear,double quadratic,long double complex tau) {
    long double complex u=seed,v=1.L,rotation=cosl(phase)+I*sinl(phase);
    for (int step=0;;++step) {
        long double norm=hypotl(cabsl(u),cabsl(v));
        u/=norm;
        v/=norm;
        long double complex uv=u*v;
        long double complex n=uv+tau*(linear*v*v-quadratic*u*u)*.5L;
        long double complex d=v*v-tau*uv;
        if (step==depth) return creall(n*conjl(n)+d*conjl(d))-1.L;
        u=rotation*n;
        v=d;
    }
}

static int close_value(double actual,long double expected,long double tolerance) {
    return isfinite(actual) && isfinite(expected) && fabsl(actual-expected)<=tolerance*(1.L+fabsl(expected));
}

static int compare_oracle(void) {
    int count=0;
    const int depths[]={0,1,3,7,12,16};
    for (int k=0;k<63;++k) {
        double re=((17*k)%61-29)/13., im=((13*k)%59-28)/15.;
        double phase=(k%13-6)*.19,linear=.35+(k%7)*.21,quadratic=.52+(k%5)*.24;
        double tr=.65+(k%8)*.11,ti=(k%2?1.:-1.)*(.04+(k%11)*.047);
        long double complex seed=re+I*(long double)im,tau=tr+I*(long double)ti;
        for (size_t j=0;j<sizeof depths/sizeof *depths;++j) {
            int n=depths[j];
            long double h=1.e-7L;
            long double drift=homogeneous(seed,n,phase,linear,quadratic,tau);
            long double dual=(homogeneous(seed,n,phase-2*h,linear,quadratic,tau)
                            -8*homogeneous(seed,n,phase-h,linear,quadratic,tau)
                            +8*homogeneous(seed,n,phase+h,linear,quadratic,tau)
                            -homogeneous(seed,n,phase+2*h,linear,quadratic,tau))/(12*h);
            QftCriticalResponse p=qft_critical_evaluate_time(re,im,n,phase,linear,quadratic,tr,ti);
            QftCriticalResponse q=qft_critical_evaluate_time(re,-im,n,-phase,linear,quadratic,tr,-ti);
            if (!p.valid || !q.valid || !close_value(p.drift,drift,3.e-10L) ||
                !close_value(p.dual,dual,2.e-7L) || !close_value(q.drift,p.drift,1.e-12L) ||
                !close_value(q.dual,-p.dual,1.e-12L) || (n==0 && p.dual!=0.)) {
                fprintf(stderr,"Complex-time oracle: seed %d depth %d drift %.16g vs %.16Lg, dual %.16g vs %.16Lg\n",
                        k,n,p.drift,drift,p.dual,dual);
                return 0;
            }
            ++count;
        }
    }
    printf("%d complex-duration homogeneous, phase finite-difference and conjugation comparisons passed\n",count);
    return 1;
}

static int same_response(QftCriticalResponse a,QftCriticalResponse b) {
    return a.valid==b.valid && !memcmp(&a.drift,&b.drift,sizeof a.drift) &&
           !memcmp(&a.dual,&b.dual,sizeof a.dual);
}

static int limits(void) {
    for (int d=0;d<=16;++d) {
        QftCriticalResponse unit=qft_critical_evaluate(-.45,1.35,d,.76,.53,1.18);
        if (!same_response(unit,qft_critical_evaluate_time(-.45,1.35,d,.76,.53,1.18,1.,0.))) return 0;
        QftCriticalResponse stopped=qft_critical_evaluate_time(1.,2.,d,.42,.55,1.11,0.,0.);
        if (!stopped.valid || !close_value(stopped.drift,-5.L/6.L,2.e-15L) || stopped.dual!=0.) return 0;
    }
    QftCriticalResponse at_infinity=orbit_time_evaluate((Orbit){{0.,0.},{0.,0.},1},16,
                                                         (Pair){1.,0.},1.,1.,(Pair){0.,0.});
    QftCriticalResponse far=qft_critical_evaluate_time(DBL_MAX,DBL_MAX,12,1.,1.,1.,0.,0.);
    QftCriticalResponse pole=qft_critical_evaluate_time(0.,-1.,1,.78,.25,.75,0.,1.);
    QftCriticalResponse point=qft_critical_evaluate_time(0.,-1.,0,.78,1.,1.,0.,1.);
    QftCriticalResponse near=qft_critical_evaluate_time(0x1p-18,-1.,3,.78,1.,1.,0.,1.);
    QftCriticalResponse selected=qft_critical_evaluate_time(.37,-.81,7,.54,.75,1.2,1.1,.4);
    QftCriticalResponse other=qft_critical_evaluate_time(.37,-.81,7,.54,.75,1.2,1.1,-.4);
    /* A snapshot is independent of all intervening render requests. */
    return at_infinity.valid && at_infinity.drift==-1. && at_infinity.dual==0. &&
           far.valid && far.drift==-1. && far.dual==0. && pole.valid &&
           pole.drift==.375*.375-1. && pole.dual==0. && !point.valid && near.valid &&
           selected.valid && other.valid && selected.drift!=other.drift &&
           same_response(selected,qft_critical_evaluate_time(.37,-.81,7,.54,.75,1.2,1.1,.4)) &&
           !qft_critical_evaluate_time(0.,0.,3,0.,1.,1.,NAN,0.).valid &&
           !qft_critical_evaluate_time(0.,0.,3,0.,1.,1.,0.,INFINITY).valid;
}

int main(void) {
    if (!compare_oracle()) return 1;
    if (!limits()) { fputs("Complex-time zero, identity, pole or replay check failed\n",stderr); return 1; }
    puts("Unit and zero duration, projective pole and base point, and independent snapshot replay passed.");
    return 0;
}
