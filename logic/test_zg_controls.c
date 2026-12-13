/* Geometry tests run without a renderer. Compare the actual endpoints of
   every primitive, independently of palette, viewport and slider mapping. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "qft_generators.h"

static ZgTable source,snapshot,tuned;
static unsigned kind,depth,control,primitive;
static const char *stage;

#define CHECK(test) do { if (!(test)) { \
    fprintf(stderr,"FAIL %s kind=%u depth=%u control=%u primitive=%u line=%d: %s\n", \
            stage,kind,depth,control,primitive,__LINE__,#test); \
    exit(EXIT_FAILURE); \
} } while (0)

static ZgParameters test_replace(ZgParameters p,unsigned axis,double value) {
    switch (axis) {
    case 0: p.phase=value; break;
    case 1: p.ratio=value; break;
    case 2: p.shape=value; break;
    default: p.extent=value; break;
    }
    return p;
}

static unsigned test_count(void) {
    unsigned n=zg_count(kind,depth,6);
    CHECK(n>0 && n<=ZG_SAMPLES);
    return n;
}

static void test_apply(ZgParameters p) {
    CHECK(zg_tune(&tuned,&source,kind,depth,p));
}

static ZgEdge test_edge(unsigned i) {
    ZgEdge e=zg_edge(&tuned,kind,depth,i);
    CHECK(isfinite(e.a.x) && isfinite(e.a.y) && isfinite(e.b.x) && isfinite(e.b.y));
    return e;
}

static void test_neutral(ZgParameters neutral) {
    test_apply(neutral);
    unsigned n=zg_count(kind,depth,6);
    CHECK(n>0 && n<=ZG_SAMPLES*ZG_REFINEMENT);
    for (primitive=0;primitive<n;++primitive) {
        ZgEdge a=zg_edge(&snapshot,kind,depth,primitive),b=test_edge(primitive);
        CHECK(a.a.x==b.a.x && a.a.y==b.a.y && a.b.x==b.b.x && a.b.y==b.b.y);
        CHECK(a.level==b.level && a.sign==b.sign);
    }
}

/* A rigid motion or uniform zoom leaves all these distances unchanged
   after normalization. The anchor is an actual point even for entry 14. */
static double test_distance2(ArchiveZ a,ArchiveZ b) {
    double x=a.x-b.x,y=a.y-b.y;
    return x*x+y*y;
}

typedef struct {
    double squared[2*ZG_SAMPLES],scale;
} TestDistances;

static TestDistances baseline,changed;

static void test_measure(TestDistances *out) {
    unsigned n=test_count();
    ArchiveZ origin=test_edge(0).b;
    out->scale=0.;
    for (primitive=0;primitive<n;++primitive) {
        ZgEdge e=test_edge(primitive);
        double a=test_distance2(e.a,origin),b=test_distance2(e.b,origin);
        out->squared[2*primitive]=a;
        out->squared[2*primitive+1]=b;
        out->scale=fmax(out->scale,fmax(a,b));
    }
    CHECK(out->scale>0. && isfinite(out->scale));
}

static double test_change(void) {
    test_measure(&changed);
    double max_delta=0.;
    unsigned n=test_count();
    for (unsigned i=0;i<2*n;++i) {
        double a=baseline.squared[i]/baseline.scale;
        double b=changed.squared[i]/changed.scale;
        max_delta=fmax(max_delta,fabs(a-b));
    }
    return max_delta;
}

/* Check one primitive independently for every edit. For a tree use the
   prefix (+,-), allowing direct evaluation of both phase multipliers at
   small integers. For the concentric family use layer 3 rather than 0. */
static void test_formula(ZgParameters p) {
    const long double pi=acosl(-1.L),q=p.ratio,u=p.shape,w=p.extent,b=p.phase;
    const long double d1=snapshot.defect[1],d2=snapshot.defect[2];
    long double x=0.,y=0.;
    primitive=4;
    if (kind==ZG_WREATH) {
        primitive=1023;
        long double t=2*pi*(primitive+1)/ZG_SAMPLES,r=w;
        for (unsigned j=0;j<depth;++j) {
            long double a=ldexpl(snapshot.defect[j+1],2*j+3);
            r+=u*powl(q,j)*a*cosl((6u<<j)*t+j*b);
        }
        x=r*cosl(t); y=r*sinl(t);
    } else if (kind==ZG_BERNOULLI) {
        primitive=0x165u;
        for (unsigned j=0;j<depth;++j) {
            int sign=(primitive>>(depth-1-j))&1u ? 1 : -1;
            long double a=2*pi*snapshot.defect[j+1]*u+j*b;
            long double weight=sign*(j ? powl(q,j) : w);
            x+=weight*cosl(a); y+=weight*sinl(a);
        }
    } else if (kind==ZG_MOBIUS) {
        long double a=.5L*d1*u,c=.5L*d2*u;
        long double outer=(pi/7+pi*d1/5)*w+b,inner=(pi/7+pi*d2/5)*w+b;
        /* q exp(i outer) (a - qc exp(-i inner)) / (1 - aqc exp(-i inner)) */
        long double re=-q*c*cosl(inner),im=q*c*sinl(inner);
        long double dx=1+a*re,dy=a*im,norm=dx*dx+dy*dy;
        long double rx=((a+re)*dx+im*dy)/norm,ry=im*(1-a*a)/norm;
        x=q*(rx*cosl(outer)-ry*sinl(outer));
        y=q*(rx*sinl(outer)+ry*cosl(outer));
    } else if (kind==ZG_COMMUTATOR) {
        long double a=pi/7+pi*d1/5+b;
        x=w*d1-q*u*d2*cosl(a);
        y=-q*u*d2*sinl(a);
    } else {
        long double a=pi/7+pi*d1/5+b,c=pi/7+pi*d2/5+b;
        long double r=w,l1=1,l2=q,drift1=0,drift2=0;
        if (kind==ZG_TREE || kind==ZG_CRYSTAL) {
            a=pi/7+pi*d1*u/5+b;
            c=pi/7+pi*d2*u/5+b;
        } else if (kind==ZG_GRADED || kind==ZG_PRIME || kind==ZG_RESONANCE) {
            long double f1=d1,f2=4*d2;
            if (kind==ZG_PRIME) {f1=2*d1; f2=9*d2;}
            if (kind==ZG_RESONANCE) {f1=27*(d1-1.L/8); f2=243*(d2-1.L/32);}
            a=pi/7+pi*u*sinl(2*pi*f1+b)/5;
            c=pi/7+pi*u*sinl(2*pi*f2+b)/5;
        } else if (kind==ZG_HANKEL) {
            /* First two N=9 angles from the extended-precision audit. */
            a=0x1.8ee189b572630p+2*u+b;
            c=0x1.9e21022ab8a7dp-5*u+b;
        } else if (kind==ZG_SPIRAL) {
            drift1=pi*8*d1*u/11;
            drift2=pi*32*d2*u/11;
        } else if (kind==ZG_EULER) {
            l1=powl(1+d1,-u);
            l2=q*powl((1+d1)*(1+d2),-u);
        }
        if (kind==ZG_CONCENTRIC || kind==ZG_CRYSTAL) r=.55L;
        x=r+l1*cosl(a+drift1)+l2*cosl(a-c+drift1+drift2);
        y=l1*sinl(a+drift1)+l2*sinl(a-c+drift1+drift2);
        if (kind==ZG_CRYSTAL) {x/=w; y*=w;}
        if (kind==ZG_CONCENTRIC) {
            primitive+=3*6*((2u<<depth)-2u);
            long double angle=6*pi*d2*u,scale=w*w*w,old=x;
            x=scale*(old*cosl(angle)-y*sinl(angle));
            y=scale*(old*sinl(angle)+y*cosl(angle));
        }
    }
    ArchiveZ actual=test_edge(primitive).b;
    CHECK(hypotl(actual.x-x,actual.y-y)<2e-12L);
}

static void test_kind(void) {
    unsigned id=QFT_BASE_ZG_TREE+kind;
    ZgLimits limits=zg_limits(id);
    ZgRange range[]={limits.phase,limits.ratio,limits.shape,limits.extent};
    ZgParameters neutral={limits.phase.initial,limits.ratio.initial,
                          limits.shape.initial,limits.extent.initial};
    stage="ranges";
    CHECK(neutral.phase==0. && neutral.ratio==.695 && neutral.shape==1.);
    for (control=0;control<4;++control) {
        ZgRange r=range[control];
        CHECK(r.name && *r.name && isfinite(r.lo) && isfinite(r.hi));
        CHECK(r.lo<r.initial && r.initial<r.hi);
    }
    CHECK(!zg_tune(&tuned,&source,kind,0,neutral));
    CHECK(!zg_tune(&tuned,&source,kind,ZG_DEPTH+1,neutral));
    stage="neutral";
    for (depth=1;depth<=ZG_DEPTH;++depth) test_neutral(neutral);
    depth=9;
    test_apply(neutral);
    test_measure(&baseline);
    double changes[4];
    for (control=0;control<4;++control) {
        ZgRange r=range[control];
        stage="reject invalid input";
        const double bad[]={nextafter(r.lo,-INFINITY),nextafter(r.hi,INFINITY),
                            -INFINITY,INFINITY,NAN};
        for (unsigned i=0;i<sizeof bad/sizeof *bad;++i)
            CHECK(!zg_tune(&tuned,&source,kind,depth,test_replace(neutral,control,bad[i])));

        stage="one control";
        /* An interior setting avoids equivalent phase endpoints. */
        double value=r.initial+.4375*(r.hi-r.initial);
        ZgParameters p=test_replace(neutral,control,value);
        test_apply(p);
        changes[control]=test_change();
        CHECK(changes[control]>1e-8);
        test_formula(p);
        stage="restore after edit";
        test_neutral(neutral);
    }

    stage="extreme settings";
    for (unsigned mask=0;mask<16;++mask) {
        ZgParameters p=neutral;
        for (control=0;control<4;++control)
            p=test_replace(p,control,(mask>>control)&1u ? range[control].hi : range[control].lo);
        test_apply(p);
        unsigned n=test_count();
        for (primitive=0;primitive<n;++primitive) (void)test_edge(primitive);
        test_formula(p);
    }
    stage="restore after extremes";
    test_neutral(neutral);
    CHECK(memcmp(&source,&snapshot,sizeof source)==0);
    printf("kind=%u max changes in normalized squared distances "
           "phase=%.6g ratio=%.6g shape=%.6g extent=%.6g\n",
           kind,changes[0],changes[1],changes[2],changes[3]);
}

int main(void) {
    stage="preparation";
    CHECK(ZG_TYPES==13 && zg_prepare(&source));
    memcpy(&snapshot,&source,sizeof source);
    CHECK(!zg_tune(&tuned,&source,ZG_TYPES,9,zg_defaults(QFT_BASE_ZG_TREE)));
    for (kind=0;kind<ZG_TYPES;++kind) test_kind();
    puts("PASS 13 generators: exact neutral geometry at depths 1..16, 52 independent "
         "shape changes, input rejection, 208 finite corners and neutral replay");
    return EXIT_SUCCESS;
}
