#include "qft_quantum_pulses.h"
#include <stdio.h>
#include <stdlib.h>

static void check(int condition,const char *label) {
    if (!condition) {
        fprintf(stderr,"Quantum Geometry: %s\n",label);
        exit(EXIT_FAILURE);
    }
}

static int near(Pair a,Pair b,double tolerance) {
    Pair delta=qft_qg_sub(a,b);
    return dot(delta,delta)<=tolerance*tolerance;
}

/* Evaluate the historical quotient separately from the analytic differential. */
static Pair reference_kick(QftQgMap map,Pair z,Pair old,double rho) {
    Pair memory={rho*old.re+(1.-rho)*z.re,rho*old.im+(1.-rho)*z.im};
    Pair cg={memory.re,-memory.im};
    Pair n=qft_qg_sub(qft_qg_add(z,product(map.linear,memory)),
                      product(product(map.quadratic,cg),product(z,z)));
    Pair w=quotient(n,qft_qg_sub((Pair){1.,0.},product(product(map.pole,cg),z)));
    double r2=dot(w,w),theta=2.*atan(.5*map.phase_twist*r2/(1.+r2));
    return product((Pair){cos(theta),sin(theta)},w);
}

static void check_squeeze(void) {
    QftQgSqueeze squeeze=qft_qg_make_squeeze(.015);
    check(fabs(squeeze.a*squeeze.a-dot(squeeze.b,squeeze.b)-1.)<5e-16,"squeeze preserves area");
    const double theta=.39;
    Pair direction={cos(theta),sin(theta)},spin=product(direction,direction);
    const double radii[]={.3,.77,1.12,1.85};
    unsigned changed=0;
    for (unsigned kind=QFT_QG_JACOBIAN;kind<=QFT_QG_ECHO;++kind) {
        QftQgMap map=qft_qg_map(kind,1.12,.85,.67,.21,.006);
        for (unsigned view=0;view<3;++view) for (unsigned depth=0;depth<=16;++depth) {
            for (size_t i=0;i<sizeof radii/sizeof radii[0];++i) {
                Pair radial={radii[i],0.},seed=qft_qg_scale(direction,radii[i]);
                QftQgSqueezePrefix radial_prefix=qft_qg_squeeze_begin(&map,radial,depth,view);
                QftQgSqueezePrefix lab_prefix=qft_qg_squeeze_begin(&map,seed,depth,view);
                QftQgReading a=qft_qg_squeeze_finish(&map,&radial_prefix,squeeze,direction,depth,view);
                QftQgReading b=qft_qg_squeeze_finish(&map,&lab_prefix,squeeze,(Pair){1.,0.},depth,view);
                QftQgReading zero=qft_qg_squeeze_finish(&map,&radial_prefix,qft_qg_make_squeeze(0.),direction,depth,view);
                QftQgReading baseline=qft_qg_evaluate(&map,radial,depth,view);
                check(zero.samples==baseline.samples && near(zero.value,baseline.value,1e-14),"zero squeeze recovers the orbit");
                Pair rotated=a.value;
                if (kind==QFT_QG_JACOBIAN && view!=1) rotated=product(rotated,spin);
                if (kind==QFT_QG_ECHO && view==2) rotated=product(rotated,direction);
                check(a.samples==b.samples && near(rotated,b.value,3e-10),"shared prefix agrees with lab-frame trajectory");
                changed+=!near(a.value,zero.value,1e-8);
            }
        }
    }
    check(changed>0,"squeezed trajectory changes the diagnostics");
}

static void check_pulses(void) {
    const Pair samples[]={{.13,.37},{-.83,.22},{.96,.79},{1.15,.42},{-1.11,-.73}};
    const double strength=.018,h=0x1p-19;
    for (unsigned kind=QFT_QG_PULSE_LENS;kind<=QFT_QG_PULSE_VORTEX;++kind) {
        unsigned changed=0;
        for (size_t i=0;i<sizeof samples/sizeof samples[0];++i) {
            Pair z=samples[i];
            QftQgPulseJet a=qft_qg_lab_pulse(kind,strength,z);
            QftQgPulseJet negative=qft_qg_lab_pulse(kind,strength,qft_qg_scale(z,-1.));
            check(near(a.z,qft_qg_scale(negative.z,-1.),4e-15),"pulse preserves half-turn symmetry");
            check(fabs(dot(a.p,a.p)-dot(a.s,a.s)-1.)<2e-15,"pulse preserves area");
            Pair dx=qft_qg_scale(qft_qg_sub(qft_qg_lab_pulse(kind,strength,(Pair){z.re+h,z.im}).z,
                                           qft_qg_lab_pulse(kind,strength,(Pair){z.re-h,z.im}).z),.5/h);
            Pair dy=qft_qg_scale(qft_qg_sub(qft_qg_lab_pulse(kind,strength,(Pair){z.re,z.im+h}).z,
                                           qft_qg_lab_pulse(kind,strength,(Pair){z.re,z.im-h}).z),.5/h);
            Pair d=qft_qg_sub(a.p,a.s);
            check(near(dx,qft_qg_add(a.p,a.s),1e-9) && near(dy,(Pair){-d.im,d.re},1e-9),
                  "pulse Wirtinger differential matches finite differences");
            changed+=!near(a.z,z,1e-8);
        }
        check(changed>0,"nonzero pulse moves a state");
    }
}

int main(void) {
    check_squeeze();
    check_pulses();
    const Pair seeds[]={{.17,.23},{-.51,.88},{1.07,-.32},{-1.11,-.73}};
    const double twists[]={0.,.006,-.02,.02};
    for (size_t t=0;t<sizeof twists/sizeof twists[0];++t)
    for (unsigned kind=QFT_QG_JACOBIAN;kind<=QFT_QG_ECHO;++kind) {
        QftQgMap map=qft_qg_map(kind,1.37,.54,.79,.22,twists[t]);
        double rho=kind==QFT_QG_ECHO?.86:0.;
        Pair old={-.3,.27};
        for (size_t i=0;i<sizeof seeds/sizeof seeds[0];++i) {
            Pair z=seeds[i];
            const double h=0x1p-19;
            QftQgStep s=qft_qg_step(&map,z,old);
            check(s.accepted && near(s.z,reference_kick(map,z,old,rho),2e-15),"kick and angular twist");
            QftQgMap neutral=map;
            neutral.phase_twist=0.;
            Pair w=qft_qg_step(&neutral,z,old).z;
            check(fabs(dot(w,w)-dot(s.z,s.z))<=5e-15,"twist preserves the kick radius");
            if (twists[t]!=0.) check(!near(w,s.z,1e-8),"nonzero twist changes the kick angle");
            Pair p=quotient(s.p,s.den),q=quotient(s.s,s.den);
            Pair p_minus_q=qft_qg_sub(p,q);
            Pair dx=qft_qg_scale(qft_qg_sub(reference_kick(map,(Pair){z.re+h,z.im},old,rho),
                                           reference_kick(map,(Pair){z.re-h,z.im},old,rho)),.5/h);
            Pair dy=qft_qg_scale(qft_qg_sub(reference_kick(map,(Pair){z.re,z.im+h},old,rho),
                                           reference_kick(map,(Pair){z.re,z.im-h},old,rho)),.5/h);
            check(near(dx,qft_qg_add(p,q),5e-9) && near(dy,(Pair){-p_minus_q.im,p_minus_q.re},5e-9),
                  "Wirtinger differential with fixed incoming memory");
            for (unsigned view=0;view<3;++view) {
                QftQgReading a=qft_qg_evaluate(&map,z,16,view);
                QftQgReading b=qft_qg_evaluate(&map,(Pair){-z.im,z.re},16,view);
                Pair expected=a.value;
                if (kind==QFT_QG_JACOBIAN && view!=1) expected=qft_qg_scale(expected,-1.);
                if (kind==QFT_QG_ECHO && view==2) expected=(Pair){-expected.im,expected.re};
                check(a.samples==b.samples && near(expected,b.value,3e-10),"quarter-turn covariance");
            }
        }
        QftQgMap identity=qft_qg_map(kind,1.,1.,0.,0.,0.);
        for (unsigned view=0;view<3;++view) {
            QftQgReading reading=qft_qg_evaluate(&identity,seeds[0],4,view);
            double expected=kind==QFT_QG_BARGMANN && view==2?1.:0.;
            check(near(reading.value,(Pair){expected,0.},2e-15),"zero-kick identity");
        }
    }
    puts("PASS Quantum Geometry: quotient, phase-twist differential, radius preservation, covariance, squeezed prefix, pulse jets and zero kick");
    return EXIT_SUCCESS;
}
