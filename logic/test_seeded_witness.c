#include "qft_seeded_witness.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(int ok,const char *label) {
    if (!ok) { fprintf(stderr,"Seeded witness: %s\n",label);exit(1); }
}

typedef struct { long double x,y,z; } Point;
static long double wrap(long double x) {
    return x-3.L*floorl((x+1.5L)/3.L);
}
/* Reconstruct physical shear basis amplitudes and integrate Lambda^1/2
   of the field on a 16-point grid. Each cosine/sine basis is sqrt(2)
   after the multiplier; the highest product frequency is 4. */
static long double norm(const QftSeededWitnessMap *m,Point z,int ref) {
    if (ref==1) z.x-=1.;
    if (ref==2) z.y-=1.;
    long double h=m->elc*z.y-m->els*z.z;
    long double x=m->azc*z.x-m->azs*h;
    long double y=m->azs*z.x+m->azc*h;
    long double w=m->els*z.y+m->elc*z.z;
    long double sum=0.,tau=2.L*acosl(-1.L);
    for (unsigned j=0;j<16;++j) {
        long double a=tau*j/16.L;
        long double f=x*cosl(a)+y*sinl(a)+w*cosl(2.L*a);
        sum+=f*f;
    }
    return sum/8.L;
}

typedef struct { long double a,b,d; } Matrix;
static unsigned inertia(Matrix a) {
    long double center=.5L*(a.a+a.d);
    long double spread=hypotl(.5L*(a.a-a.d),a.b);
    long double hi=center+spread,lo=center-spread;
    return lo>0.?QFT_SW_POSITIVE:hi<0.?QFT_SW_NEGATIVE:hi>0.&&lo<0.?QFT_SW_INDEFINITE:QFT_SW_SINGULAR;
}
static Matrix pulse(const QftSeededWitnessMap *m,Matrix a,unsigned j) {
    long double theta=.5L*atan2l(m->b[j],m->a[j]),c=cosl(theta),s=sinl(theta);
    Matrix z={
        m->damping*(c*c*a.a-2.L*c*s*a.b+s*s*a.d),
        m->damping*(c*s*(a.a-a.d)+(c*c-s*s)*a.b),
        m->damping*(s*s*a.a+2.L*c*s*a.b+c*c*a.d)
    };
    long double phase=fabsl(z.a+m->c[j]);
    z.a+=2.L*m->d[j]*(1.L-2.L*fminl(phase,1.L));
    return z;
}
int main(void) {
    double margin;
    check(qft_sw_witness((QftSwPoint){1.,0.,0.},&margin)==2u,"zero boundary and strict witness");
    check(qft_sw_witness((QftSwPoint){.5,0.,0.},&margin)==1u,"off-center equality excludes");
    check(qft_sw_witness((QftSwPoint){.5+0x1p-52,0.,0.},&margin)==3u,"strict overlap");
    check(qft_sw_witness((QftSwPoint){0.,1.,0.},&margin)==4u,"orthogonal rescue");
    check(qft_sw_witness((QftSwPoint){0.,0.,1.},&margin)==0u,"equality outside all three");
    check(qft_sw_inertia((QftSwForm){1.,0.,1.},&margin)==QFT_SW_SINGULAR && margin==0.,"rank one equality");
    check(qft_sw_inertia((QftSwForm){1.,0.,1.-0x1p-52},&margin)==QFT_SW_POSITIVE,"strict positive cone");
    check(qft_sw_inertia((QftSwForm){1.,0.,1.+0x1p-52},&margin)==QFT_SW_INDEFINITE,"first negative eigenvalue");
    check(qft_sw_inertia((QftSwForm){-1.,0.,0.},&margin)==QFT_SW_NEGATIVE,"negative cone");
    for (unsigned id=0;id<2;++id) {
        QftSeededWitnessMap m=qft_seeded_witness_map(id,UINT64_MAX,1.,1.,.8,.6,.35,-.65);
        QftSeededWitnessMap same=qft_seeded_witness_map(id,UINT64_MAX,1.,1.,.8,.6,.35,-.65);
        QftSeededWitnessMap seeded=qft_seeded_witness_map(id,UINT64_C(0x7fffffffffffffff),1.,1.,.8,.6,.35,-.65);
        QftSeededWitnessMap time=qft_seeded_witness_map(id,UINT64_MAX,1.,1.,.8,.6,-.65,-.35);
        check(!memcmp(m.a,same.a,sizeof m.a) && !memcmp(m.d,same.d,sizeof m.d),"same seed exact replay");
        unsigned time_count=0,seed_count=0,levels=0;
        for (int i=-11;i<11;++i) for (int j=-10;j<=11;++j) {
            double x=i*.233+.017,y=j*.247-.032;
            unsigned level;
            if (id==QFT_SW_ATLAS) {
                QftSwPoint z=qft_sw_point(&m,x,y);
                Point ref={z.p,z.q,z.w};
                unsigned first=17,rescue=17;
                for (unsigned k=0;k<=16;++k) {
                    unsigned group=(norm(&m,ref,0)<1.L)+2u*(norm(&m,ref,1)<.25L)+4u*(norm(&m,ref,2)<.25L);
                    check(group==qft_sw_witness(z,&margin),"three physical Fourier quadratures");
                    if (first==17&&group) first=k;
                    if (rescue==17&&(group==2u||group==4u)) rescue=k;
                    if (k==16) break;
                    unsigned n=k&3u;
                    ref.x=wrap(ref.x+m.a[n]*ref.y*(1.L-2.L*fabsl(ref.y)/3.L)+m.c[n]);
                    ref.y=wrap(ref.y+m.b[n]*ref.x*(1.L-2.L*fabsl(ref.x)/3.L)-.5L*m.c[n]);
                    ref.z=m.damping*ref.z+m.d[n]*ref.x*ref.y;
                    qft_sw_mix(&m,&z,n);
                    check(fabsl(ref.x-z.p)+fabsl(ref.y-z.q)+fabsl(ref.z-z.w)<1.e-7L,"three-coordinate orbit");
                }
                check(qft_sw_atlas(&m,x,y,16,0).step==first&&qft_sw_atlas(&m,x,y,16,1).step==rescue,"strict first encounters");
                QftSwReading a=qft_sw_atlas(&m,x,y,16,2),b=qft_sw_atlas(&time,x,y,16,2),c=qft_sw_atlas(&seeded,x,y,16,2);
                time_count+=a.group!=b.group;seed_count+=a.group!=c.group; level=rescue;
            } else {
                QftSwForm f=qft_sw_initial_form(&m,x,y);
                Matrix ref={f.t+f.u,f.v,f.t-f.u};
                unsigned prev=QFT_SW_POSITIVE,changes=0,loss=17;
                for (unsigned k=0;k<16;++k) {
                    ref=pulse(&m,ref,k&3u); qft_sw_pulse(&m,&f,k&3u);
                    check(fabsl(f.t+f.u-ref.a)+fabsl(f.v-ref.b)+fabsl(f.t-f.u-ref.d)<1.e-7L,"matrix congruence and signed outer product");
                    unsigned group=inertia(ref);
                    check(group==qft_sw_inertia(f,&margin),"ordered analytic eigenvalues");
                    changes+=group!=prev;prev=group;
                    if (loss==17&&group!=QFT_SW_POSITIVE)loss=k+1;
                }
                check(qft_sw_sylvester(&m,x,y,16,1).switches==changes&&qft_sw_sylvester(&m,x,y,16,2).step==loss,"cone transitions");
                QftSwReading a=qft_sw_sylvester(&m,x,y,16,0),b=qft_sw_sylvester(&time,x,y,16,0),c=qft_sw_sylvester(&seeded,x,y,16,0);
                time_count+=a.group!=b.group;seed_count+=a.group!=c.group; level=loss;
            }
            levels|=1u<<level;
        }
        check(time_count>30&&seed_count>30,"both drive and high seed bit switch admission");
        check((levels&(levels-1u))!=0,"distinct encounter times");
        printf("Seeded witness %u passed, time changed %u/484 final labels; changing high seed bit changed %u; encounter mask %x\n",
               id,time_count,seed_count,levels);
    }
    return 0;
}
