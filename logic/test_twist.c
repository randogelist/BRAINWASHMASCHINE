#include "qft_twist.h"
#include <float.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { long double x,y; } Point;
typedef struct { Point end; long double closest; unsigned step; } Reference;

static void check(int ok,const char *label) {
    if (!ok) {fprintf(stderr,"Linked twist: %s\n",label);exit(1);}
}

/* Work in the universal cover, without wrapping the orbit or counting seam
   crossings. Only the shear arguments and the return distance are periodic. */
static long double shear(long double t,long double reversal) {
    t=remainderl(t,2.L);
    long double r=fabsl(t);
    return t*(1.L-(1.L+2.L*reversal)*r+2.L*reversal*r*r);
}

static Reference ref_orbit(Point seed,const QftFieldMap *map,int n) {
    Reference r={seed,3.L,0};
    for (int i=1;i<=n;++i) {
        r.end.x+=map->c.re*shear(r.end.y,map->a);
        r.end.y+=map->c.im*shear(r.end.x,0.L);
        long double dx=remainderl(r.end.x-seed.x,2.L),dy=remainderl(r.end.y-seed.y,2.L);
        long double dist=dx*dx+dy*dy;
        if (dist<r.closest) {r.closest=dist;r.step=(unsigned)i;}
    }
    return r;
}

static Point difference(Point seed,const QftFieldMap *map,int depth,long double dx,long double dy) {
    const long double h=0x1p-22L;
    Point left={seed.x-h*dx,seed.y-h*dy},right={seed.x+h*dx,seed.y+h*dy};
    Point a=ref_orbit(left,map,depth).end,b=ref_orbit(right,map,depth).end;
    return (Point){(b.x-a.x)/(2.L*h),(b.y-a.y)/(2.L*h)};
}

static double horizontal_displacement(double lambda,double y) {
    QftFieldMap map={{1.,0.},lambda};
    QftTwistSample p=qft_twist_observe(&map,0.,y/.3125,1,1.,0.,QFT_T_ALL);
    check(p.valid,"horizontal shear domain");
    return p.wind_x;
}

static void check_reversal(QftFieldMap map) {
    for (unsigned i=1;i<32;++i) {
        double y=i/32.;
        check(horizontal_displacement(0.,y)>0. && horizontal_displacement(.5,y)>0.,
              "no interior horizontal sign change up to the threshold");
    }
    check(horizontal_displacement(1.,.25)>0. && horizontal_displacement(1.,.5)==0. &&
          horizontal_displacement(1.,.75)<0. && horizontal_displacement(1.,-.5)==0. &&
          horizontal_displacement(1.,-.75)>0.,"two new shear zeros and reversal of outer bands");
    check(horizontal_displacement(.75,.625)>0. && horizontal_displacement(.75,.75)<0.,
          "moving zero between 5/8 and 3/4 at intermediate reversal");
    const double invalid[]={-.125,1.125,NAN};
    for (unsigned i=0;i<sizeof invalid/sizeof invalid[0];++i) {
        map.a=invalid[i];
        check(!qft_twist_observe(&map,0.,1.,3,1.,0.,QFT_T_ALL).valid,"invalid reversal");
    }
    /* Hexadecimal binary64 fixtures from the original horizontal shear. */
    map.a=0.;
    QftTwistSample old=qft_twist_observe(&map,3.25,-2.75,16,1.,0.,QFT_T_ALL);
    check(old.wind_x==0x1.0961069c9c170p-5 && old.wind_y==-0x1.2580ff47c3b70p-4 &&
          old.stretch2==0x1.1c763cf69a511p+16 && old.return2==0x1.44e6c803b3613p-6 &&
          old.return_step==3,"exact original depth-16 orbit with zero reversal");
    map.a=.75;
    QftTwistSample modified=qft_twist_observe(&map,3.25,-2.75,16,1.,0.,QFT_T_ALL);
    check(modified.wind_x!=old.wind_x && modified.stretch2!=old.stretch2 && modified.return2!=old.return2,
          "nonzero reversal changes the geometry in all three views");
}

int main(void) {
    QftFieldMap map=qft_field_map(QFT_BASE_LINKED_TWIST,.25,1.75,0.,.5);
    check(map.c.re==2.03125 && map.c.im==-3.21875,"control coefficients");
    check_reversal(map);
    check(qft_twist_period(5.)==1. && qft_twist_period(-5.)==-1. &&
          qft_twist_period(4.5)==.5 && qft_twist_period(-4.5)==-.5,"torus representatives");
    QftTwistSample empty=qft_twist_observe(&map,.5,-.5,0,1.,0.,QFT_T_ALL);
    check(empty.valid && !empty.wind_x && !empty.wind_y && empty.stretch2==1. &&
          !empty.return_step,"identity depth");
    check(!qft_twist_observe(&map,INFINITY,0.,1,1.,0.,QFT_T_ALL).valid &&
          !qft_twist_observe(&map,0.,0.,17,1.,0.,QFT_T_ALL).valid,"invalid inputs");
    QftTwistSample fixed=qft_twist_observe(&map,0.,0.,16,1.,0.,QFT_T_ALL);
    check(fixed.valid && !fixed.wind_x && !fixed.wind_y && fixed.return2==0. &&
          fixed.return_step==1,"first positive return to fixed point");
    QftFieldMap extreme={{8.,8.},0.};
    QftTwistSample stretched=qft_twist_observe(&extreme,0.,0.,16,1.,0.,QFT_T_STRETCH);
    check(stretched.valid && isfinite(stretched.stretch2) && stretched.stretch2>FLT_MAX,
          "large custom shear pair retains a binary64 tangent length");
    const double reversals[]={0.,.25,.5,.75,1.};
    for (unsigned t=0;t<sizeof reversals/sizeof reversals[0];++t)
    for (unsigned i=0;i<127;++i) {
        map.a=reversals[t];
        double x=((int)(i*13u%127u)-63)/16.,y=((int)(i*47u%127u)-63)/16.;
        double phi=((int)(i%11u)-5)*.25,c=cos(phi),s=sin(phi);
        int n=(int)(i%6u)+1;
        QftTwistSample p=qft_twist_observe(&map,x,y,n,c,s,QFT_T_ALL);
        QftTwistSample m=qft_twist_observe(&map,-x,-y,n,c,s,QFT_T_ALL);
        check(p.valid && m.valid && p.wind_x==-m.wind_x && p.wind_y==-m.wind_y &&
              p.stretch2==m.stretch2 && p.return_step==m.return_step && p.return2==m.return2,
              "antipodal observables");
        Point seed={.3125L*(x*(long double)c+y*(long double)s),.3125L*(y*(long double)c-x*(long double)s)};
        Reference r=ref_orbit(seed,&map,n);
        check(fabsl(p.wind_x-.5L*(r.end.x-seed.x))<2.e-11L &&
              fabsl(p.wind_y-.5L*(r.end.y-seed.y))<2.e-11L &&
              p.return_step==r.step && fabsl(p.return2-r.closest)<2.e-11L,"lift and closest return");
        Point end=r.end;
        for (int k=0;k<n;++k) {
            end.y-=map.c.im*shear(end.x,0.L);
            end.x-=map.c.re*shear(end.y,map.a);
        }
        check(fabsl(end.x-seed.x)<1.e-10L && fabsl(end.y-seed.y)<1.e-10L,"inverse shear order");
        if (n<=3 && (x!=0. || y!=0.)) {
            Point h=difference(seed,&map,n,1,0),v=difference(seed,&map,n,0,1);
            check(fabsl(p.stretch2-(h.x*h.x+h.y*h.y))<1.e-6L*(1.+p.stretch2),"analytic tangent");
            check(fabsl(h.x*v.y-h.y*v.x-1.L)<1.e-6L,"area preservation");
        }
    }
    puts("PASS linked twist: reversal threshold, original orbit, inverse, tangent, returns and antipodes");
    return 0;
}
