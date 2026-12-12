#ifndef QFT_QUANTUM_PULSES_H
#define QFT_QUANTUM_PULSES_H
#include "qft_quantum_geometry.h"

enum { QFT_QG_PULSE_LENS, QFT_QG_PULSE_OCTUPOLE, QFT_QG_PULSE_CROSSED,
       QFT_QG_PULSE_ELLIPTIC, QFT_QG_PULSE_VORTEX };
typedef struct { Pair z,p,s; } QftQgPulseJet;

#ifdef __HIP_DEVICE_COMPILE__
#define QFT_QG_PULSE_FN static __attribute__((device)) inline
#define QFT_QG_PULSE_SQRT(x) __builtin_sqrt(x)
#else
#define QFT_QG_PULSE_FN static inline
#define QFT_QG_PULSE_SQRT(x) sqrt(x)
#endif

QFT_QG_PULSE_FN QftQgPulseJet qft_qg_vertical_kick(Pair z,double shift,double slope) {
    return (QftQgPulseJet){{z.re,z.im+shift},{1.,.5*slope},{0.,.5*slope}};
}

QFT_QG_PULSE_FN QftQgPulseJet qft_qg_pulse_compose(QftQgPulseJet first,QftQgPulseJet second) {
    return (QftQgPulseJet){
        second.z,
        qft_qg_add(product(second.p,first.p),product(second.s,qft_qg_conj(first.s))),
        qft_qg_add(product(second.p,first.s),product(second.s,qft_qg_conj(first.p)))
    };
}

/* Each map is odd and area-preserving in the lab coordinates. The
   derivatives describe the map itself, before composition with the kick. */
QFT_QG_PULSE_FN QftQgPulseJet qft_qg_lab_pulse(unsigned kind,double strength,Pair z) {
    if (kind==QFT_QG_PULSE_LENS)
        return qft_qg_vertical_kick(z,-strength*z.re,-strength);
    if (kind==QFT_QG_PULSE_OCTUPOLE) {
        double x2=z.re*z.re,inv=1./(1.+x2),factor=-strength*x2*inv;
        return qft_qg_vertical_kick(z,factor*z.re,factor*(3.+x2)*inv);
    }
    if (kind==QFT_QG_PULSE_CROSSED) {
        double y2=z.im*z.im,inv=1./(1.+y2),slope=strength*(1.-y2)*inv*inv;
        QftQgPulseJet horizontal={{z.re+strength*z.im*inv,z.im},{1.,-.5*slope},{0.,.5*slope}};
        double x=horizontal.z.re,x2=x*x;
        inv=1./(1.+x2);
        QftQgPulseJet vertical=qft_qg_vertical_kick(horizontal.z,-strength*x*inv,-strength*(1.-x2)*inv*inv);
        return qft_qg_pulse_compose(horizontal,vertical);
    }
    if (kind==QFT_QG_PULSE_ELLIPTIC) {
        /* Conjugate a Cayley rotation by diag(1.6,1/1.6). */
        const double axis2=2.56;
        double t=.5*strength,inv=1./(1.+t*t),c=(1.-t*t)*inv,s=2.*t*inv;
        double b=-s/axis2,d=s*axis2;
        return (QftQgPulseJet){{c*z.re+b*z.im,d*z.re+c*z.im},{c,.5*(d-b)},{0.,.5*(d+b)}};
    }

    /* Equal-sense compact vortices about opposite centers. Their supports
       are disjoint, and the radial transition has zero first derivative. */
    const double radius2=.82*.82;
    double sign=z.re<0.?-1.:1.;
    Pair center={sign*1.03,sign*.62};
    Pair offset=qft_qg_sub(z,center);
    double r2=dot(offset,offset),taper=1.-r2/radius2;
    if (taper<=0.) return (QftQgPulseJet){z,{1.,0.},{0.,0.}};
    double t=.5*strength*taper*taper*taper,inv=1./(1.+t*t);
    Pair rotation={(1.-t*t)*inv,2.*t*inv};
    double theta_prime=-3.*strength*taper*taper*inv/radius2;
    return (QftQgPulseJet){
        qft_qg_add(center,product(rotation,offset)),
        product(rotation,(Pair){1.,theta_prime*r2}),
        product(product(rotation,(Pair){0.,theta_prime}),product(offset,offset))
    };
}

QFT_QG_PULSE_FN QftQgReading qft_qg_pulse_finish(const QftQgMap *map,const QftQgSqueezePrefix *prefix,
                                  unsigned kind,double strength,Pair direction,unsigned depth,unsigned view) {
    QftQgAccumulator acc=prefix->acc;
    QftQgStep step=prefix->pulse;
    if (!step.accepted) return qft_qg_average(acc.reading);
    double r2=dot(direction,direction);
    Pair rotation=r2>0.?qft_qg_scale(direction,1./QFT_QG_PULSE_SQRT(r2)):(Pair){1.,0.};
    Pair inverse=qft_qg_conj(rotation);
    QftQgPulseJet pulse=qft_qg_lab_pulse(kind,strength,product(rotation,step.z));
    step.z=product(inverse,pulse.z);
    if (!(dot(step.z,step.z)<=144.)) return qft_qg_average(acc.reading);
    Pair cross=product(pulse.s,product(product(inverse,inverse),prefix->den_over_conj));
    Pair p=step.p,s=step.s;
    step.p=qft_qg_add(product(pulse.p,p),product(cross,qft_qg_conj(s)));
    step.s=qft_qg_add(product(pulse.p,s),product(cross,qft_qg_conj(p)));
    qft_qg_accumulate(map,step,prefix->incoming,view,&acc);

    if (depth>1) {
        QftQgStep final=qft_qg_step(map,step.z,step.memory);
        if (final.accepted) qft_qg_accumulate(map,final,step.z,view,&acc);
    }
    return qft_qg_average(acc.reading);
}

#undef QFT_QG_PULSE_SQRT
#undef QFT_QG_PULSE_FN
#endif
