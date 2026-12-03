#include "qft_dynamic_substitution.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct { unsigned char bit[64]; } Sites;
typedef struct { Sites joint,right,left; } Experiment;

static void check(int ok,const char *label) {
    if(!ok) { fprintf(stderr,"Echo Lattice: %s\n",label); exit(1); }
}

static QftEchoWord pack(Sites s) {
    QftEchoWord word=0;
    for(unsigned i=0;i<64;++i) word|=(QftEchoWord)s.bit[i]<<i;
    return word;
}

/* Index the elementary rule's eight-bit truth table separately on each
   active site. Each sweep reads an array copy of the preceding state. */
static Sites direct_sweep(Sites s,unsigned parity) {
    static const unsigned char rule[8]={0,1,1,0,1,1,0,0};
    Sites output=s;
    for(unsigned i=parity;i<64;i+=2)
        output.bit[i]=rule[4u*s.bit[(i+63u)%64u]+2u*s.bit[i]+s.bit[(i+1u)%64u]];
    return output;
}

static Sites direct_step(Sites s) { return direct_sweep(direct_sweep(s,0),1); }

static void direct_history(Experiment *history,double linear,double quadratic,unsigned ring) {
    Experiment e={0};
    for(unsigned i=0;i<=ring;++i) {
        int right=4+2*(int)(4.*linear)+(int)i*(8+2*(int)ring);
        int left=39+2*(int)(4.*quadratic)-(int)i*(6+2*(int)ring);
        for(int j=0;j<2;++j) {
            e.right.bit[(right+j+64)%64]=1;
            e.left.bit[(left+j+64)%64]=1;
        }
    }
    for(unsigned i=0;i<64;++i) e.joint.bit[i]=e.left.bit[i]^e.right.bit[i];
    for(unsigned n=0;n<QFT_ECHO_ROWS;++n) {
        history[n]=e;
        e.joint=direct_step(e.joint); e.right=direct_step(e.right); e.left=direct_step(e.left);
    }
}

static QftEchoSample indicator(const Experiment *history,unsigned n,unsigned i,unsigned lag,unsigned view) {
    const Experiment *e=history+n;
    unsigned here=e->joint.bit[i];
    if(view==QFT_ECHO_OCCUPATION) {
        unsigned left=e->joint.bit[(i+63)%64],right=e->joint.bit[(i+1)%64];
        unsigned east=here && ((i&1u)?left:right),west=here && ((i&1u)?right:left);
        return (QftEchoSample){east&&!west,west&&!east,here&&east==west};
    }
    if(view==QFT_ECHO_COLLISION) {
        unsigned isolated=e->left.bit[i]^e->right.bit[i];
        return (QftEchoSample){here&&!isolated,isolated&&!here,here&&isolated};
    }
    unsigned old=history[n-lag].joint.bit[i];
    return (QftEchoSample){here&&!old,old&&!here,here&&old};
}

static QftEchoSample direct_sample(Experiment history[3][QFT_ECHO_ROWS],const QftDynamicSubstitutionMap *m,
                                    double x,double y,unsigned depth,unsigned view) {
    unsigned lane=(unsigned)((y+3.)/2.);
    double cell=(x+3.)*64./6.,f=cell-floor(cell);
    double t=m->clock[lane]+(y+3.-2.*lane)*depth;
    unsigned n=(unsigned)t,i=(unsigned)cell%64,j=(i+1u)%64,lag=2+depth/4;
    double spatial=3*f*f-2*f*f*f,temporal=t-n;
    double weights[4]={(1.-spatial)*(1.-temporal),spatial*(1.-temporal),
                       (1.-spatial)*temporal,spatial*temporal};
    QftEchoSample values[4]={indicator(history[lane],n,i,lag,view),indicator(history[lane],n,j,lag,view),
        indicator(history[lane],n+1,i,lag,view),indicator(history[lane],n+1,j,lag,view)};
    QftEchoSample value={0};
    for(unsigned a=0;a<4;++a) {
        value.a+=weights[a]*values[a].a; value.b+=weights[a]*values[a].b; value.c+=weights[a]*values[a].c;
    }
    return value;
}

static int matches(QftEchoSample a,QftEchoSample b) {
    return fabs(a.a-b.a)<6e-14 && fabs(a.b-b.b)<6e-14 && fabs(a.c-b.c)<6e-14;
}

int main(void) {
    check(sizeof(QftDynamicSubstitutionMap)<=3000,"history kernel argument below 3 kB");
    for(unsigned i=0;i<65536;++i) {
        QftEchoWord a=i*0x9e3779b97f4a7c15ULL;
        check(qft_echo_reverse(qft_echo_step(a))==a && qft_echo_step(qft_echo_reverse(a))==a,
              "both directions invert the staggered permutation");
    }
    QftEchoWord right=qft_echo_packet(14),left=qft_echo_packet(39),joint=right^left;
    for(unsigned n=0;n<8;++n) {
        right=qft_echo_step(right); left=qft_echo_step(left); joint=qft_echo_step(joint);
        check(right==qft_echo_packet(14+2*(n+1)) && left==qft_echo_packet(39-2*(n+1)),"isolated pair velocities");
        if(n==6) check(joint==(1ULL<<27),"two packets collide into a single occupied site");
    }
    check(joint==(qft_echo_packet(28)^qft_echo_packet(25)) && joint!=(right^left),
          "outgoing packets retain a one-generation phase delay");
    unsigned rows=0,samples=0,changing[3]={0};
    for(unsigned setting=0;setting<5;++setting) {
        double linear=.5*setting,quadratic=2.-.5*setting,phase=.25*setting;
        double tr=.5*cos(phase),ti=.5*sin(phase);
        QftDynamicSubstitutionMap m=qft_dynamic_substitution_map(linear,quadratic,cos(phase),sin(phase),tr,ti);
        QftDynamicSubstitutionMap moved=qft_dynamic_substitution_map(linear,quadratic,cos(phase),sin(phase),
                                         .5*cos(phase+.00098174770424681),.5*sin(phase+.00098174770424681));
        Experiment history[3][QFT_ECHO_ROWS];
        for(unsigned lane=0;lane<3;++lane) {
            direct_history(history[lane],linear,quadratic,lane);
            for(unsigned n=0;n<QFT_ECHO_ROWS;++n) {
                Experiment *e=&history[lane][n];
                check(m.history[lane][n].joint==pack(e->joint) &&
                      m.history[lane][n].defect==(pack(e->right)^pack(e->left)^pack(e->joint)),
                      "all packed generation masks match three independent truth-table evolutions");
                ++rows;
            }
        }
        for(unsigned j=0;j<37;++j) for(unsigned i=0;i<53;++i) for(unsigned view=0;view<3;++view) {
            double x=6.*(i+.375)/53.-3.,y=6.*(j+.625)/37.-3.;
            unsigned depth=1u+(i*3+j)%16u;
            QftEchoSample q=qft_dynamic_substitution_sample(&m,x,y,depth,view);
            check(matches(q,direct_sample(history,&m,x,y,depth,view)),"site/generation blend matches direct observations");
            check(matches(q,qft_dynamic_substitution_sample(&m,x+6.,y-6.,depth,view)),"periodic display chart");
            QftEchoSample shifted=qft_dynamic_substitution_sample(&moved,x,y,depth,view);
            changing[view]+=!matches(q,shifted);
            ++samples;
        }
        QftEchoSample zero=qft_dynamic_substitution_sample(&m,-3.,-3.,0,0);
        check(zero.a==0. && zero.b==0. && zero.c==0.,"empty horizon");
    }
    check(changing[0]>100 && changing[1]>100 && changing[2]>100,"all three views change on a 2.5 ms clock step");
    printf("PASS echo lattice: %u exact histories, %u sampled observables, 65536 inverse pairs; tick changes %u/%u/%u\n",
           rows,samples,changing[0],changing[1],changing[2]);
    return 0;
}
