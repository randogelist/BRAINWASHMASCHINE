#ifndef QFT_FOLD_H
#define QFT_FOLD_H

#include "qft_field.h"

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_FOLD_INLINE static __attribute__((device)) inline
#define QFT_FOLD_FINITE(x) __builtin_isfinite(x)
#define QFT_FOLD_ABS(x) __builtin_fabs(x)
#else
#include <math.h>
#define QFT_FOLD_INLINE static inline
#define QFT_FOLD_FINITE(x) isfinite(x)
#define QFT_FOLD_ABS(x) fabs(x)
#endif

QFT_FOLD_INLINE QftFieldSample qft_fold_gasket(const QftFieldMap *map,QftHalleyComplex w,int depth) {
    QftFieldSample sample={5,0,0,1,0.,0.};
    double top=(w.im+1.75)/(map->c.im+1.75);
    double side=(w.re-top*map->c.re)/2.5;
    double bary[3]={.5*((1.-top)-side),.5*((1.-top)+side),top};
    double inset=1.-map->a,weight=.25;
    for (;;) {
        int corner=0;
        double low=bary[0];
        for (int j=1;j<3;j++) {
            if (bary[j]>bary[corner]) corner=j;
            if (bary[j]<low) low=bary[j];
        }
        double clearance=QFT_FOLD_ABS(bary[corner]-inset);
        if (low<0.) {
            sample.label=4;sample.resolved=1;clearance=-low;
        } else {
            if (low<clearance) clearance=low;
            if (sample.steps<depth && bary[corner]<inset) {sample.label=3;sample.resolved=1;}
        }
        if (sample.resolved || sample.steps==depth) {
            sample.detail=QFT_FOLD_FINITE(clearance)?clearance/(clearance+.0625):1.;
            return sample;
        }
        /* Accepted equality includes shared corner contacts. A strict > search
           above picks the lower vertex number when two maxima coincide. */
        bary[corner]-=inset;
        for (int j=0;j<3;j++) bary[j]/=map->a;
        sample.label=corner;
        sample.strength+=(corner+1)*weight;
        weight*=.25;
        ++sample.steps;
    }
}

typedef struct { QftHalleyComplex u,v; } QftFoldPoint;

QFT_FOLD_INLINE QftFoldPoint qft_fold_infinity(void) {
    return (QftFoldPoint){{1.,0.},{0.,0.}};
}

QFT_FOLD_INLINE QftFoldPoint qft_fold_affine(double x,double y) {
    double size=qft_h_max((QftHalleyComplex){x,y});
    if (size>1.) return (QftFoldPoint){{x/size,y/size},{1./size,0.}};
    return (QftFoldPoint){{x,y},{1.,0.}};
}

QFT_FOLD_INLINE QftHalleyComplex qft_fold_wedge(QftFoldPoint p,QftFoldPoint q) {
    return qft_h_sub(qft_h_mul(p.u,q.v),qft_h_mul(q.u,p.v));
}

/* All four components stay bounded. The common rescaling preserves a pole,
   including the fixed point [1:0], without dividing by the affine x. */
QFT_FOLD_INLINE int qft_fold_double(QftFoldPoint *p,QftFoldPoint lambda) {
    QftHalleyComplex z=p->u,t=p->v;
    QftHalleyComplex difference=qft_fold_wedge(*p,lambda);
    if (qft_h_max(t)==0. || qft_h_max(z)==0. || (z.re==t.re && z.im==t.im) ||
        qft_h_max(difference)==0.) {
        *p=qft_fold_infinity();return 1;
    }
    QftHalleyComplex square=qft_h_sub(qft_h_mul(lambda.v,qft_h_mul(z,z)),
                                      qft_h_mul(lambda.u,qft_h_mul(t,t)));
    QftHalleyComplex u=qft_h_mul(square,square);
    QftHalleyComplex v=qft_h_scale(qft_h_mul(qft_h_mul(lambda.v,qft_h_mul(z,t)),
                                             qft_h_mul(qft_h_sub(z,t),difference)),4.);
    double size=qft_h_max(u),other=qft_h_max(v);
    if (other>size) size=other;
    if (!(size>0.) || !QFT_FOLD_FINITE(size)) return 0;
    if (size>=0x1p-1022) {
        double scale=1./size;
        p->u=qft_h_scale(u,scale);p->v=qft_h_scale(v,scale);
    } else {
        p->u=(QftHalleyComplex){u.re/size,u.im/size};
        p->v=(QftHalleyComplex){v.re/size,v.im/size};
    }
    return 1;
}

QFT_FOLD_INLINE double qft_fold_norm(QftFoldPoint p) {
    return qft_h_norm(p.u)+qft_h_norm(p.v);
}

QFT_FOLD_INLINE double qft_fold_proximity(double distance2) {
    return distance2>=1.?0.:1.-distance2;
}

QFT_FOLD_INLINE QftFieldSample qft_fold_lattes(QftFoldPoint seed,QftHalleyComplex parameter,int depth) {
    QftFoldPoint lambda=qft_fold_affine(parameter.re,parameter.im),p=seed;
    double seed_norm=qft_fold_norm(seed),closest_return=1.;
    for (int n=0;n<depth;n++) {
        if (!qft_fold_double(&p,lambda)) return (QftFieldSample){-1,n,0,0,0.,0.};
        double d=qft_h_norm(qft_fold_wedge(p,seed))/(qft_fold_norm(p)*seed_norm);
        if (d<closest_return) closest_return=d;
    }
    double norm=qft_fold_norm(p);
    QftHalleyComplex differences[4]={p.u,qft_h_sub(p.u,p.v),qft_fold_wedge(p,lambda),p.v};
    double denominators[4]={norm,2.*norm,qft_fold_norm(lambda)*norm,norm};
    int nearest=0;
    double distance=qft_h_norm(differences[0])/denominators[0];
    for (int i=1;i<4;i++) {
        double d=qft_h_norm(differences[i])/denominators[i];
        if (d<distance) {nearest=i;distance=d;}
    }
    return (QftFieldSample){nearest,depth,qft_h_max(differences[nearest])==0.,1,
                            qft_fold_proximity(distance),qft_fold_proximity(closest_return)};
}

QFT_FOLD_INLINE QftFieldSample qft_fold_evaluate(const QftFieldMap *map,unsigned id,double x,double y,
                                                int depth,double cosine,double sine) {
    const QftFieldSample invalid={-1,0,0,0,0.,0.};
    if (!map || !QFT_FOLD_FINITE(map->c.re) || !QFT_FOLD_FINITE(map->c.im) ||
        depth<0 || depth>16 || !(QFT_FOLD_ABS(cosine*cosine+sine*sine-1.)<=0x1p-49)) return invalid;
    QftHalleyComplex rotation={cosine,-sine};
    if (id==QFT_BASE_GASKET) {
        if (!QFT_FOLD_FINITE(x) || !QFT_FOLD_FINITE(y) || !(map->c.im> -1.75) ||
            !(map->a>=.375 && map->a<=.5)) return invalid;
        QftHalleyComplex w=qft_h_mul((QftHalleyComplex){x,y},rotation);
        if (!QFT_FOLD_FINITE(w.re) || !QFT_FOLD_FINITE(w.im)) return (QftFieldSample){4,0,1,1,0.,1.};
        return qft_fold_gasket(map,w,depth);
    }
    if (id!=QFT_BASE_LATTES || x!=x || y!=y ||
        (map->c.im==0. && (map->c.re==0. || map->c.re==1.))) return invalid;
    QftFoldPoint seed=qft_fold_infinity();
    if (QFT_FOLD_FINITE(x) && QFT_FOLD_FINITE(y)) {
        seed=qft_fold_affine(x,y);
        seed.u=qft_h_mul(seed.u,rotation);
    }
    return qft_fold_lattes(seed,map->c,depth);
}

#undef QFT_FOLD_INLINE
#undef QFT_FOLD_FINITE
#undef QFT_FOLD_ABS
#endif
