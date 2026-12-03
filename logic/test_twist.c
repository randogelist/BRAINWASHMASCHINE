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
static long double shear(long double t) {
    t=remainderl(t,2.L);
    return t*(1.L-fabsl(t));
}

static Reference ref_orbit(Point seed,const QftFieldMap *map,int n) {
    Reference r={seed,3.L,0};
    for (int i=1;i<=n;++i) {
        r.end.x+=map->c.re*shear(r.end.y);
        r.end.y+=map->c.im*shear(r.end.x);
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

int main(void) {
    QftFieldMap map=qft_field_map(QFT_BASE_LINKED_TWIST,.25,1.75,0.,.5);
    check(map.c.re==2.03125 && map.c.im==-3.21875,"control coefficients");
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
    for (unsigned i=0;i<127;++i) {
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
            end.y-=map.c.im*shear(end.x);
            end.x-=map.c.re*shear(end.y);
        }
        check(fabsl(end.x-seed.x)<1.e-10L && fabsl(end.y-seed.y)<1.e-10L,"inverse shear order");
        if (n<=3 && (x!=0. || y!=0.)) {
            Point h=difference(seed,&map,n,1,0),v=difference(seed,&map,n,0,1);
            check(fabsl(p.stretch2-(h.x*h.x+h.y*h.y))<1.e-6L*(1.+p.stretch2),"analytic tangent");
            check(fabsl(h.x*v.y-h.y*v.x-1.L)<1.e-6L,"area preservation");
        }
    }
    puts("PASS linked twist: lifted orbits, returns, inverse, determinant, tangent and antipodes");
    return 0;
}
