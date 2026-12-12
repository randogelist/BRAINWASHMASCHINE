#ifndef QFT_QUANTUM_GEOMETRY_H
#define QFT_QUANTUM_GEOMETRY_H
#include "qft_orbit_internal.h"

enum { QFT_QG_JACOBIAN, QFT_QG_FUBINI_STUDY, QFT_QG_BARGMANN, QFT_QG_CLOCK, QFT_QG_ECHO };
typedef struct { Pair linear,quadratic,pole; double phase_twist; unsigned kind; } QftQgMap;
typedef struct { Pair a,b; } QftQgState;
typedef struct { Pair z,memory,p,s,den; unsigned accepted; } QftQgStep;
typedef struct { Pair value; unsigned samples; } QftQgReading;
typedef struct {
    QftQgReading reading;
    QftQgState previous,older;
    Pair previous_coherence,older_coherence,previous_link;
    unsigned history;
} QftQgAccumulator;
typedef struct { double a; Pair b; } QftQgSqueeze;
typedef struct {
    QftQgAccumulator acc;
    QftQgStep pulse;
    Pair incoming,den_over_conj;
} QftQgSqueezePrefix;

#ifdef __HIP_DEVICE_COMPILE__
#define QFT_QG_FN static __attribute__((device)) inline
#define QFT_QG_SQRT(x) __builtin_sqrt(x)
#else
#define QFT_QG_FN static inline
#define QFT_QG_SQRT(x) sqrt(x)
#endif

QFT_QG_FN Pair qft_qg_add(Pair a,Pair b) { return (Pair){a.re+b.re,a.im+b.im}; }
QFT_QG_FN Pair qft_qg_sub(Pair a,Pair b) { return (Pair){a.re-b.re,a.im-b.im}; }
QFT_QG_FN Pair qft_qg_scale(Pair a,double x) { return (Pair){a.re*x,a.im*x}; }
QFT_QG_FN Pair qft_qg_conj(Pair a) { return (Pair){a.re,-a.im}; }
QFT_QG_FN double qft_qg_unit_interval(double x) { return x<0.?0.:x>1.?1.:x; }

#ifndef __HIP_DEVICE_COMPILE__
static inline QftQgMap qft_qg_map(unsigned kind,double linear,double quadratic,double phase,double eta,double phase_twist) {
    double root=sqrt(.5),b=root/sqrt(.75);
    Pair rotation={cos(phase),sin(phase)},inverse=qft_qg_conj(rotation);
    return (QftQgMap){qft_qg_scale(rotation,eta*linear*root),
                      qft_qg_scale(inverse,eta*quadratic*b),
                      qft_qg_scale(inverse,eta/root),phase_twist,kind};
}
#endif

/* Historical adaptive/echo kick with zero anchor, q=1/2, full relaxation,
   and zero optional source, cubic, and conjugate channels. p and s are
   the two numerators of the Wirtinger differential with common divisor D. */
QFT_QG_FN QftQgStep qft_qg_step(const QftQgMap *map,Pair z,Pair old_memory) {
    const Pair one={1.,0.};
    double rho=map->kind==QFT_QG_ECHO?.86:0.;
    double a=1.-rho;
    Pair memory=qft_qg_add(qft_qg_scale(old_memory,rho),qft_qg_scale(z,a));
    Pair cm=qft_qg_conj(memory);
    Pair mz=product(cm,z);
    Pair den=qft_qg_sub(one,product(map->pole,mz));
    double d2=dot(den,den);
    QftQgStep out={.memory=memory,.den=den};
    if (!(d2>=1e-18)) return out;
    Pair square_term=product(map->quadratic,mz);
    Pair num=qft_qg_add(product(qft_qg_sub(one,square_term),z),product(map->linear,memory));
    double inverse_d2=1./d2;
    out.z=qft_qg_scale(product(num,qft_qg_conj(den)),inverse_d2);
    double radius2=dot(out.z,out.z);
    if (!(radius2<=144.)) return out;
    Pair pole_term=product(out.z,map->pole);
    out.p=qft_qg_add(qft_qg_sub(qft_qg_add(one,qft_qg_scale(map->linear,a)),
                               qft_qg_scale(square_term,2.)),product(pole_term,cm));
    out.s=qft_qg_scale(product(z,qft_qg_sub(pole_term,product(map->quadratic,z))),a);
    if (map->phase_twist!=0.) {
        /* Compose F with H(w)=w exp(i theta(|w|^2)), using a Cayley rotation
           with tan(theta/2)=(phase_twist/2)*|w|^2/(1+|w|^2).
           Keep D as the common divisor of the two Wirtinger numerators. */
        double radius_scale=1./(1.+radius2);
        double t=.5*map->phase_twist*radius2*radius_scale;
        double cayley_scale=1./(1.+t*t);
        Pair rotation={(1.-t*t)*cayley_scale,2.*t*cayley_scale};
        double theta_prime=map->phase_twist*radius_scale*radius_scale*cayley_scale;
        Pair direct=product(rotation,(Pair){1.,theta_prime*radius2});
        Pair cross=product(product(rotation,(Pair){0.,theta_prime}),product(out.z,out.z));
        cross=product(cross,qft_qg_scale(product(den,den),inverse_d2));
        Pair p=out.p,s=out.s;
        out.p=qft_qg_add(product(direct,p),product(cross,qft_qg_conj(s)));
        out.s=qft_qg_add(product(direct,s),product(cross,qft_qg_conj(p)));
        out.z=product(rotation,out.z);
    }
    out.accepted=1;
    return out;
}

QFT_QG_FN Pair qft_qg_overlap(QftQgState left,QftQgState right) {
    return qft_qg_add(product(qft_qg_conj(left.a),right.a),product(qft_qg_conj(left.b),right.b));
}

QFT_QG_FN Pair qft_qg_bounded(Pair v) {
    return qft_qg_scale(v,1./(1.+QFT_QG_SQRT(dot(v,v))));
}

QFT_QG_FN void qft_qg_accumulate(const QftQgMap *map,QftQgStep step,Pair old_z,unsigned view,QftQgAccumulator *acc) {
    double p2=dot(step.p,step.p),s2=dot(step.s,step.s),norm=p2+s2;
    if (!(norm>0.)) { acc->history=0; return; }

    Pair sum={0.,0.};
    if (map->kind==QFT_QG_ECHO) {
        Pair radial=qft_qg_bounded(old_z),echo=qft_qg_bounded(step.memory);
        Pair delta=qft_qg_sub(radial,echo);
        double distance=qft_qg_unit_interval(dot(delta,delta)/((1.+dot(radial,radial))*(1.+dot(echo,echo))));
        sum=view==0?(Pair){distance,0.}:view==1?(Pair){QFT_QG_SQRT(distance),0.}:delta;
    } else if (map->kind==QFT_QG_JACOBIAN || map->kind==QFT_QG_CLOCK) {
        Pair coherence=qft_qg_scale(product(qft_qg_conj(step.p),step.s),2./norm);
        if (map->kind==QFT_QG_CLOCK) {
            Pair delta=qft_qg_sub(step.z,old_z);
            double c2=dot(coherence,coherence),d2=dot(delta,delta);
            if (!(c2>1e-28 && d2>1e-28)) return;
            Pair h=qft_qg_scale(product(coherence,qft_qg_conj(product(delta,delta))),
                                1./(QFT_QG_SQRT(c2)*d2));
            double defect=qft_qg_unit_interval(.5*(1.-h.re));
            if (view==0) sum.re=defect;
            else if (view==1) sum.re=1.-QFT_QG_SQRT(1.-defect);
            else sum=qft_qg_sub(h,(Pair){1.,0.});
        } else {
            if (view==0) sum=coherence;
            else if (view==1) sum.re=-2.*s2/norm;
            unsigned have=acc->history;
            if (view==2 && have>=2)
                sum=qft_qg_scale(qft_qg_add(qft_qg_sub(coherence,qft_qg_scale(acc->previous_coherence,2.)),acc->older_coherence),.25);
            acc->older_coherence=acc->previous_coherence;
            acc->previous_coherence=coherence;
            if (acc->history<2) ++acc->history;
            if (view==2 && have<2) return;
        }
    } else {
        Pair gauge={1./QFT_QG_SQRT(norm),0.};
        if (map->kind==QFT_QG_FUBINI_STUDY && view==1)
            gauge=qft_qg_scale(qft_qg_conj(step.den),1./QFT_QG_SQRT(norm*dot(step.den,step.den)));
        QftQgState state={product(step.p,gauge),product(step.s,gauge)};
        unsigned needed=map->kind==QFT_QG_BARGMANN?2u:1u;
        unsigned have=acc->history;
        Pair link=qft_qg_overlap(acc->previous,state);
        if (map->kind==QFT_QG_BARGMANN && have>=needed) {
            Pair b=product(product(acc->previous_link,link),qft_qg_overlap(state,acc->older));
            if (view==0) sum=qft_qg_sub(b,(Pair){QFT_QG_SQRT(dot(b,b)),0.});
            else if (view==1) sum.re=b.im;
            else sum.re=QFT_QG_SQRT(dot(b,b));
        } else if (have>=needed) {
            if (view==1) {
                double link2=dot(link,link);
                if (link2>1e-28) sum=qft_qg_sub(qft_qg_scale(link,1./QFT_QG_SQRT(link2)),(Pair){1.,0.});
                else have=0;
            } else {
                Pair wedge=qft_qg_sub(product(acc->previous.a,state.b),product(acc->previous.b,state.a));
                double infidelity=qft_qg_unit_interval(dot(wedge,wedge));
                sum.re=view==0?infidelity:QFT_QG_SQRT(infidelity);
            }
        }
        acc->older=acc->previous;
        acc->previous=state;
        acc->previous_link=link;
        if (acc->history<2) ++acc->history;
        if (have<needed) return;
    }
    acc->reading.value=qft_qg_add(acc->reading.value,sum);
    ++acc->reading.samples;
}

QFT_QG_FN QftQgReading qft_qg_average(QftQgReading out) {
    if (out.samples) out.value=qft_qg_scale(out.value,1./out.samples);
    return out;
}

QFT_QG_FN QftQgReading qft_qg_evaluate(const QftQgMap *map,Pair seed,unsigned depth,unsigned view) {
    QftQgAccumulator acc={0};
    Pair z=seed,memory=seed;
    for (unsigned k=0;k<depth;++k) {
        QftQgStep step=qft_qg_step(map,z,memory);
        if (!step.accepted) break;
        qft_qg_accumulate(map,step,z,view,&acc);
        z=step.z;
        memory=step.memory;
    }
    return qft_qg_average(acc.reading);
}

#ifndef __HIP_DEVICE_COMPILE__
static inline QftQgSqueeze qft_qg_make_squeeze(double strength) {
    const double axis=.37;
    double stretch=1.+strength,compress=1./stretch;
    double a=.5*(stretch+compress),b=.5*(stretch-compress);
    return (QftQgSqueeze){a,{b*cos(2.*axis),b*sin(2.*axis)}};
}
#endif

/* The first depth-2 kicks stay rotationally equivariant. Save their
   accumulated diagnostics and the unsqueezed output of the next kick. */
QFT_QG_FN QftQgSqueezePrefix qft_qg_squeeze_begin(const QftQgMap *map,Pair seed,unsigned depth,unsigned view) {
    QftQgSqueezePrefix prefix={0};
    if (!depth) return prefix;
    Pair z=seed,memory=seed;
    unsigned prefix_depth=depth>1?depth-2:0;
    for (unsigned k=0;k<prefix_depth;++k) {
        QftQgStep step=qft_qg_step(map,z,memory);
        if (!step.accepted) return prefix;
        qft_qg_accumulate(map,step,z,view,&prefix.acc);
        z=step.z;
        memory=step.memory;
    }
    prefix.incoming=z;
    prefix.pulse=qft_qg_step(map,z,memory);
    if (prefix.pulse.accepted) {
        Pair den=prefix.pulse.den;
        prefix.den_over_conj=qft_qg_scale(product(den,den),1./dot(den,den));
    }
    return prefix;
}

/* In the seed's radial frame the lab squeeze's conjugate coefficient
   is multiplied by exp(-2i arg(seed)). The Wirtinger numerators keep
   the same common divisor, including the phase used by transport. */
QFT_QG_FN QftQgReading qft_qg_squeeze_finish(const QftQgMap *map,const QftQgSqueezePrefix *prefix,
                                  QftQgSqueeze squeeze,Pair direction,unsigned depth,unsigned view) {
    QftQgAccumulator acc=prefix->acc;
    QftQgStep step=prefix->pulse;
    if (!step.accepted) return qft_qg_average(acc.reading);

    double radius2=dot(direction,direction);
    if (radius2>0.) {
        Pair inverse_spin=qft_qg_scale(qft_qg_conj(product(direction,direction)),1./radius2);
        squeeze.b=product(squeeze.b,inverse_spin);
    }
    step.z=qft_qg_add(qft_qg_scale(step.z,squeeze.a),product(squeeze.b,qft_qg_conj(step.z)));
    if (!(dot(step.z,step.z)<=144.)) return qft_qg_average(acc.reading);
    Pair b=product(squeeze.b,prefix->den_over_conj);
    Pair p=step.p,s=step.s;
    step.p=qft_qg_add(qft_qg_scale(p,squeeze.a),product(b,qft_qg_conj(s)));
    step.s=qft_qg_add(qft_qg_scale(s,squeeze.a),product(b,qft_qg_conj(p)));
    qft_qg_accumulate(map,step,prefix->incoming,view,&acc);

    if (depth>1) {
        QftQgStep final=qft_qg_step(map,step.z,step.memory);
        if (final.accepted) qft_qg_accumulate(map,final,step.z,view,&acc);
    }
    return qft_qg_average(acc.reading);
}

#undef QFT_QG_SQRT
#undef QFT_QG_FN
#endif
