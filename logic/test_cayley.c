#include "qft_cayley.h"
#include <complex.h>
#include <float.h>
#include <stdio.h>
#include <stdlib.h>

typedef long double complex Point;
typedef struct { Point center[3]; long double radius; } Oracle;

static void check(int ok,const char *name) {
    if (!ok) { fprintf(stderr,"Cayley tree: %s\n",name);exit(1); }
}

static Oracle oracle(QftFieldMap m) {
    return (Oracle){{(long double)m.c.re+I*(long double)m.c.im,-2.125L+1.25L*I,2.125L+1.25L*I},m.a};
}

/* Circle inversion is anti-Mobius. Build group images forward independently
   of the scalar pixel classifier, applying the rightmost letter first. */
static Point reflect(const Oracle *o,int letter,Point p) {
    return o->center[letter]+o->radius*o->radius/conjl(p-o->center[letter]);
}

static Point image(const Oracle *o,const int *word,int n,Point p) {
    while (n>0) p=reflect(o,word[--n],p);
    return p;
}

static QftFieldSample sample(const QftFieldMap *m,Point p,int depth) {
    QftFieldSample s=qft_cayley_evaluate(m,(double)creall(p),(double)cimagl(p),depth,1.,0.);
    check(s.valid && s.strength>=0. && s.strength<=1. && s.detail>=0. && s.detail<=1.,"bounded geometry channels");
    return s;
}

/* Enumerate the finite ball in breadth-first order. At length n the three
   children of the root have 2^(n-1) distinct reduced extensions each. */
static void words(const QftFieldMap *m,const Oracle *o,int *word,int pos,int n,int *index) {
    if (pos<n) {
        for (int j=0;j<3;j++) if (pos==0 || word[pos-1]!=j) {
            word[pos]=j;
            words(m,o,word,pos+1,n,index);
        }
        return;
    }
    Point vertex=image(o,word,n,0.L);
    QftFieldSample s=sample(m,vertex,n);
    check(s.resolved && s.steps==n && s.label==*index && s.strength>.999999,"forward vertex and breadth-first rank");
    if (n>0) {
        s=sample(m,vertex,n-1);
        check(!s.resolved && s.steps==n-1 && s.strength==0.,"unexplored disk hides next vertex");
    }
    for (int j=0;j<3;j++) {
        Point probe=image(o,word,n,o->center[j]/8.L);
        s=sample(m,probe,n+1);
        check(s.resolved && s.steps==n && s.label==*index && s.strength>.79999,"all three incident transformed half-edges");
        s=sample(m,probe,n);
        if (n && j==word[n-1]) check(s.strength>.79999,"last incoming half-edge is retained");
        else check(s.strength<.5,"unbuilt outgoing half-edge is absent");
    }
    ++*index;
}

static void finite_trees(void) {
    const QftFieldMap maps[]={{{0.,-2.5},1.875},{{.3125,-2.375},2.},{{-.3125,-2.625},1.75}};
    for (size_t j=0;j<sizeof maps/sizeof *maps;j++) {
        const QftFieldMap *m=maps+j;
        Oracle o=oracle(*m);
        int word[8],index=0;
        for (int k=0;k<3;k++) {
            Point p=.3L+.27L*I;
            check(cabsl(reflect(&o,k,reflect(&o,k,p))-p)<1.e-16L,"each generator squares to identity");
            for (int b=0;b<k;b++) check(cabsl(o.center[k]-o.center[b])>2.L*o.radius,"disjoint inversion disks");
        }
        for (int n=0;n<=8;n++) {
            words(m,&o,word,0,n,&index);
            check(index==3*(1<<n)-2,"complete 3-regular tree level has expected vertex count");
        }
        /* Deep alternating words of nearby circles stay distinct in FP64 for
           this chart; exercise the full selectable length without enumeration. */
        int alternating[16];
        for (int k=0;k<16;k++) alternating[k]=(k+1)%2;
        QftFieldSample deep=sample(m,image(&o,alternating,16,0.L),16);
        check(deep.resolved && deep.steps==16 && deep.strength>.999,"full-depth reduced word");
    }
}

static void geometry(void) {
    QftFieldMap m={{0.,-2.5},1.875};
    QftFieldSample s=sample(&m,-.625L*I,1);
    check(s.steps==0 && s.resolved && s.detail==1. && s.strength>=.8,"fixed circle belongs to outer chamber");
    s=sample(&m,nextafter(-.625,-INFINITY)*I,1);
    check(s.steps==1 && s.label==1 && s.resolved && s.detail>.99999,"one ulp inside generator disk");
    s=sample(&m,nextafter(-.625,INFINITY)*I,1);
    check(s.steps==0 && s.resolved && s.detail>.99999,"one ulp outside generator disk");
    s=sample(&m,-2.5L*I,12);
    check(s.steps==1 && s.label==1 && s.resolved && s.strength==0. && s.detail==0.,"inversion center unfolds to infinity");
    s=sample(&m,(long double)DBL_MAX+(long double)DBL_MAX*I,12);
    check(s.resolved && !s.steps && s.strength==0. && s.detail==0.,"finite remote point");
    s=sample(&m,0.,0);
    check(s.resolved && s.label==0 && s.strength==1. && s.detail<.001,"depth-zero root vertex");
    s=sample(&m,-.52L+.25L*I,1);
    QftFieldSample rotated=qft_cayley_evaluate(&m,-.25,-.52,1,0.,1.);
    check(s.steps==rotated.steps && s.label==rotated.label && s.detail==rotated.detail &&
          s.strength==rotated.strength,"exact quarter-turn phase covariance");
    Oracle o=oracle(m);
    for (int j=0;j<3;j++) {
        Point pivot=o.center[j]*(1.L-o.radius/cabsl(o.center[j]));
        check(cabsl(reflect(&o,j,pivot)-pivot)<2.e-18L,"two halves meet on the fixed circle");
        for (int k=0;k<=32;k++) {
            Point p=image(&o,&j,1,0.L)*k/32.L;
            s=sample(&m,p,1);
            check(s.resolved && s.strength>.79999,"continuous entire depth-one edge through inversion circle");
        }
    }
    check(!qft_cayley_evaluate(NULL,0,0,1,1,0).valid &&
          !qft_cayley_evaluate(&m,NAN,0,1,1,0).valid &&
          !qft_cayley_evaluate(&m,0,0,17,1,0).valid &&
          !qft_cayley_evaluate(&m,0,0,1,0,0).valid,"invalid inputs");
    m.c=(QftHalleyComplex){-.5,1.25};
    check(!qft_cayley_evaluate(&m,0,0,1,1,0).valid,"overlapping circles rejected");
}

int main(void) {
    finite_trees();
    geometry();
    puts("Cayley tree passed 2,298 forward vertices, three incident edges per vertex, group relations, depth-16 words and circle contacts.");
    return 0;
}
