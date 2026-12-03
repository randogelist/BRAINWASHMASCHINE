#include "qft_seeded_orbits.h"
#include <complex.h>
#include <stdio.h>
#include <stdlib.h>

static void check(int ok,const char *label) {
    if(!ok) { fprintf(stderr,"Seeded orbits: %s\n",label); exit(1); }
}
static long double mag2(long double complex z) {
    return creall(z)*creall(z)+cimagl(z)*cimagl(z);
}

static QftSeededOrbitSample direct_relay(const QftSeededOrbitsMap *m,long double x,long double y,unsigned n) {
    QftSeededOrbitSample out={0};
    out.address=.5; out.last=3;
    long double complex z=x+I*y;
    for(unsigned t=0;t<n;++t) {
        long double best=-INFINITY;
        unsigned active=3;
        for(unsigned j=0;j<3;++j) {
            const QftRelayDisk *a=m->op.relay+j;
            long double complex center=(long double)a->x+I*(long double)a->y;
            long double slack=a->r2-mag2(z-center);
            if(slack>best) best=slack;
            if(active==3 && slack>0) active=j;
        }
        out.slack=(double)best;
        if(active==3) break;
        const QftRelayDisk *a=m->op.relay+active;
        z=((long double)a->real+I*(long double)a->imag)*(z-((long double)a->x+I*(long double)a->y))+
          ((long double)a->tx+I*(long double)a->ty);
        if(t && active!=out.last) ++out.switches;
        out.last=active;
        out.word=out.word*3+active;
        out.address=(out.address+active)/3.;
        ++out.admitted;
    }
    out.x=(double)creall(z); out.y=(double)cimagl(z);
    return out;
}

/* Recover the disk automorphism and force separately from A,B,C. All
   dynamics use unrestricted affine complex quotients in long double. */
static QftSeededOrbitSample direct_schur(const QftSeededOrbitsMap *m,long double x,long double y,unsigned n) {
    QftSeededOrbitSample out={0};
    long double complex z=x+I*y;
    for(unsigned j=0;j<n;++j) {
        const QftSchurStage *k=m->op.schur+(j%4u);
        long double complex a=(long double)k->ar+I*(long double)k->ai,b=(long double)k->br+I*(long double)k->bi;
        long double complex c=(long double)k->cr+I*(long double)k->ci,root=-conjl(c);
        long double complex rotation=(a-b*c)/(1.L-mag2(root)),force=b+rotation*root;
        check(mag2(root)<1.L && fabsl(mag2(rotation)-1.L)<2e-14L,"Schur disk coefficient and unit rotation");
        long double complex w=z*z;
        z=rotation*(w-root)/(1.L-conjl(root)*w)+force;
        long double nn=mag2(z);
        out.slack=(double)((1.L-nn)/(1.L+nn));
        if(nn>=1.L) break;
        ++out.admitted;
    }
    long double den=1.L+mag2(z);
    out.x=(double)(2.L*creall(z)/den); out.y=(double)(2.L*cimagl(z)/den);
    return out;
}

/* Multiply explicit 2x2 matrices. The projective seed slope is applied
   afterwards, independently of the scalar transfer recurrence. */
static QftSeededOrbitSample direct_cone(const QftSeededOrbitsMap *m,long double e,long double slope,unsigned n) {
    QftSeededOrbitSample out={0};
    long double A=1,B=0,C=0,D=1,u=1,v=slope;
    unsigned loss=0;
    for(unsigned j=0;j<n;++j) {
        long double a=(e-m->op.potential[j])*A-C,b=(e-m->op.potential[j])*B-D;
        C=A; D=B; A=a; B=b;
        long double next=A+B*slope;
        v=C+D*slope;
        out.switches+=(next<0)!=(u<0);
        u=next;
        int inside=(u>fabsl(v) || -u>fabsl(v));
        out.word=2u*out.word+(unsigned)inside;
        if(!inside) loss=1;
        if(!loss) ++out.admitted;
    }
    long double d=u*u+v*v;
    if(n) out.slack=(double)((u*u-v*v)/d);
    out.x=(double)(2.L*u*v/d); out.y=u<0?-1.:1.;
    return out;
}

static QftSeededOrbitSample actual(const QftSeededOrbitsMap *m,double x,double y,unsigned depth) {
    if(m->variant==QFT_SEEDED_RELAY) return qft_seeded_relay(m,x,y,depth);
    if(m->variant==QFT_SEEDED_SCHUR) return qft_seeded_schur(m,x,y,depth);
    return qft_seeded_cone(m,x,y,depth);
}

static void boundaries(void) {
    QftSeededOrbitsMap m={0};
    m.op.relay[0]=(QftRelayDisk){0,0,1,1,0,0,0};
    for(unsigned k=1;k<3;++k) m.op.relay[k].x=4.;
    double inside=nextafter(1.,0.),outside=nextafter(1.,2.);
    QftSeededOrbitSample a=qft_seeded_relay(&m,1.,0.,1),b=qft_seeded_relay(&m,inside,0.,1);
    check(a.slack==0. && a.admitted==0 && b.slack>0. && b.admitted==1,"open witness radius and inner ULP");
    a=qft_seeded_relay(&m,outside,0.,1);
    check(a.slack<0. && !a.admitted,"outer ULP of witness");
    m.op.relay[1]=m.op.relay[0]; m.op.relay[1].tx=9.;
    check(qft_seeded_relay(&m,.5,0.,2).last==0,"priority on overlap");
    m=(QftSeededOrbitsMap){0};
    for(unsigned j=0;j<4;++j) m.op.schur[j].ar=1.;
    a=qft_seeded_schur(&m,1.,0.,1); b=qft_seeded_schur(&m,inside,0.,1);
    check(!a.admitted && a.slack==0. && b.admitted && b.slack>0. &&
          qft_seeded_schur(&m,outside,0.,1).slack<0.,"open Schur unit circle and adjacent binary64 seeds");
    m.op.schur[0]=(QftSchurStage){1.,0.,-.25,0.,-.25,0.};
    a=qft_seeded_schur(&m,2.,0.,1);
    check(a.admitted==0 && a.slack==-1. && a.x==0. && a.y==0.,"Schur pole is outside");
    m=(QftSeededOrbitsMap){0};
    for(int sign=-1;sign<=1;sign+=2) {
        a=qft_seeded_cone(&m,sign,0.,1);
        b=qft_seeded_cone(&m,sign*outside,0.,1);
        check(!a.admitted && a.slack==0. && b.admitted && b.slack>0. &&
              qft_seeded_cone(&m,sign*inside,0.,1).slack<0.,"both strict cone sheets and one-ULP neighbors");
    }
    a=qft_seeded_cone(&m,1.,0.,3);
    check(a.admitted==0 && a.word==1u && a.switches==1,"cone orbit reenters after first failure");
}

/* Let x=1-2^-53, t=2^-26, b=2^-79 and y=t-b. In exact arithmetic
   1-x²-y²=2tb-2^-106-b²=3*2^-106-2^-158. Choosing y=t gives
   -2^-106 instead. These values resolve opposite sides of the same circle. */
static void critical_cancellation(void) {
    double x=0x1.fffffffffffffp-1;
    const double y[2]={0x1.fffffffffffffp-27,0x1p-26};
    const long double gap[2]={3.L*0x1p-106L-0x1p-158L,-0x1p-106L};
    for(unsigned k=0;k<2;++k) {
        QftSeededOrbitsMap m={0};
        m.op.relay[0]=(QftRelayDisk){0,0,1,1,0,0,0};
        m.op.relay[1].x=4.; m.op.relay[2].x=5.;
        QftSeededOrbitSample a=qft_seeded_relay(&m,x,y[k],1);
        check(a.admitted==(k==0) && a.slack==(double)gap[k],"off-axis analytic relay gap and admission");
        m=(QftSeededOrbitsMap){0};
        /* z=0 with R=1,a=0,h=(x,y) has lift (x+i y,1). */
        m.op.schur[0]=(QftSchurStage){1.,0.,x,y[k],0.,0.};
        a=qft_seeded_schur(&m,0.,0.,1);
        check(a.admitted==(k==0) && a.slack==(double)(gap[k]/(2.L-gap[k])),
              "off-axis analytic Schur gap and admission");
    }
}

int main(void) {
    critical_cancellation();
    boundaries();
    unsigned comps=0;
    double worst[3]={0};
    for(unsigned variant=0;variant<3;++variant) {
        unsigned changed_seed=0,changed_time=0;
        for(unsigned preset=0;preset<5;++preset) {
            uint64_t seed=UINT64_C(0xe374ea9eb12f0662)*preset;
            double theta=preset*.77,linear=(preset&1u)?2.:0.,quadratic=(preset&2u)?2.:0.;
            double tr=cos(theta),ti=sin(theta);
            QftSeededOrbitsMap m=qft_seeded_orbits_map(variant,seed,linear,quadratic,cos(theta),sin(theta),tr,ti);
            QftSeededOrbitsMap again=qft_seeded_orbits_map(variant,seed,linear,quadratic,cos(theta),sin(theta),tr,ti);
            QftSeededOrbitsMap different=qft_seeded_orbits_map(variant,seed+1,linear,quadratic,cos(theta),sin(theta),tr,ti);
            QftSeededOrbitsMap moved=qft_seeded_orbits_map(variant,seed,linear,quadratic,cos(theta),sin(theta),-ti,tr);
            for(unsigned j=0;j<29;++j) for(unsigned i=0;i<37;++i) {
                double x=(6.*(i+.375)/37.-3.)*m.scale;
                double y=(6.*(j+.625)/29.-3.)*(variant==QFT_SEEDED_CONE?.58:m.scale);
                unsigned depths[]={0,1,4,8,16};
                for(unsigned di=0;di<5;++di) {
                    unsigned n=depths[di];
                    QftSeededOrbitSample a=actual(&m,x,y,n);
                    QftSeededOrbitSample ref=variant==0?direct_relay(&m,x,y,n):
                                              variant==1?direct_schur(&m,x,y,n):direct_cone(&m,x,y,n);
                    check(a.admitted==ref.admitted && a.word==ref.word && a.switches==ref.switches &&
                          a.last==ref.last,"first loss, itinerary, witness handoffs or sheet changes");
                    double error=fabs(a.x-ref.x)+fabs(a.y-ref.y)+fabs(a.slack-ref.slack)+fabs(a.address-ref.address);
                    if(error>worst[variant]) worst[variant]=error;
                    check(error<2e-6,"independent terminal data and normalized margins");
                    ++comps;
                }
                QftSeededOrbitSample a=actual(&m,x,y,16),z=actual(&again,x,y,16);
                check(a.x==z.x && a.y==z.y && a.slack==z.slack && a.admitted==z.admitted && a.word==z.word,
                      "fixed seed reproduces operator observations");
                z=actual(&different,x,y,16); changed_seed+=a.admitted!=z.admitted || a.word!=z.word;
                z=actual(&moved,x,y,16); changed_time+=a.admitted!=z.admitted || a.word!=z.word;
            }
        }
        check(changed_seed>200 && changed_time>200,"seed and clock change actual admission histories");
    }
    printf("PASS seeded orbits: %u independent comparisons, peak observation errors %.3g / %.3g / %.3g\n",
           comps,worst[0],worst[1],worst[2]);
    return 0;
}
