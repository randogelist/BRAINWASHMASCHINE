#include "qft_fold.h"
#include <complex.h>
#include <float.h>
#include <stdio.h>
#include <stdlib.h>

static void check(int ok,const char *label) {
    if (!ok) { fprintf(stderr,"Fold candidates: %s\n",label);exit(1); }
}

static int near(double actual,long double expected,long double tolerance) {
    return isfinite(actual) && fabsl(actual-expected)<=tolerance;
}

static long double area(long double complex u,long double complex v) {
    return cimagl(conjl(u)*v);
}

/* Reconstruct barycentrics anew from signed Cartesian areas after each
   Cartesian inverse affine step, independent of the barycentric recurrence. */
static QftFieldSample triangle_reference(const QftFieldMap *map,long double complex p,int depth) {
    const long double complex vertex[]={-2.5L-1.75L*I,2.5L-1.75L*I,map->c.re+I*(long double)map->c.im};
    long double total=area(vertex[1]-vertex[0],vertex[2]-vertex[0]),weight=.25L;
    QftFieldSample out={5,0,0,1,0.,0.};
    for (;;) {
        long double weights[3];
        int hi=0,lo=0;
        for (int j=0;j<3;j++) {
            weights[j]=area(vertex[(j+1)%3]-p,vertex[(j+2)%3]-p)/total;
            if (weights[j]>weights[hi]) hi=j;
            if (weights[j]<weights[lo]) lo=j;
        }
        long double margin=weights[lo];
        if (margin<0.) {margin=-margin;out.label=4;out.resolved=1;}
        else {
            margin=fminl(margin,fabsl(weights[hi]-(1.L-map->a)));
            if (out.steps<depth && weights[hi]<1.L-map->a) {out.label=3;out.resolved=1;}
        }
        if (out.resolved || out.steps==depth) {out.detail=(double)(margin/(margin+.0625L));return out;}
        p=vertex[hi]+(p-vertex[hi])/map->a;
        out.label=hi;out.strength+=(double)(weight*(hi+1));weight*=.25L;++out.steps;
    }
}

static QftFieldSample gasket(const QftFieldMap *map,double x,double y,int depth) {
    return qft_fold_evaluate(map,QFT_BASE_GASKET,x,y,depth,1.,0.);
}

static void triangles(void) {
    QftFieldMap shape={{0.,2.5},.5};
    QftFieldSample s=gasket(&shape,0.,0.,0);
    check(s.valid && !s.resolved && s.label==5 && s.steps==0,"depth-zero enclosing triangle");
    const double contacts[][4]={{0.,-1.75,0.,1.},{-1.25,.375,0.,2.},{1.25,.375,1.,2.}};
    for (int j=0;j<3;j++) {
        const double *p=contacts[j];
        s=gasket(&shape,p[0],p[1],1);
        check(s.valid && !s.resolved && s.steps==1 && s.label==(int)p[2],"lower-index shared-corner ownership");
        s=gasket(&shape,p[0],p[1],2);
        check(s.valid && !s.resolved && s.steps==2 && s.label==(int)p[3] && s.detail==0. &&
              s.strength==(p[2]+1.)/4.+(p[3]+1.)/16.,"two exact boundary itinerary digits");
    }
    s=gasket(&shape,0.,nextafter(-1.75,-INFINITY),16);
    check(s.valid && s.resolved && s.label==4 && s.steps==0 && s.detail>0.,"strict enclosing edge");
    s=gasket(&shape,0.,-.25,1);
    check(s.resolved && s.label==3 && !s.steps,"central hole is detected at first refinement");
    shape.a=.375;
    check(!gasket(&shape,-.625,-1.75,1).resolved &&
          gasket(&shape,-.625+0x1p-44,-1.75,1).label==3,"strict separated corner and adjacent gap");
    shape.c=(QftHalleyComplex){.5,2.25};
    const long double complex v[]={-2.5L-1.75L*I,2.5L-1.75L*I,.5L+2.25L*I};
    const int word[]={2,0,1,2,1,0};
    long double complex p=(v[0]+v[1]+v[2])/3.L;
    for (int i=5;i>=0;i--) p=shape.a*p+(1.L-shape.a)*v[word[i]];
    s=gasket(&shape,(double)creall(p),(double)cimagl(p),7);
    check(s.valid && s.resolved && s.label==3 && s.steps==6,"six affine corner maps followed by a gap");
    for (int k=0;k<113;k++) {
        double x=((k*19)%113-55)/15.,y=((k*47)%109-52)/17.,phi=((k%13)-6)*.25;
        double c=cos(phi),sn=sin(phi);
        QftFieldMap map=qft_field_map(QFT_BASE_GASKET,(k%9)*.25,(k%7)*.25,.125,-.25);
        s=qft_fold_evaluate(&map,QFT_BASE_GASKET,x,y,9,c,sn);
        QftFieldSample ref=triangle_reference(&map,(x+I*(long double)y)*(c-I*(long double)sn),9);
        check(s.valid && s.label==ref.label && s.resolved==ref.resolved && s.steps==ref.steps &&
              s.strength==ref.strength && near(s.detail,ref.detail,1.e-11L),"signed-area oracle for deformed triangles");
    }
}

typedef struct {long double complex x;int infinity;} Point;

/* Full elliptic-curve tangent addition on y²=x³-(1+lambda)x²+lambda*x.
   The choice of y sheet cancels after squaring the tangent slope. */
static Point tangent_double(Point p,long double complex lambda) {
    if (p.infinity || p.x==0.L || p.x==1.L || p.x==lambda) return (Point){0,1};
    long double complex x=p.x,y=csqrtl(x*(x-1.L)*(x-lambda));
    long double complex slope=(3.L*x*x-2.L*(1.L+lambda)*x+lambda)/(2.L*y);
    return (Point){slope*slope+1.L+lambda-2.L*x,0};
}

static long double chord2(Point p,Point q) {
    if (p.infinity && q.infinity) return 0.L;
    long double pn=1.L+creall(p.x*conjl(p.x)),qn=1.L+creall(q.x*conjl(q.x));
    if (p.infinity) return 1.L/qn;
    if (q.infinity) return 1.L/pn;
    long double complex d=p.x-q.x;
    return creall(d*conjl(d))/(pn*qn);
}

static QftFieldSample elliptic(const QftFieldMap *m,double x,double y,int n) {
    return qft_fold_evaluate(m,QFT_BASE_LATTES,x,y,n,1,0);
}

static void elliptic_curves(void) {
    QftFieldMap map={{.25,.5},0.};
    const Point poles[]={{0.,0},{1.,0},{.25L+.5L*I,0},{0.,1}};
    for (int i=0;i<4;i++) {
        double x=poles[i].infinity?INFINITY:(double)creall(poles[i].x),y=(double)cimagl(poles[i].x);
        QftFieldSample s=elliptic(&map,x,y,0);
        check(s.valid && s.resolved && s.label==i && s.strength==1. && s.detail==0.,"branch-point label at depth zero");
        s=elliptic(&map,x,y,16);
        check(s.valid && s.resolved && s.steps==16 && s.label==3 && s.strength==1. &&
              near(s.detail,1.L-chord2(poles[i],poles[3]),1.e-15L),"all poles reach fixed infinity with correct return metric");
    }
    map.c=(QftHalleyComplex){.25,0.};
    QftFieldSample torsion=elliptic(&map,.5,0.,1);
    check(torsion.valid && torsion.resolved && torsion.steps==1 && torsion.label==0 &&
          torsion.strength==1. && near(torsion.detail,.8L,1.e-15L),"four-torsion member doubles to zero");
    torsion=elliptic(&map,.5,0.,2);
    check(torsion.valid && torsion.label==3 && torsion.resolved && near(torsion.detail,.8L,1.e-15L),
          "closest return remembers an earlier iterate");
    QftFieldSample tie=elliptic(&map,-1.,0.,0);
    check(tie.valid && !tie.resolved && tie.label==0 && tie.strength==.5 && tie.detail==0.,"chordal bisector ownership");
    QftFieldSample huge=elliptic(&map,DBL_MAX,0.,16);
    check(huge.valid && !huge.resolved && huge.label==3 && huge.steps==16,"large finite seed remains distinct from infinity");
    const int depths[]={0,1,3,7,12,16};
    for (int k=0;k<79;k++) {
        double x=((k*37)%83-41)/13.,y=((k*29)%79-38)/15.,phi=((k%9)-4)*.19;
        double c=cos(phi),sn=sin(phi);
        map=qft_field_map(QFT_BASE_LATTES,(k%9)*.25,(k%7)*.25,.125*(k%5),-.125*(k%4));
        long double complex lambda=map.c.re+I*(long double)map.c.im;
        Point start={(x+I*(long double)y)*(c-I*(long double)sn),0};
        const Point branch[]={{0.,0},{1.,0},{lambda,0},{0.,1}};
        for (size_t j=0;j<sizeof depths/sizeof *depths;j++) {
            Point p=start;
            long double closest=1.L;
            for (int n=0;n<depths[j];n++) {p=tangent_double(p,lambda);closest=fminl(closest,chord2(p,start));}
            int label=0;
            long double distance=chord2(p,branch[0]);
            for (int b=1;b<4;b++) {
                long double d=chord2(p,branch[b]);if (d<distance) {label=b;distance=d;}
            }
            QftFieldSample s=qft_fold_evaluate(&map,QFT_BASE_LATTES,x,y,depths[j],c,sn);
            if (!s.valid || s.steps!=depths[j] || s.label!=label || s.resolved!=(distance==0.L) ||
                !near(s.strength,1.L-distance,2.e-8L) || !near(s.detail,1.L-closest,2.e-8L)) {
                fprintf(stderr,"Legendre tangent oracle: seed %d depth %d label %d/%d strength %.15g/%.15Lg detail %.15g/%.15Lg\n",
                        k,depths[j],s.label,label,s.strength,1.L-distance,s.detail,1.L-closest);exit(1);
            }
        }
    }
}

int main(void) {
    triangles();elliptic_curves();
    QftFieldMap m={{0.,0.},.5};
    check(!elliptic(&m,1,1,0).valid,"singular lambda=0 rejected");m.c.re=1.;
    check(!elliptic(&m,1,1,0).valid,"singular lambda=1 rejected");m.c.im=.5;
    check(!qft_fold_evaluate(NULL,7,0,0,0,1,0).valid && !qft_fold_evaluate(&m,6,0,0,0,1,0).valid &&
          !qft_fold_evaluate(&m,7,0,INFINITY,0,1,0).valid && !qft_fold_evaluate(&m,8,NAN,0,0,1,0).valid &&
          !qft_fold_evaluate(&m,8,0,0,17,1,0).valid && !qft_fold_evaluate(&m,8,0,0,1,0,0).valid,"invalid inputs");
    puts("Gasket contacts, itineraries and signed-area oracle; Legendre branch points, closest returns and 474 tangent-addition comparisons passed.");
    return 0;
}
