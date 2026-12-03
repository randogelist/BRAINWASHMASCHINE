#include "qft_sextic.h"
#include <complex.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int root,steps,admitted,valid;
    long double distance2,correction2;
} Reference;

static void check(int ok,const char *label) {
    if (!ok) { fprintf(stderr,"Sextic: %s\n",label);exit(1); }
}

static long double square_norm(long double complex z) {
    return creall(z)*creall(z)+cimagl(z)*cimagl(z);
}

static int near(double actual,long double expected) {
    return isfinite(actual) && fabsl(actual-expected)<=4.e-10L*(1.L+fabsl(expected));
}

/* Expand (w²-a)((w²+d)²+h²) into a monic degree-six polynomial in w.
   The production evaluator and its map coefficients are never used here. */
static Reference reference(double l,double b,double tr,double ti,double x,double y,int depth,
                           double cosine,double sine) {
    long double d=1.L+(long double)l/2.L,h=(1.L+b)/2.L,k=d*d+h*h;
    long double complex a=(tr-1.L)/4.L+I*((long double)ti/4.L);
    long double complex a4=2.L*d-a,a2=k-2.L*d*a,a0=-a*k;
    long double complex roots[6]={csqrtl(a),0,csqrtl(-d+I*h),0,csqrtl(-d-I*h),0};
    for (int i=0;i<6;i+=2) roots[i+1]=-roots[i];
    long double core=a==0.L?1.L/256.L:fminl(1.L/256.L,cabsl(a)/4.L);
    long double complex w=((long double)x+I*(long double)y)*((long double)cosine-I*(long double)sine);
    Reference out={.valid=1};
    for (;;) {
        out.root=0;out.distance2=square_norm(w-roots[0]);
        for (int i=1;i<6;i++) {
            long double distance=square_norm(w-roots[i]);
            if (distance<out.distance2) {out.root=i;out.distance2=distance;}
        }
        out.admitted=out.distance2<(out.root<2?core:1.L/256.L);
        if (out.admitted || out.steps==depth) return out;
        long double complex v=w*w;
        long double complex p=((v+a4)*v+a2)*v+a0;
        long double complex first=w*((6.L*v+4.L*a4)*v+2.L*a2);
        long double complex half_second=(15.L*v+6.L*a4)*v+a2;
        long double complex denominator=first*first-p*half_second;
        if (denominator==0.L) {out.valid=0;return out;}
        long double complex delta=p*first/denominator;
        w-=delta;
        out.correction2=square_norm(delta);
        ++out.steps;
    }
}

static long double complex map_root(const QftSexticMap *map,int index) {
    return (long double)map->roots[index].re+I*(long double)map->roots[index].im;
}

static void exact_points(void) {
    QftSexticMap map=qft_sextic_map(0.,1.,2.,0.);
    const long double complex expected[]={.25L,-1.L+I,-1.L-I};
    for (int j=0;j<6;j+=2) {
        long double complex plus=map_root(&map,j),minus=map_root(&map,j+1);
        check(cabsl(plus*plus-expected[j/2])<1.e-15L && creall(plus)>=0 && minus==-plus,
              "ordered opposite roots square to their designated factor");
        for (int id=j;id<=j+1;id++) {
            QftHalleyComplex z=map.roots[id];
            QftHalleySample at=qft_sextic_evaluate(&map,-z.im,z.re,16,0.,1.);
            check(at.valid && at.admitted && at.root==id && at.steps==0 &&
                  at.distance2==0. && at.correction2==0.,"quarter-rotated root is admitted with its label");
        }
    }
    /* At w=1, G=15/4, G'=8, G''=19/2. Halley on Q gives delta=240/619.
       Applying Halley to G at s=1 and taking its square root gives sqrt(259/739). */
    QftHalleySample first=qft_sextic_evaluate(&map,1.,0.,1,1.,0.);
    long double next=379.L/619.L;
    check(first.valid && first.root==0 && !first.admitted && first.steps==1 &&
          near(first.distance2,(next-.5L)*(next-.5L)) &&
          near(first.correction2,(1.L-next)*(1.L-next)) &&
          fabsl(next-sqrtl(259.L/739.L))>.01L,"one sixth-degree Halley step differs from a lifted cubic step");
    QftHalleySample rest=qft_sextic_evaluate(&map,0.,0.,16,1.,0.);
    check(rest.valid && !rest.admitted && rest.root==0 && rest.steps==16 &&
          rest.distance2==.25 && rest.correction2==0.,"stationary unresolved origin on split sheets");

    QftSexticMap small=qft_sextic_map(0.,1.,1.+1./256.,0.);
    QftHalleySample edge=qft_sextic_evaluate(&small,3./64.,0.,0,1.,0.);
    check(edge.valid && edge.root==0 && !edge.admitted && edge.distance2==1./4096. &&
          qft_sextic_evaluate(&small,nextafter(3./64.,0.),0.,0,1.,0.).admitted,
          "central capture uses the open half-separation radius");
    QftSexticMap tiny=qft_sextic_map_offset(0.,1.,0x1p-60,0.);
    check(tiny.roots[0].re==0x1p-31 && tiny.roots[1].re==-0x1p-31 &&
          !qft_sextic_evaluate(&tiny,0.,0.,0,1.,0.).admitted,"sub-ulp time offset retains two distinct sheets");
    QftSexticMap subnormal=qft_sextic_map_offset(0.,1.,0x1p-1074,0.);
    double r=0x1p-538;
    check(subnormal.roots[0].re==r && subnormal.roots[1].re==-r &&
          !qft_sextic_evaluate(&subnormal,r*.5,0.,0,1.,0.).admitted &&
          qft_sextic_evaluate(&subnormal,nextafter(r*.5,r),0.,0,1.,0.).admitted,
          "strict split-disk boundary remains meaningful below squared-distance range");
    QftSexticMap merged=qft_sextic_map(0.,1.,1.,0.);
    QftHalleySample origin=qft_sextic_evaluate(&merged,0.,0.,16,1.,0.);
    check(map_root(&merged,0)==0.L && map_root(&merged,1)==0.L && origin.valid && origin.admitted &&
          origin.root==0 && origin.steps==0 && origin.distance2==0.,"coincident roots have the first label");
    check(!qft_sextic_evaluate(&merged,1./16.,0.,0,1.,0.).admitted &&
          qft_sextic_evaluate(&merged,nextafter(1./16.,0.),0.,0,1.,0.).admitted,
          "merged double root restores original open capture disk");
    /* At w=i*y, set d=y², v=15d/16, h=15d/14, and a0=d*(-1/16).
       G=-v*h², G'=h², G''=-2v. The sextic denominator is exactly
       h² * ((v-4d)*h² + 4d*v²) = 0 while the numerator is nonzero. */
    const double y=35./32.,d=y*y,h=2625./2048.;
    QftSexticMap singular=qft_sextic_map(2.*(d-1.),2.*h-1.,1.-d/4.,0.);
    QftHalleySample pole=qft_sextic_evaluate(&singular,0.,y,1,1.,0.);
    check(!pole.valid && !pole.admitted && pole.steps==0 && pole.correction2==0.,
          "non-removable Halley pole stops before taking a step");
    QftHalleySample beside=qft_sextic_evaluate(&singular,0.,y+1./256.,1,1.,0.);
    check(beside.valid && beside.steps==1 && isfinite(beside.correction2) && beside.correction2>1.,
          "nearby finite correction survives pole");
    check(!qft_sextic_evaluate(NULL,0,0,1,1,0).valid &&
          !qft_sextic_evaluate(&map,NAN,0,1,1,0).valid &&
          !qft_sextic_evaluate(&map,0,0,17,1,0).valid &&
          !qft_sextic_evaluate(&map,0,0,1,0,0).valid,"invalid inputs rejected");
}

static void exchange(void) {
    const long double pi=acosl(-1.L);
    long double complex first=0,previous=0;
    for (int sample=0;sample<=256;sample++) {
        int k=sample%128;
        long double angle=2.L*pi*k/128.L;
        double re=k==0?.5:k==64?-.5:(double)(.5L*cosl(angle));
        double im=(k==0 || k==64)?0.:(double)(.5L*sinl(angle));
        QftSexticMap map=qft_sextic_map(1.,.75,1.+re,im);
        long double complex positive=map_root(&map,0),negative=map_root(&map,1);
        long double complex lifted=sample && cabsl(negative-previous)<cabsl(positive-previous)?negative:positive;
        if (sample==0) first=lifted;
        long double half_angle=pi*sample/128.L;
        long double complex analytic=first*(cosl(half_angle)+I*sinl(half_angle));
        check(cabsl(lifted-analytic)<6.e-16L,"continuous moving root follows half the time-loop angle");
        if (sample==128) check(lifted==-first,"one closed time circuit exchanges the root pair");
        if (sample==256) check(lifted==first,"two circuits return to the initial root");
        previous=lifted;
    }
}

int main(void) {
    exact_points();
    exchange();
    const int depths[]={0,1,2,4,8,16};
    unsigned captured[6]={0},unresolved=0,comparisons=0;
    for (int k=0;k<117;k++) {
        double x=((k*47)%113-55)/19.,y=((k*43)%109-53)/17.;
        double l=(k%9)*.25,b=(k%8)*.25,tr=.25+(k%7)*.25,ti=((k%11)-5)*.125;
        double phase=((k%17)-8)*.25,c=cos(phase),s=sin(phase);
        QftSexticMap map=qft_sextic_map(l,b,tr,ti);
        for (size_t j=0;j<sizeof depths/sizeof *depths;j++) {
            Reference r=reference(l,b,tr,ti,x,y,depths[j],c,s);
            QftHalleySample sample=qft_sextic_evaluate(&map,x,y,depths[j],c,s);
            if (!r.valid || !sample.valid || sample.root!=r.root || sample.steps!=r.steps ||
                sample.admitted!=r.admitted || !near(sample.distance2,r.distance2) ||
                !near(sample.correction2,r.correction2)) {
                fprintf(stderr,"Sextic seed %d depth %d: root %d/%d steps %d/%d distance %.15g/%.15Lg correction %.15g/%.15Lg\n",
                        k,depths[j],sample.root,r.root,sample.steps,r.steps,sample.distance2,
                        r.distance2,sample.correction2,r.correction2);
                return 1;
            }
            if (sample.admitted) ++captured[sample.root];else ++unresolved;
            if (ti!=0.) {
                QftHalleySample opposite=qft_sextic_evaluate(&map,-x,-y,depths[j],c,s);
                check(opposite.valid && opposite.root==(sample.root^1) && opposite.steps==sample.steps &&
                      opposite.admitted==sample.admitted && near(opposite.correction2,sample.correction2) &&
                      near(opposite.distance2,sample.distance2),"opposite seeds follow opposite sheets");
            }
            ++comparisons;
        }
    }
    for (int i=0;i<6;i++) check(captured[i]>0,"all six capture labels exercised");
    check(unresolved>0,"unresolved trajectories exercised");
    printf("Sextic: %u expanded-polynomial comparisons, six basins, shrinking capture disks and two-turn monodromy passed.\n",
           comparisons);
    return 0;
}
