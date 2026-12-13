#include <assert.h>
#include <stdio.h>
#include "qft_generators.h"

static ZgTable table;
static double dist(ArchiveZ a,ArchiveZ b) { return hypot(a.x-b.x,a.y-b.y); }
static ArchiveZ fourier(unsigned depth,double a) {
    double r=ZG_RADIUS;
    for (unsigned j=0;j<depth;j++)
        r+=pow(ZG_RATIO,j)*ldexp(table.defect[j+1],2*j+3)*cos((6u<<j)*a);
    return aq_scale(zg_unit(a),r);
}
/* Independent test of ordered composition by right multiplication. */
static ArchiveZ composition(unsigned node,unsigned level) {
    ArchiveZ A={1,0},B={0,0},C={0,0},D={1,0};
    for (unsigned j=1;j<=level;j++) {
        int sign=(node>>(level-j))&1u?1:-1;
        double a=sign*table.defect[j]*.5;
        ArchiveZ q=aq_scale(zg_unit(sign*(ZG_PI/7.+ZG_PI/5.*table.defect[j])),ZG_RATIO);
        ArchiveZ u=aq_mul(A,q),v=aq_mul(C,q);
        A=aq_add(u,aq_scale(B,a)); B=aq_add(B,aq_scale(u,a));
        C=aq_add(v,aq_scale(D,a)); D=aq_add(D,aq_scale(v,a));
    }
    return aq_div(B,D);
}
int main(void) {
    assert(zg_prepare(&table));
    static double turns[ZG_PREFIXES],defects[2*ZG_DEPTH];
    assert(zg_phase_prepare16(turns,defects));
    double curve=0.,rot=0.,worst=0.,sample=0.,mob=0.;
    for(unsigned d=1;d<=ZG_DEPTH;++d) {
        double angles[ZG_DEPTH]={0};
        assert(zg_hankel_angles(d,angles));
        unsigned per=(2u<<d)-2u;
        for(unsigned kind=0;kind<5;kind++) {
            if(kind==ZG_WREATH) continue;
            unsigned leaves=0;
            for(unsigned k=0;k<6*per;k++) {
                /* Check every prefix through 9. At higher depths include the
                   extreme words of every root and a spread of the interior. */
                if(d>9 && k%per && (k+1)%per && k%197)continue;
                ZgEdge e=zg_edge(&table,kind,d,k);
                assert(isfinite(e.a.x+e.a.y+e.b.x+e.b.y));
                assert(e.level>=1 && e.level<=d);
                unsigned node=k%per+2,root=k/per;
                if(e.level==d) ++leaves;
                if(node>=4) assert(dist(e.a,zg_edge(&table,kind,d,root*per+node/2-2).b)==0.);
                ZgEdge f=zg_edge(&table,kind,d,(k+per)%(6*per));
                rot=fmax(rot,dist(f.b,aq_mul(table.roots[1],e.b)));
                if(kind==ZG_MOBIUS) {
                    mob=fmax(mob,dist(e.b,aq_mul(table.roots[root],composition(node,e.level))));
                    assert(aq_norm(e.b)<1.);
                    double a=defects[e.level]/2.;
                    assert(ZG_RATIO*(1.+a)/(1.-a)<1.);
                    continue;
                }
                double alpha=root*ZG_PI/3.;
                ArchiveZ p=aq_scale(zg_unit(alpha),ZG_RADIUS);
                for(unsigned j=1;j<=e.level;j++){
                    unsigned n=node>>(e.level-j);
                    double turn=ZG_PI/7.+(ZG_PI/5.)*defects[j];
                    if(kind==ZG_GRADED) turn=ZG_PI/7.+(ZG_PI/5.)*sin(2.*ZG_PI*turns[n]);
                    if(kind==ZG_HANKEL) turn=angles[j-1];
                    alpha+=(n&1)?turn:-turn;
                    p=aq_add(p,aq_scale(zg_unit(alpha),pow(ZG_RATIO,j-1)));
                }
                worst=fmax(worst,dist(p,e.b));
            }
            assert(d>9?leaves>0:leaves==6u*(1u<<d));
        }
    }
    for(unsigned i=0;i<ZG_SAMPLES;i++) {
        ZgEdge e=zg_edge(&table,ZG_WREATH,9,i);
        assert(dist(e.b,zg_wreath(&table,9,(i+1)%ZG_SAMPLES))==0.);
        curve=fmax(curve,dist(e.a,fourier(9,2.*ZG_PI*i/ZG_SAMPLES)));
        ArchiveZ mid=aq_scale(aq_add(e.a,e.b),.5);
        sample=fmax(sample,dist(mid,fourier(9,2.*ZG_PI*(i+.5)/ZG_SAMPLES))*540./5.08);
        rot=fmax(rot,dist(aq_mul(table.roots[1],e.a),zg_wreath(&table,9,(i+ZG_SAMPLES/6)%ZG_SAMPLES)));
    }
    for(unsigned d=10;d<=ZG_DEPTH;d++) {
        unsigned n=zg_samples(d);
        assert(n==(6u<<(d-1))*32u);
        assert(dist(zg_edge(&table,ZG_WREATH,d,n-1).b,zg_wreath(&table,d,0))==0.);
        for(unsigned i=0;i<n;i+=397u) {
            ZgEdge e=zg_edge(&table,ZG_WREATH,d,i);
            curve=fmax(curve,dist(e.a,fourier(d,2.*ZG_PI*i/n)));
            ArchiveZ mid=aq_scale(aq_add(e.a,e.b),.5);
            sample=fmax(sample,dist(mid,fourier(d,2.*ZG_PI*(i+.5)/n))*540./5.08);
        }
    }
    printf("d=1..16 prefix geometry: direct error %.4g, rotation %.4g, Mobius order %.4g\n",worst,rot,mob);
    printf("Wreath error %.4g, maximum extra midpoint displacement %.6g px (each grid vs its midpoint refinement)\n",curve,sample);
    assert(worst<2e-13 && mob<2e-15 && rot<2e-13 && curve<1e-10 && sample<.1);
    assert(zg_count(ZG_TREE,9,6)==6132);
    puts("PASS all five CPU operators; depth 9 has 6132 segments, depth 16 has 786420");
    return 0;
}