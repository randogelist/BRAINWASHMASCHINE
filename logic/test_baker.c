#include "qft_baker.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct { long double x,y; } RefPoint;
typedef struct { unsigned survived,word; long double position; } RefLeg;

static void check(int ok,const char *label) {
    if(!ok) { fprintf(stderr,"Open baker: %s\n",label); exit(1); }
}

static long double wrap(long double t) { return t-floorl(t); }

static long double bend(long double t) {
    /* Independent expanded form about the left endpoint of the cell. */
    return t*(-2.L+t*(6.L-4.L*t));
}

static RefPoint inverse_chart(const QftBakerMap *m,QftBakerPoint sample) {
    long double v=wrap(sample.y-m->bend_y*bend(sample.x));
    long double u=wrap(sample.x-m->bend_x*bend(v));
    return (RefPoint){u,v};
}

static long double circular_distance(long double a,long double b) {
    return fabsl(remainderl(a-b,1.L));
}

/* Apply both components of the full two-dimensional strip map with
   long-double division; the inverse expands the horizontal strip. */
static int full_step(const QftBakerMap *m,RefPoint *p,int backward,unsigned *digit) {
    long double a=backward?p->y:p->x,b=backward?p->x:p->y;
    long double origin=0.L,width=m->left;
    if(a>=m->right_start) {
        origin=m->right_start;width=1.L-origin;*digit=1;
    } else if(a<m->left) {
        *digit=0;
    } else return 0;
    long double expanded=(a-origin)/width,compressed=origin+width*b;
    *p=backward?(RefPoint){compressed,expanded}:(RefPoint){expanded,compressed};
    return 1;
}

static RefLeg full_leg(const QftBakerMap *m,RefPoint point,int backward,unsigned depth) {
    RefLeg l={0,0,0.L};
    unsigned digit;
    while(l.survived<depth && full_step(m,&point,backward,&digit)) {
        l.word=(l.word<<1)|digit;
        ++l.survived;
    }
    l.position=backward?point.y:point.x;
    if(l.survived<depth) l.position=(l.position-m->left)/(m->right_start-m->left);
    return l;
}

static void check_leg(QftBakerLeg value,RefLeg direct) {
    check(value.word==direct.word && value.survived==direct.survived,"full map agrees with separable branch word");
    check(fabsl(value.position-direct.position)<2e-7L,"escape coordinate agrees with direct map");
}

static void check_cylinders(const QftBakerMap *m) {
    enum { depth=8 };
    long double total=0.L;
    for(unsigned path=0;path<(1u<<depth);++path) {
        long double start=0.L,width=1.L;
        for(unsigned j=0;j<depth;++j) {
            unsigned bit=(path>>(depth-1u-j))&1u;
            if(bit) { start+=width*m->right_start; width*=1.L-m->right_start; }
            else width*=m->left;
        }
        total+=width;
        QftBakerLeg leg=qft_baker_leg(m,(double)(start+.5L*width),depth);
        check(leg.survived==depth && leg.word==path,"every ordered symbolic cylinder survives");
    }
    long double predicted=powl(1.L+m->left-m->right_start,depth);
    check(fabsl(total-predicted)<3e-15L,"sum of cylinder widths, hence product repeller area");
}

int main(void) {
    QftBakerMap m=qft_baker_map(1.,1.,.8,.6,.3125,-.375);
    QftBakerMap moved=qft_baker_map(1.,1.,.8,.6,-.375,.3125);
    unsigned changed=0,comparisons=0;
    check(qft_baker_wrap(-0x1p-70)<1. && qft_baker_wrap(-.5)==.5 && qft_baker_wrap(1.)==0.,
          "half-open periodic coordinate");
    check(qft_baker_leg(&m,m.left,1).survived==0 &&
          qft_baker_leg(&m,nextafter(m.left,0.),1).survived==1 &&
          qft_baker_leg(&m,nextafter(m.right_start,0.),1).survived==0 &&
          qft_baker_leg(&m,m.right_start,1).word==1,"central opening includes only its left endpoint");
    check(qft_baker_leg(&m,0.,0).survived==0 && qft_baker_leg(&m,0.,20).survived==16,
          "zero depth and maximum depth");
    for(unsigned shape=0;shape<4;++shape) for(unsigned i=0;i<16;++i) {
        double theta=0x1.921fb54442d18p+2*i/16.;
        QftBakerMap bound=qft_baker_map(shape&1?2.:0.,shape&2?2.:0.,1.,0.,cos(theta),sin(theta));
        check(bound.left>0. && bound.left<bound.right_start && bound.right_start<1.,"open disjoint strips");
        check_cylinders(&bound);
    }
    for(unsigned i=0;i<51;++i) for(unsigned j=0;j<41;++j) {
        double sx=-3.+6.*(i+.375)/51.,sy=-3.+6.*(j+.625)/41.;
        QftBakerPoint p=qft_baker_chart(&m,sx,sy);
        RefPoint initial={p.x,p.y},direct=initial;
        RefPoint unbent=inverse_chart(&m,p);
        check(circular_distance(unbent.x,.5L+(m.cosine*sx-m.sine*sy)/6.L)<2e-15 &&
              circular_distance(unbent.y,.5L+(m.sine*sx+m.cosine*sy)/6.L)<2e-15,"reversible display shears");
        unsigned digit,back_digit;
        if(full_step(&m,&direct,0,&digit)) {
            check(full_step(&m,&direct,1,&back_digit) && digit==back_digit &&
                  fabsl(initial.x-direct.x)<2e-15 && fabsl(initial.y-direct.y)<2e-15,"full step and inverse");
        }
        for(unsigned n=0;n<=16;++n) {
            check_leg(qft_baker_leg(&m,p.x,n),full_leg(&m,initial,0,n));
            check_leg(qft_baker_leg(&m,p.y,n),full_leg(&m,initial,1,n));
            comparisons+=2;
        }
        /* Hold the canonical coordinates fixed, excluding the moving display chart. */
        changed+=qft_baker_leg(&m,p.x,8).survived!=qft_baker_leg(&moved,p.x,8).survived;
    }
    double weight=1.+m.left-m.right_start,next_weight=1.+moved.left-moved.right_start;
    check(fabs(weight-next_weight)>.01 && changed>100,"loop changes hole width and symbolic escape times");
    printf("PASS open baker: %u direct forward/inverse words, %u changed lifetimes, one-step survivor area %.8f -> %.8f\n",
           comparisons,changed,weight*weight,next_weight*next_weight);
    return 0;
}
