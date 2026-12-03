#include "qft_packing.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { long double bend,bx,by; } BendCircle;

static void check(int ok,const char *label) {
    if (!ok) { fprintf(stderr,"Apollonian packing: %s\n",label); exit(1); }
}

/* Forward Mobius map from the seed strip to screen coordinates, evaluated
   independently in long double. Its derivative is the image length scale. */
static QftPackingSample at_strip(const QftPackingMap *map,long double x,long double y,unsigned depth,
                                  long double *image_scale) {
    long double t=map->pole,dx=x-map->offset,dy=y-1.L-t;
    long double k=2.L*t/(dx*dx+dy*dy);
    long double u=-1.L-k*dy,v=-k*dx;
    *image_scale=k;
    double sx=(double)((map->cosine*u+map->sine*v)/.359375L);
    double sy=(double)((-map->sine*u+map->cosine*v)/.359375L);
    return qft_packing_evaluate(map,sx,sy,depth);
}

static unsigned checks,deepest;

/* A Descartes reflection in curvature and bend-center coordinates. For the
   oriented lines y=+1 and y=-1, b=0 and the bend-centers are +i and -i.
   This constructs the actual circles without calling the point-inversion
   method or selecting any reflection branch using the renderer. */
static void descendants(const QftPackingMap *map,const BendCircle parent[4],unsigned replace,unsigned remaining) {
    BendCircle next[4];
    BendCircle c={0};
    for (unsigned j=0;j<4;++j) {
        next[j]=parent[j];
        int factor=j==replace?-1:2;
        c.bend+=factor*parent[j].bend;
        c.bx+=factor*parent[j].bx;
        c.by+=factor*parent[j].by;
    }
    check(c.bend>0.L,"positive child curvature");

    long double radius=1.L/c.bend,cx=c.bx*radius,cy=c.by*radius;
    const long double offsets[][2]={{0.L,0.L},{.42L,-.53L},{-.56L,.69L}};
    for (unsigned j=0;j<sizeof offsets/sizeof *offsets;++j) {
        long double dx=radius*offsets[j][0],dy=radius*offsets[j][1],scale;
        QftPackingSample result=at_strip(map,cx+dx,cy+dy,16,&scale);
        check(result.kind==QFT_PACKING_CIRCLE || result.kind==QFT_PACKING_LINE,"Descartes child resolves");
        long double exact=scale*(radius*radius-dx*dx-dy*dy)/(2.L*radius);
        check(fabsl(result.margin-exact)<3e-13L,"screen conformal radius of Descartes child");
        if (result.steps>deepest) deepest=result.steps;
        ++checks;
    }
    next[replace]=c;
    if (remaining>1)
        for (unsigned j=0;j<4;++j) if (j!=replace) descendants(map,next,j,remaining-1);
}

static long double unit_disk_radius(const QftPackingMap *map,long double center_x) {
    long double t=map->pole,d=center_x-map->offset;
    return 2.L*t/(d*d+(1.L+t)*(1.L+t)-1.L);
}

int main(void) {
    QftPackingMap map=qft_packing_map(1.,1.,1.,0.,0.,0.);
    long double scale;
    QftPackingSample primary=at_strip(&map,1.L,0.L,0,&scale);
    check(primary.kind==QFT_PACKING_CIRCLE && !primary.steps,"seed disk at depth zero");
    check(fabsl(primary.margin-.5L*scale)<2e-15L,"seed circle radius scale");
    QftPackingSample halfplane=at_strip(&map,0.L,-1.75L,0,&scale);
    check(halfplane.kind==QFT_PACKING_LINE && !halfplane.steps,"lower half-plane");
    check(fabsl(halfplane.margin-.75L*scale)<2e-15L,"mapped half-plane radius scale");
    QftPackingSample gap=at_strip(&map,0.L,.75L,0,&scale);
    QftPackingSample daughter=at_strip(&map,0.L,.75L,1,&scale);
    check(gap.kind==QFT_PACKING_GAP && daughter.kind==QFT_PACKING_LINE && daughter.steps==1,
          "first inscribed disk needs one inversion");
    check(fabsl(daughter.margin-.125L*scale)<2e-15L,"first inscribed circle has radius 1/4");
    QftPackingSample outside=qft_packing_evaluate(&map,2.9,0.,16);
    check(outside.kind==QFT_PACKING_OUTSIDE,"outer circle bounds the packing");
    const BendCircle seed[4]={{0,0,1},{0,0,-1},{1,-1,0},{1,1,0}};
    descendants(&map,seed,0,5);
    descendants(&map,seed,1,5);
    QftPackingMap turned=qft_packing_map(1.75,.25,.6,.8,-.4,.3);
    descendants(&turned,seed,1,5);
    check(deepest>2 && deepest<=5,"nontrivial inversion depth");
    QftPackingMap start=qft_packing_map(1.,1.,1.,0.,.5,0.);
    QftPackingMap quarter=qft_packing_map(1.,1.,1.,0.,0.,.5);
    long double ratio1=unit_disk_radius(&start,1.L)/unit_disk_radius(&start,-1.L);
    long double ratio2=unit_disk_radius(&quarter,1.L)/unit_disk_radius(&quarter,-1.L);
    check(fabsl(ratio1-ratio2)>.1L,"time changes the ratio of physical circle radii");
    printf("PASS Apollonian packing: %u Descartes probes, max inversion depth %u, radius ratio %.6f -> %.6f\n",
           checks,deepest,(double)ratio1,(double)ratio2);
    return 0;
}
