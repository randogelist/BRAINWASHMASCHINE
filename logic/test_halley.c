#include "qft_halley.h"
#include <complex.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int root,steps,admitted,valid;
    long double distance2,correction2;
} Reference;

static void check(int ok,const char *label) {
    if (!ok) { fprintf(stderr,"Halley: %s\n",label);exit(1); }
}

static long double norm2(long double complex z) {
    return creall(z)*creall(z)+cimagl(z)*cimagl(z);
}

/* Differentiate the polynomial in its expanded complex cubic form. This
   oracle uses long double throughout and builds roots directly from inputs. */
static Reference reference(double linear,double quadratic,double tr,double ti,
                           double x,double y,int depth,double c,double s) {
    long double complex roots[]={
        (1.L+linear)/2.L+(tr-1.L)/4.L+I*((long double)ti/4.L),
        -.5L+I*((1.L+quadratic)/2.L),
        -.5L-I*((1.L+quadratic)/2.L)
    };
    long double complex a=-(roots[0]+roots[1]+roots[2]);
    long double complex b=roots[0]*roots[1]+roots[1]*roots[2]+roots[2]*roots[0];
    long double complex constant=-roots[0]*roots[1]*roots[2];
    long double complex w=((long double)x+I*(long double)y)*((long double)c-I*(long double)s);
    Reference result={.valid=1};
    for (;;) {
        result.root=0;result.distance2=norm2(w-roots[0]);
        for (int i=1;i<3;i++) {
            long double d=norm2(w-roots[i]);
            if (d<result.distance2) { result.root=i;result.distance2=d; }
        }
        result.admitted=result.distance2<1.L/256.L;
        if (result.admitted || result.steps==depth) return result;
        long double complex p=((w+a)*w+b)*w+constant;
        long double complex dp=(3.L*w+2.L*a)*w+b;
        long double complex denominator=dp*dp-p*(3.L*w+a);
        if (denominator==0.L) {result.valid=0;return result;}
        long double complex correction=p*dp/denominator;
        w-=correction;
        result.correction2=norm2(correction);
        ++result.steps;
    }
}

static int near(double actual,long double expected) {
    return isfinite(actual) && fabsl(actual-expected)<=3.e-11L*(1.L+fabsl(expected));
}

static void limits(void) {
    QftHalleyMap map=qft_halley_map(0.,1.,1.,0.);
    const double xs[]={.5,-.5,-.5},ys[]={0.,1.,-1.};
    for (int i=0;i<3;i++) {
        QftHalleySample root=qft_halley_evaluate(&map,xs[i],ys[i],16,1.,0.);
        check(root.valid && root.admitted && root.root==i && root.steps==0 &&
              root.distance2==0. && root.correction2==0.,"numbered root is admitted before first step");
        root=qft_halley_evaluate(&map,-ys[i],xs[i],16,0.,1.);
        check(root.valid && root.admitted && root.root==i && root.steps==0 && root.distance2==0.,
              "inverse rotation of a quarter-turned seed");
    }

    QftHalleySample boundary=qft_halley_evaluate(&map,.5625,0.,0,1.,0.);
    check(boundary.valid && boundary.root==0 && !boundary.admitted && boundary.steps==0 &&
          boundary.distance2==1./256. && boundary.correction2==0.,"open admission disk at exact cutoff");
    check(qft_halley_evaluate(&map,nextafter(.5625,0.),0.,0,1.,0.).admitted &&
          !qft_halley_evaluate(&map,nextafter(.5625,1.),0.,0,1.,0.).admitted,
          "adjacent binary64 seeds on opposite sides of admission");
    QftHalleySample step=qft_halley_evaluate(&map,0.,0.,16,1.,0.);
    /* At w=0, P=-5/8, P'=3/4, P''=1, so delta=-15/28. */
    check(step.valid && step.admitted && step.root==0 && step.steps==1 &&
          near(step.distance2,1.L/784.L) && near(step.correction2,225.L/784.L),
          "one exact correction enters disk and ends iteration early");
    QftHalleySample tie=qft_halley_evaluate(&map,-1.5,0.,0,1.,0.);
    check(tie.valid && !tie.admitted && tie.root==1 && tie.distance2==2.,"lower numbered nearest root at a tie");
    QftHalleySample pole=qft_halley_evaluate(&map,-.5,0.,3,1.,0.);
    check(!pole.valid && !pole.admitted && pole.root==0 && pole.steps==0 &&
          pole.distance2==1. && pole.correction2==0.,"exact denominator pole preserves last measurements");
    /* With u=w+1/2, the denominator factors as 2u²(3-4u+3u²). */
    const long double u=1.L/1024.L;
    long double delta=(u-1.L)*(1.L+u*u)*(1.L-2.L*u+3.L*u*u)/(2.L*u*u*(3.L-4.L*u+3.L*u*u));
    QftHalleySample near_pole=qft_halley_evaluate(&map,-.5+(double)u,0.,1,1.,0.);
    check(near_pole.valid && !near_pole.admitted && near_pole.steps==1 &&
          near(near_pole.correction2,delta*delta),"nearby finite correction survives the pole");

    QftHalleyMap stationary_map=qft_halley_map(0.,0.,1.,0.);
    QftHalleySample stationary=qft_halley_evaluate(&stationary_map,0.,0.,16,1.,0.);
    check(stationary.valid && !stationary.admitted && stationary.root==0 && stationary.steps==16 &&
          stationary.distance2==.25 && stationary.correction2==0.,"zero numerator advances a stationary orbit");
    QftHalleySample huge=qft_halley_evaluate(&map,DBL_MAX,0.,2,1.,0.);
    check(huge.valid && !huge.admitted && huge.steps==2 &&
          isinf(huge.distance2) && huge.distance2>0. && isinf(huge.correction2) && huge.correction2>0.,
          "finite large orbit can advance when squared measurements overflow");
    QftHalleyMap invalid_map=map;
    invalid_map.roots[1].im=NAN;
    check(!qft_halley_evaluate(NULL,0.,0.,0,1.,0.).valid &&
          !qft_halley_evaluate(&invalid_map,0.,0.,0,1.,0.).valid &&
          !qft_halley_evaluate(&map,NAN,0.,0,1.,0.).valid &&
          !qft_halley_evaluate(&map,0.,INFINITY,0,1.,0.).valid &&
          !qft_halley_evaluate(&map,0.,0.,-1,1.,0.).valid &&
          !qft_halley_evaluate(&map,0.,0.,17,1.,0.).valid &&
          !qft_halley_evaluate(&map,0.,0.,0,0.,0.).valid &&
          !qft_halley_evaluate(&map,0.,0.,0,NAN,1.).valid,"reject invalid seed, map, depth or rotation");
}

int main(void) {
    limits();
    const int depths[]={0,1,2,4,8,16};
    unsigned captured[3]={0},unresolved=0,comparisons=0;
    for (int k=0;k<97;k++) {
        double x=((43*k)%97-48)/15.,y=((37*k)%89-44)/13.;
        double linear=(k%9)*.25,quadratic=(k%8)*.25;
        double tr=.25+(k%7)*.25,ti=((k%13)-6)*.125,phase=((k%17)-8)*.25;
        double c=cos(phase),s=sin(phase);
        QftHalleyMap map=qft_halley_map(linear,quadratic,tr,ti);
        for (size_t j=0;j<sizeof depths/sizeof *depths;j++) {
            int depth=depths[j];
            Reference expected=reference(linear,quadratic,tr,ti,x,y,depth,c,s);
            QftHalleySample actual=qft_halley_evaluate(&map,x,y,depth,c,s);
            if (!expected.valid || !actual.valid || actual.root!=expected.root || actual.steps!=expected.steps ||
                actual.admitted!=expected.admitted || !near(actual.distance2,expected.distance2) ||
                !near(actual.correction2,expected.correction2)) {
                fprintf(stderr,"Halley seed %d depth %d: root %d/%d steps %d/%d distance %.17g/%.17Lg correction %.17g/%.17Lg\n",
                        k,depth,actual.root,expected.root,actual.steps,expected.steps,actual.distance2,
                        expected.distance2,actual.correction2,expected.correction2);
                return 1;
            }
            if (actual.admitted) ++captured[actual.root]; else ++unresolved;
            ++comparisons;
        }
    }
    check(captured[0] && captured[1] && captured[2] && unresolved,"all root basins and depth-limited outcomes");
    printf("Halley: %u expanded-cubic oracle comparisons, open admission boundary, pole, large and stationary seeds passed.\n",
           comparisons);
    return 0;
}
