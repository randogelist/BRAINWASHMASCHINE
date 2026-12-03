#include "qft_regime.h"
#include <float.h>
#include <math.h>
#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { fprintf(stderr,"regime test line %d: %s\n",__LINE__,#condition); return 0; } \
} while (0)

/* Transcendentals here provide an independent oracle for the control math. */
static double anchor(int k) {
    return k<=0 ? ldexp(1.,k-1) : 1.-ldexp(1.,-k-1);
}

static int check_overview(void) {
    QftRegime r;
    for (int sign=-1;sign<=1;sign+=2) {
        double previous=0.;
        for (int k=-8;k<=8;++k) {
            double a=anchor(k),b=anchor(k+1);
            for (int i=0;i<32;++i) {
                double m=1.+i/32., x=sign*ldexp(m,k);
                double expected=a+(b-a)*log2(m);
                CHECK(qft_regime_init(&r,x) && r.value==x && r.octave==k);
                CHECK(fabs(qft_regime_local(&r)-log2(m))<=8*DBL_EPSILON);
                QftProjection ray=qft_regime_project(&r,0);
                QftProjection full=qft_regime_project(&r,1);
                CHECK(!ray.saturated && !full.saturated);
                CHECK(fabs(ray.u-expected)<=4*DBL_EPSILON && ray.u>previous);
                CHECK(fabs(full.u-(.5+sign*.5*expected))<=4*DBL_EPSILON);
                if (i==0) CHECK(ray.u==a && full.u==.5+sign*.5*a);
                CHECK(qft_regime_seek(&r,ray.u,0,sign<0));
                CHECK(fabs(r.value/x-1.)<2e-12);
                CHECK(qft_regime_seek(&r,full.u,1,0));
                CHECK(fabs(r.value/x-1.)<2e-12);
                previous=ray.u;
            }
        }
    }
    return 1;
}

static int check_linear_switch(void) {
    QftRegime r;
    for (int sign=-1;sign<=1;sign+=2) {
        CHECK(qft_regime_init(&r,sign*.1875) && r.octave==-3);
        CHECK(fabs(qft_regime_local(&r)-log2(1.5))<8*DBL_EPSILON);
        CHECK(qft_regime_mode(&r,QFT_LINEAR) && r.value==sign*.1875);
        CHECK(qft_regime_local(&r)==.5);
        for (int i=0;i<=64;++i) {
            double t=i/64.;
            CHECK(qft_regime_edit(&r,t) && r.octave==-3);
            CHECK(r.value==sign*.125*(1.+t) && qft_regime_local(&r)==t);
            double saved=r.value;
            CHECK(qft_regime_mode(&r,QFT_DYADIC) && r.value==saved);
            CHECK(fabs(qft_regime_local(&r)-log2(1.+t))<=8*DBL_EPSILON);
            CHECK(qft_regime_edit(&r,t));
            CHECK(fabs(r.value/(sign*.125)-exp2(t))<=8*DBL_EPSILON);
            saved=r.value;
            CHECK(qft_regime_mode(&r,QFT_LINEAR) && r.value==saved);
        }
        CHECK(qft_regime_init(&r,sign*1.25));
        CHECK(qft_regime_step(&r,1) && r.octave==1 && r.value==sign*2.5);
        CHECK(qft_regime_step(&r,-1) && r.octave==0 && r.value==sign*1.25);
        CHECK(qft_regime_seek(&r,.625,0,sign<0));
        CHECK(fabs(r.value-sign*sqrt(2.))<=8*DBL_EPSILON);
    }
    return 1;
}

static int check_limits(void) {
    QftRegime r;
    CHECK(qft_regime_init(&r,0.) && qft_regime_project(&r,0).u==0.);
    CHECK(qft_regime_project(&r,1).u==.5 && qft_regime_local(&r)==0.);
    CHECK(!qft_regime_edit(&r,.5) && !qft_regime_step(&r,1) && r.value==0.);
    CHECK(qft_regime_seek(&r,.5,1,0) && r.value==0.);
    CHECK(qft_regime_seek(&r,.75,0,1) && r.value==-2.);
    CHECK(qft_regime_seek(&r,0.,0,1) && r.value==0.);
    CHECK(qft_regime_seek(&r,nextafter(1.,0.),0,0) && r.value==0x1p52);
    CHECK(qft_regime_seek(&r,nextafter(1.,0.),1,0) && r.value==0x1p51);
    CHECK(!qft_regime_seek(&r,DBL_TRUE_MIN,1,0) && r.value==0x1p51);

    CHECK(qft_regime_init(&r,-0x1p100) && qft_regime_project(&r,1).u==0x1p-102);
    CHECK(qft_regime_seek(&r,0x1p-102,1,0) && r.value==-0x1p100);
    CHECK(qft_regime_init(&r,DBL_MAX));
    QftProjection p=qft_regime_project(&r,0);
    CHECK(p.saturated && p.u>0. && p.u<1.);
    CHECK(qft_regime_mode(&r,QFT_LINEAR) && r.value==DBL_MAX);
    CHECK(!qft_regime_step(&r,1) && !qft_regime_edit(&r,1.) && r.value==DBL_MAX);
    CHECK(qft_regime_init(&r,DBL_TRUE_MIN) && r.octave==-1074);
    p=qft_regime_project(&r,0);
    CHECK(p.saturated && p.u>0. && p.u<.5);
    p=qft_regime_project(&r,1);
    CHECK(p.saturated && p.u==nextafter(.5,1.));
    CHECK(!qft_regime_step(&r,-1) && r.value==DBL_TRUE_MIN);
    QftRegime tiny;
    CHECK(qft_regime_init(&tiny,3.*DBL_TRUE_MIN));
    CHECK(!qft_regime_step(&tiny,-1) && tiny.value==3.*DBL_TRUE_MIN);
    CHECK(qft_regime_mode(&r,QFT_LINEAR) && qft_regime_edit(&r,0.) && r.value==DBL_TRUE_MIN);
    CHECK(qft_regime_init(&r,-DBL_TRUE_MIN));
    p=qft_regime_project(&r,1);
    CHECK(p.saturated && p.u==nextafter(.5,0.) && r.value==-DBL_TRUE_MIN);
    CHECK(qft_regime_init(&r,-DBL_MAX));
    p=qft_regime_project(&r,1);
    CHECK(p.u>0. && p.u<=0x1p-1025 && r.value==-DBL_MAX);

    CHECK(qft_regime_init(&r,1.5) && qft_regime_mode(&r,QFT_LINEAR));
    CHECK(!qft_regime_init(&r,NAN) && !qft_regime_init(&r,INFINITY) && !qft_regime_init(&r,-INFINITY));
    CHECK(!qft_regime_mode(&r,(QftRegimeMode)57) && !qft_regime_step(&r,0));
    CHECK(!qft_regime_edit(&r,NAN) && !qft_regime_edit(&r,-.01) && !qft_regime_edit(&r,1.01));
    CHECK(!qft_regime_seek(&r,0.,1,0) && !qft_regime_seek(&r,1.,0,0));
    CHECK(!qft_regime_seek(&r,NAN,0,0) && !qft_regime_seek(&r,-.1,0,0));
    CHECK(r.value==1.5 && r.mode==QFT_LINEAR && r.octave==0);
    return 1;
}

int main(void) {
    if (!check_overview() || !check_linear_switch() || !check_limits()) return 1;
    puts("Logarithmic half-lines and signed chart, dyadic anchors, linear handoff, finite limits and invalid edits passed.");
    return 0;
}
