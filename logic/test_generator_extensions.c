/* Independent scalar checks for entries 02-06, 08, 13 and 14.
   The reference sums polar terms directly from each word, without any
   renderer rotations, prefix propagation, or prepared length tables. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "qft_generators.h"

static ZgTable table;
static double prime[ZG_DEPTH],resonance[ZG_DEPTH];
static const long double pi=3.141592653589793238462643383279502884L;
static const long double ratio=.695L;
typedef struct {long double x,y;} Point;
static unsigned candidate,depth,index_in_candidate;
static long double max_geometry,max_product;

#define CHECK(test) do { if (!(test)) { \
    fprintf(stderr,"FAIL kind=%u depth=%u index=%u line=%d: %s\n", \
            candidate,depth,index_in_candidate,__LINE__,#test); \
    exit(EXIT_FAILURE); \
} } while (0)

static long double turn(unsigned j) {
    return pi/7.L+pi/5.L*table.defect[j];
}

static int sign_at(unsigned word,unsigned level,unsigned j) {
    return (word>>(level-j))&1u ? 1 : -1;
}

static Point endpoint(unsigned kind,unsigned layer,unsigned root,unsigned word,unsigned level) {
    long double angle=pi*root/3.L;
    Point z={.55L*cosl(angle),.55L*sinl(angle)};
    if (kind==ZG_COMMUTATOR || kind==ZG_BERNOULLI) z=(Point){0,0};
    long double denominator=1.L;
    for (unsigned j=1;j<=level;++j) {
        int sign=sign_at(word,level,j);
        long double radius=powl(ratio,j-1);
        if (kind==ZG_COMMUTATOR) {
            /* In F_1 o ... o F_k the j-th translation is rotated only
               by the first j-1 multipliers. */
            radius*=sign*table.defect[j];
        } else if (kind==ZG_BERNOULLI) {
            radius*=sign;
            angle=2.L*pi*(1.L+table.defect[j]);
        } else {
            long double theta=turn(j);
            if (kind==ZG_PRIME) theta=prime[j-1];
            if (kind==ZG_RESONANCE) theta=resonance[j-1];
            angle+=sign*theta;
            if (kind==ZG_SPIRAL)
                angle+=pi/11.L*ldexpl(table.defect[j],2*j+1);
            if (kind==ZG_EULER) {
                denominator*=1.L+table.defect[j];
                radius/=denominator;
            }
        }
        z.x+=radius*cosl(angle);
        z.y+=radius*sinl(angle);
        if (kind==ZG_COMMUTATOR) angle+=sign*turn(j);
    }
    const long double u=1.L+table.defect[1];
    if (kind==ZG_CRYSTAL) return (Point){z.x/u,z.y*u};
    if (kind==ZG_CONCENTRIC) {
        long double a=2.L*pi*layer*table.defect[2],q=powl(u,-(int)layer);
        return (Point){q*(z.x*cosl(a)-z.y*sinl(a)),q*(z.x*sinl(a)+z.y*cosl(a))};
    }
    return z;
}

static void compare_point(ArchiveZ actual,Point reference) {
    long double error=hypotl(actual.x-reference.x,actual.y-reference.y);
    CHECK(error<3e-14L);
    max_geometry=fmaxl(max_geometry,error);
}

static Point affine(Point z,unsigned j,int sign) {
    long double c=ratio*cosl(turn(j)),s=sign*ratio*sinl(turn(j));
    return (Point){c*z.x-s*z.y+sign*table.defect[j],s*z.x+c*z.y};
}

static void check_levels(void) {
    /* Independent Euler-sum implementation from the Hankel solver. */
    static ZgTable same_level;
    same_level.ratio=ZG_RATIO;
    ZghNum h[ZG_DEPTH];
    zgh_moments(ZG_DEPTH,h);
    for (unsigned j=1;j<=ZG_DEPTH;++j) {
        CHECK(zgh_float(h[j-1])==table.defect[j]);
        long double drift=ldexpl(table.defect[j],2*j+1);
        CHECK(drift>1.L && drift<=1.L+1.L/j);
        CHECK(isfinite(prime[j-1]) && isfinite(resonance[j-1]));
        Point z={.375L,-.625L};
        Point pm=affine(affine(z,j,-1),j,1),mp=affine(affine(z,j,1),j,-1);
        long double gap=2.L*table.defect[j]*(1.L-ratio*cosl(turn(j)));
        CHECK(gap>0.L && pm.x>mp.x);
        CHECK(hypotl(pm.x-mp.x-gap,pm.y-mp.y)<1e-15L);
        /* The identity repeats one level, unlike an ordinary depth-two path.
           Feed that pair to the actual edge evaluator at the origin. */
        same_level.turn[0]=same_level.turn[1]=table.turn[j-1];
        same_level.defect[1]=same_level.defect[2]=table.defect[j];
        ArchiveZ plus_minus=zg_edge(&same_level,ZG_COMMUTATOR,2,4).b;
        ArchiveZ minus_plus=zg_edge(&same_level,ZG_COMMUTATOR,2,3).b;
        CHECK(hypotl(plus_minus.x-minus_plus.x-gap,plus_minus.y-minus_plus.y)
              <2e-15L*gap);
    }
}

static void check_tree(unsigned kind,unsigned d) {
    unsigned roots=kind==ZG_COMMUTATOR ? 1u : 6u;
    unsigned layers=kind==ZG_CONCENTRIC ? 6u : 1u;
    unsigned per=(2u<<d)-2u,count=roots*layers*per;
    CHECK(zg_count(kind,d,6)==count);
    if (kind==ZG_COMMUTATOR) CHECK(zg_count(kind,d,1)==count);
    unsigned leaves=0;
    for (unsigned i=0;i<count;++i) {
        index_in_candidate=i;
        if(d>9 && i%per && (i+1)%per && i%197)continue;
        unsigned layer=i/(roots*per),root=(i/per)%roots,node=i%per+2;
        unsigned level=0;
        for (unsigned q=node;q>1;q>>=1) ++level;
        ZgEdge e=zg_edge(&table,kind,d,i);
        CHECK(e.level==level && e.sign==(node&1u));
        compare_point(e.a,endpoint(kind,layer,root,node>>1,level-1));
        compare_point(e.b,endpoint(kind,layer,root,node,level));
        if (level==d) ++leaves;
        if (level>1) {
            ZgEdge parent=zg_edge(&table,kind,d,(i/per)*per+(node>>1)-2);
            CHECK(hypot(parent.b.x-e.a.x,parent.b.y-e.a.y)<2e-15);
        }
        if (kind==ZG_CRYSTAL) {
            /* Origin and the two edge endpoints form a signed triangle. */
            ZgEdge t=zg_edge(&table,ZG_TREE,d,i);
            double area0=t.a.x*t.b.y-t.a.y*t.b.x;
            double area1=e.a.x*e.b.y-e.a.y*e.b.x;
            CHECK(fabs(area1-area0)<1e-14);
        }
        if (kind==ZG_EULER) {
            double length=hypot(e.b.x-e.a.x,e.b.y-e.a.y);
            CHECK(length>0. && length<powl(ratio,level-1));
        }
    }
    CHECK(d>9?leaves>0:leaves==roots*layers*(1u<<d));
}

static void check_bernoulli(unsigned d) {
    const Point xi[]={{0,0},{.17L,0},{0,.39L},{.61L,-.37L},{-1.25L,2.5L}};
    enum { N_FREQ=sizeof xi/sizeof *xi };
    Point mean[N_FREQ]={{0,0}};
    unsigned count=1u<<d;
    CHECK(zg_count(ZG_BERNOULLI,d,6)==count);
    for (unsigned i=0;i<count;++i) {
        index_in_candidate=i;
        ZgEdge e=zg_edge(&table,ZG_BERNOULLI,d,i);
        CHECK(e.level==d && e.sign==(i>>(d-1)));
        CHECK(e.a.x==e.b.x && e.a.y==e.b.y);
        compare_point(e.b,endpoint(ZG_BERNOULLI,0,0,i,d));
        CHECK(hypotl(e.b.x,e.b.y)<1.L/(1.L-ratio));
        for (unsigned k=0;k<N_FREQ;++k) {
            long double phase=2.L*pi*(xi[k].x*e.b.x+xi[k].y*e.b.y);
            mean[k].x+=cosl(phase);
            mean[k].y-=sinl(phase);
        }
    }
    for (unsigned k=0;k<N_FREQ;++k) {
        long double product=1.L;
        for (unsigned j=1;j<=d;++j) {
            long double phase=2.L*pi*table.defect[j];
            long double dot=xi[k].x*cosl(phase)+xi[k].y*sinl(phase);
            product*=cosl(2.L*pi*powl(ratio,j-1)*dot);
        }
        long double error=hypotl(mean[k].x/count-product,mean[k].y/count);
        CHECK(error<3e-14L);
        max_product=fmaxl(max_product,error);
    }
}

int main(void) {
    const unsigned trees[]={ZG_SPIRAL,ZG_CONCENTRIC,ZG_CRYSTAL,ZG_PRIME,
                            ZG_EULER,ZG_RESONANCE,ZG_COMMUTATOR};
    CHECK(zg_prepare(&table));
    CHECK(zg_prepare_extensions16(prime,resonance));
    check_levels();
    for (depth=1;depth<=ZG_DEPTH;++depth) {
        for (unsigned k=0;k<sizeof trees/sizeof *trees;++k) {
            candidate=trees[k];
            check_tree(candidate,depth);
        }
        candidate=ZG_BERNOULLI;
        check_bernoulli(depth);
    }
    printf("PASS 02-06, 08, 13, 14 depths 1..16, maximum coordinate error %.4g, "
           "maximum Bernoulli product error %.4g\n",(double)max_geometry,(double)max_product);
    return EXIT_SUCCESS;
}
