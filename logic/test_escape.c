#include "qft_escape.h"
#include <complex.h>
#include <float.h>
#include <stdio.h>
#include <stdlib.h>

static void check(int ok,const char *label) {
    if (!ok) {fprintf(stderr,"Escape: %s\n",label);exit(1);}
}

static int near(double actual,long double expected) {
    return isfinite(actual) && fabsl(actual-expected)<3.e-10L*(1.L+fabsl(expected));
}

/* Independent direct iterations in C long-double complex arithmetic. */
typedef struct { int label,steps,resolved; long double strength,detail; } Oracle;
static Oracle reference(unsigned id,double l,double b,double tr,double ti,double x,double y,
                        int depth,double cosine,double sine) {
    long double complex c;
    long double memory=0.;
    if (id==4) c=(-.125L+.25L*(l-1.L)+.125L*tr)+I*(.75L+.125L*(b-1.L)+.125L*ti);
    else if (id==5) c=(.03125L+.015625L*(l-1.L)+.0078125L*tr)+I*(.03125L*(b-1.L)+.015625L*ti);
    else {
        c=(.5625L+.125L*(l-1.L)+.125L*tr)+I*.125L*ti;
        memory=-.5L+.25L*(b-1.L);
    }
    long double complex w=.625L*(x+I*(long double)y)*(cosine-I*(long double)sine),previous=0.L;
    Oracle r={0};
    for (;;) {
        long double radius=cabsl(w);
        long double ring=1.L/(1.L+4.L*fabsl(radius*radius-1.L));
        if (ring>r.detail) r.detail=ring;
        if (id==5 && w==0.L) {r.resolved=1;r.label=4;r.strength=1.L;return r;}
        r.resolved=radius>4.L && (id!=6 || radius>=cabsl(previous));
        if (r.resolved || r.steps==depth) {
            long double re=creall(w),im=cimagl(w);
            r.label=re>=0.L ? (im>=0.L?0:3) : (im>=0.L?1:2);
            r.strength=radius*radius/(4.L+radius*radius);
            return r;
        }
        long double complex next;
        if (id==4) next=w*w+c;
        else if (id==5) {
            long double complex cube=w*w*w;
            next=cube+c/cube;
        } else next=w*w+c+memory*previous;
        previous=w;w=next;++r.steps;
    }
}

static void compare_oracles(void) {
    const int depths[]={0,1,2,4,8,16};
    for (unsigned id=4;id<=6;++id) {
        unsigned count=0,escaped=0,bounded=0;
        for (int k=0;k<131;++k) {
            double x=((19*k)%131-63.5)/22.,y=((31*k)%127-61.5)/25.;
            double l=(k%9)*.25,b=(k%8)*.25,tr=(k%11-5)*.11,ti=(k%7-3)*.17;
            double phase=(k%17-8)*.19,cosine=cos(phase),sine=sin(phase);
            QftFieldMap map=qft_field_map(id,l,b,tr,ti);
            for (size_t j=0;j<sizeof depths/sizeof *depths;++j) {
                Oracle r=reference(id,l,b,tr,ti,x,y,depths[j],cosine,sine);
                QftFieldSample s=qft_escape_evaluate(&map,id,x,y,depths[j],cosine,sine);
                if (!s.valid || s.resolved!=r.resolved || s.steps!=r.steps || s.label!=r.label ||
                    !near(s.strength,r.strength) || !near(s.detail,r.detail)) {
                    fprintf(stderr,"Escape oracle: id %u seed %d depth %d labels %d/%d steps %d/%d strength %.15g/%.15Lg detail %.15g/%.15Lg\n",
                            id,k,depths[j],s.label,r.label,s.steps,r.steps,s.strength,r.strength,s.detail,r.detail);
                    exit(1);
                }
                check(s.strength>=0. && s.strength<=1. && s.detail>=0. && s.detail<=1.,"normalized measurements");
                ++count;
                if (r.resolved) ++escaped; else ++bounded;
            }
        }
        check(escaped && bounded,"both resolved and depth-limited cases");
        printf("Escape base %u: %u long-double orbit comparisons (%u resolved).\n",id,count,escaped);
    }
}

static void limits(void) {
    QftFieldMap m={{1.,0.},-.5};
    QftFieldSample s=qft_escape_evaluate(&m,4,0.,0.,16,1.,0.);
    check(s.valid && s.steps==3 && s.resolved && s.detail==1. && near(s.strength,25.L/29.L),
          "running unit-circle trap retains an intermediate visit");
    for (unsigned id=4;id<=6;++id) {
        s=qft_escape_evaluate(&m,id,6.4,0.,0,1.,0.);
        check(s.valid && !s.resolved && !s.steps && s.strength==.8,"open escape circle, zero depth");
        s=qft_escape_evaluate(&m,id,nextafter(6.4,INFINITY),0.,0,1.,0.);
        check(s.valid && s.resolved && !s.steps,"initial exit immediately above radius four");
        s=qft_escape_evaluate(&m,id,DBL_MAX,DBL_MAX,16,.6,.8);
        check(s.valid && s.resolved && !s.steps && s.label==3 && s.strength==1. && s.detail==0.,
              "rotated extreme finite seed");
    }
    s=qft_escape_evaluate(&m,5,0.,-0.,0,1.,0.);
    check(s.resolved && s.valid && s.label==4 && !s.steps && s.strength==1. && s.detail==.2,
          "exact initial pole");
    m.c.re=-0x1p-18*15625.; /* -(5/8)^6: w0=5/8 lands on the pole. */
    s=qft_escape_evaluate(&m,5,1.,0.,1,1.,0.);
    check(s.valid && s.label==4 && s.resolved && s.steps==1,"one successful advance to a pole");
    m.c.re=1.;
    s=qft_escape_evaluate(&m,5,DBL_TRUE_MIN,0.,1,0x1.6a09e667f3bcdp-1,0x1.6a09e667f3bcdp-1);
    check(s.valid && s.resolved && s.steps==1 && s.label==1 && s.strength==1.,
          "subnormal nonzero seed escapes with its reciprocal direction");
    m.c.re=DBL_TRUE_MIN;
    s=qft_escape_evaluate(&m,5,0x1p-350,0.,1,1.,0.);
    long double next=0x1p-24L/(.625L*.625L*.625L);
    long double tiny_strength=next*next/(4.L+next*next);
    check(s.valid && !s.resolved && s.steps==1 && fabsl(s.strength/tiny_strength-1.L)<2.e-15L,
          "subnormal coefficient retains finite nonzero reciprocal");

    m.c.re=.0625;
    QftFieldSample memory=qft_escape_evaluate(&m,6,1.,0.,2,1.,0.);
    QftFieldSample julia=qft_escape_evaluate(&m,4,1.,0.,2,1.,0.);
    check(memory.valid && memory.steps==2 && memory.label==1 && julia.label==0,
          "Phoenix uses the prior iterate on its second update");
    QftFieldSample plus=qft_escape_evaluate(&m,5,.9,.7,5,1.,0.);
    QftFieldSample minus=qft_escape_evaluate(&m,5,-.9,-.7,5,1.,0.);
    check(plus.valid && minus.valid && plus.steps==minus.steps && plus.detail==minus.detail &&
          plus.strength==minus.strength && minus.label==(plus.label+2)%4,"odd symmetry of McMullen map");
    for (unsigned id=4;id<=6;++id) {
        m.c.im=.1875;
        plus=qft_escape_evaluate(&m,id,.375,.8125,4,.6,.8);
        m.c.im=-.1875;
        minus=qft_escape_evaluate(&m,id,.375,-.8125,4,.6,-.8);
        check(plus.valid && minus.valid && plus.steps==minus.steps && plus.resolved==minus.resolved &&
              plus.detail==minus.detail && plus.strength==minus.strength && plus.label+minus.label==3,
              "complex conjugation symmetry of orbit, exit and ring trap");
    }
    m.c=(QftHalleyComplex){0.,0.};
    check(!qft_escape_evaluate(&m,5,0.,0.,0,1.,0.).valid,"nonzero pole coefficient required");
    check(!qft_escape_evaluate(NULL,4,0.,0.,0,1.,0.).valid &&
          !qft_escape_evaluate(&m,3,0.,0.,0,1.,0.).valid &&
          !qft_escape_evaluate(&m,4,INFINITY,0.,0,1.,0.).valid &&
          !qft_escape_evaluate(&m,4,0.,0.,17,1.,0.).valid &&
          !qft_escape_evaluate(&m,4,0.,0.,-1,1.,0.).valid &&
          !qft_escape_evaluate(&m,4,0.,0.,0,0.,0.).valid,"invalid input rejected");
}

int main(void) {
    compare_oracles(); limits();
    puts("Escape bounds, symmetry, memory, poles, depth and subnormal checks passed.");
    return 0;
}
