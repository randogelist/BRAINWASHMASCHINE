#include "qft_wedge_batch.h"
#include <complex.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef long double complex C;

static C complex_value(QftWave v) { return (long double)v.re+I*(long double)v.im; }
static long double squared(C z) { return creall(z)*creall(z)+cimagl(z)*cimagl(z); }
static unsigned inside(C z,double cutoff) {
    return cabsl(z)>0.L && creall(z)>cutoff*cabsl(z);
}

/* Evaluate the same five maps using C complex arithmetic. Sector tests use
   the actual polar angle inequality and distances use both explicit roots. */
static QftQqrhSample direct(const QftQqrhMap *map,unsigned id,C z,unsigned depth,unsigned observe) {
    QftQqrhSample out={0};
    C k[2]={complex_value(map->constant[0]),complex_value(map->constant[1])};
    C gain=complex_value(map->gain),delay=0.L;
    unsigned last_branch=0;
    for (unsigned n=0;n<depth;++n) {
        C old=z;
        unsigned j=n%2;
        if (id==QFT_BASE_WEDGE_GATE) j=inside(z*z,map->cutoff[0])?0u:1u;
        switch(id) {
        case QFT_BASE_WEDGE_CLOVER: z=(z*z+k[0])*(z*z+k[1])+gain; break;
        case QFT_BASE_WEDGE_MIRROR: z=conjl(z)*conjl(z)+k[j]; break;
        case QFT_BASE_WEDGE_ECHO:
            z=z*z+k[j]-(7.L/16.L)*delay;
            if (n) delay=old;
            break;
        case QFT_BASE_WEDGE_FOLD: {
            C folded=fabsl(creall(z))+I*fabsl(cimagl(z));
            z=folded*folded+conjl(k[j]);
            break;
        }
        default: z=z*z+k[j]; break;
        }
        out.last2=(double)squared(z); out.steps=n+1;
        unsigned next=1-j;
        if (id==QFT_BASE_WEDGE_GATE) next=inside(z*z,map->cutoff[0])?0u:1u;
        C w=z/gain+map->cutoff[next];
        if (observe==QFT_QQRH_WEDGE) out.visits+=inside(w,map->cutoff[next]);
        if (observe==QFT_QQRH_ROOT) {
            C root=map->cutoff[next]+I*map->root_im[next];
            double d=(double)fminl(squared(w-root),squared(w-conjl(root)));
            if (!n || d<out.closest2) out.closest2=d;
        }
        if (observe==QFT_WEDGE_RETURN && n) {
            double d=(double)squared(z-old);
            if (n==1 || d<out.closest2) out.closest2=d;
        }
        if (observe==QFT_WEDGE_SWITCHES && n) out.visits+=j!=last_branch;
        last_branch=j;
        if (out.last2>16.) {out.escaped=1;break;}
    }
    return out;
}

static int agrees(QftQqrhSample a,QftQqrhSample b,double tolerance) {
    return a.steps==b.steps && a.escaped==b.escaped && a.visits==b.visits &&
           fabs(a.last2-b.last2)<=tolerance*(1.+b.last2) &&
           fabs(a.closest2-b.closest2)<=tolerance*(1.+b.closest2);
}

int main(void) {
    unsigned checks=0;
    for (unsigned preset=0;preset<3;++preset) {
        QftQqrhMap map=qft_qqrh_map(.5+.5*preset,1.8-.6*preset,.8,.6,.4-.2*preset,.25*preset);
        for (unsigned id=QFT_BASE_WEDGE_CLOVER;id<=QFT_BASE_WEDGE_GATE;++id)
            for (unsigned view=0;view<3;++view)
                for (unsigned depth=0;depth<=16;depth+=4)
                    for (int i=-4;i<=4;++i) for (int j=-3;j<=3;++j) {
                        double x=.31*i+.011,y=.32*j-.039;
                        unsigned o=qft_wedge_observer(id,view);
                        QftQqrhSample result=qft_wedge_evaluate(&map,id,x,y,depth,o);
                        QftQqrhSample reflected=qft_wedge_evaluate(&map,id,-x,-y,depth,o);
                        QftQqrhSample reference=direct(&map,id,(C)x+I*(long double)y,depth,o);
                        if (!agrees(result,reflected,0.) || !agrees(result,reference,1e-8)) {
                            fprintf(stderr,"Batch orbit mismatch: id=%u view=%u depth=%u seed=(%.3f,%.3f)\n",
                                    id,view,depth,x,y);
                            return EXIT_FAILURE;
                        }
                        ++checks;
                    }
    }
    printf("%u batch orbit, observer and pixel-pair checks passed.\n",checks);
    return EXIT_SUCCESS;
}
