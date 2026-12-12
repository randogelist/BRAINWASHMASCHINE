#ifndef QFT_STRUCTURE_MAPS_H
#define QFT_STRUCTURE_MAPS_H
#include "qft_geometric_maps.h"

#ifdef __HIP_DEVICE_COMPILE__
#define QFT_STRUCT_FN static __attribute__((device)) inline
#else
#define QFT_STRUCT_FN static inline
#endif

typedef struct { double x,y; int infinity; } QftCurvePoint;
typedef struct { QftCurvePoint chord[2]; double a,b,shift; } QftEllipticMap;
typedef struct { double d0,d1,d2,e01,e12,e02; } QftSymmetric3;
typedef struct { double rate[2],gap,shift,field; } QftJacobiMap;
typedef struct { QftMapPoint center,factor; double unfold; } QftUmbilicStage;
typedef struct { QftMapPoint center; double radius2; } QftHyperbolicMirror;
typedef struct { QftHyperbolicMirror mirror[4]; QftMapPoint rotation[2]; } QftHyperbolicMap;
typedef struct { double coefficient[7]; QftMapPoint rotation; } QftYangMap;

enum { QFT_STRUCT_ELLIPTIC,QFT_STRUCT_JACOBI,QFT_STRUCT_UMBILIC,QFT_STRUCT_HYPERBOLIC,QFT_STRUCT_YANG };
#define QFT_STRUCTURE_MAPS(X) X(elliptic_chords,QFT_STRUCT_ELLIPTIC) X(jacobi_sweep,QFT_STRUCT_JACOBI) \
                              X(umbilic_cascade,QFT_STRUCT_UMBILIC) X(hyperbolic_mirrors,QFT_STRUCT_HYPERBOLIC) \
                              X(lee_yang,QFT_STRUCT_YANG)

typedef struct {
    unsigned kind;
    union {
        QftEllipticMap elliptic;
        QftJacobiMap jacobi;
        QftUmbilicStage umbilic[2];
        QftHyperbolicMap hyperbolic;
        QftYangMap yang;
    } rule;
} QftStructureField;

QFT_STRUCT_FN double qft_curve_value(double x,double a,double b) {
    return x*x*x+a*x+b;
}

QFT_STRUCT_FN QftCurvePoint qft_curve_add(QftCurvePoint p,QftCurvePoint q,double a) {
    if (p.infinity) return q;
    if (q.infinity) return p;
    if (p.x==q.x && p.y*q.y<=0.) return (QftCurvePoint){0.,0.,1};
    double slope;
    // The difference of the two curve equations gives a stable chord
    // slope on the same branch, including the doubling limit.
    if (p.y*q.y>0.) slope=(p.x*p.x+p.x*q.x+q.x*q.x+a)/(p.y+q.y);
    else slope=(q.y-p.y)/(q.x-p.x);
    double x=slope*slope-p.x-q.x;
    return (QftCurvePoint){x,slope*(p.x-x)-p.y,0};
}

QFT_STRUCT_FN void qft_jacobi_rotate(double *a,double *b,double *off,double *u,double *v,double rate) {
    double p=*off;
    if (p==0.) return;
    double delta=.5*(*b-*a),radius=__builtin_sqrt(delta*delta+p*p);
    double t=rate*p/(delta+(delta<0.?-radius:radius));
    double t2=t*t,cc=1./(1.+t2);
    double change=(2.*t*cc)*(delta*t-p);
    *a+=change;
    *b-=change;
    *off=cc*((1.-t2)*p-2.*t*delta);
    double c=__builtin_sqrt(cc),old_u=*u;
    *u=c*(old_u-t*(*v));
    *v=c*(*v+t*old_u);
}

QFT_STRUCT_FN void qft_jacobi_sweep(QftSymmetric3 *m,unsigned depth,double first,double second) {
    if (depth>0) qft_jacobi_rotate(&m->d0,&m->d1,&m->e01,&m->e02,&m->e12,first);
    if (depth>1) qft_jacobi_rotate(&m->d1,&m->d2,&m->e12,&m->e01,&m->e02,second);
    if (depth>2) qft_jacobi_rotate(&m->d0,&m->d2,&m->e02,&m->e01,&m->e12,first);
}

QFT_STRUCT_FN double qft_symmetric_energy(QftSymmetric3 a) {
    return a.d0*a.d0+a.d1*a.d1+a.d2*a.d2+2.*(a.e01*a.e01+a.e12*a.e12+a.e02*a.e02);
}

QFT_STRUCT_FN QftMapJacobian qft_umbilic_step(QftMapPoint *p,const QftUmbilicStage *s) {
    double x=p->x-s->center.x,y=p->y-s->center.y;
    double a=x*x-y*y,b=-2.*x*y;
    p->x=s->center.x+s->unfold*x+s->factor.x*a-s->factor.y*b;
    p->y=s->center.y+s->unfold*y+s->factor.y*a+s->factor.x*b;
    double diagonal=2.*(s->factor.x*x+s->factor.y*y),off=2.*(s->factor.y*x-s->factor.x*y);
    return (QftMapJacobian){s->unfold+diagonal,off,off,s->unfold-diagonal};
}

QFT_STRUCT_FN QftMapPoint qft_hyperbolic_invert(QftMapPoint p,const QftHyperbolicMirror *m) {
    double x=p.x-m->center.x,y=p.y-m->center.y;
    double scale=m->radius2/(x*x+y*y);
    return (QftMapPoint){m->center.x+scale*x,m->center.y+scale*y};
}

#ifndef __HIP_DEVICE_COMPILE__
/* Enumerate the finite ring, including the closing bond. A positive bond
   weight multiplies each unlike pair, so reversing all spins obeys
   c[k]=c[n-k]. */
static inline void qft_yang_coefficients(double *coefficients,const double *walls,unsigned depth) {
    for (unsigned i=0;i<7;++i) coefficients[i]=0.;
    for (unsigned mask=0;mask<(1u<<depth);++mask) {
        double product=1.;
        unsigned down=0;
        for (unsigned i=0;i<depth;++i) {
            unsigned next=i+1==depth?0:i+1;
            unsigned spin=(mask>>i)&1u;
            down+=spin;
            if (spin!=((mask>>next)&1u)) product*=walls[i%3];
        }
        coefficients[down]+=product;
    }
}

static inline QftStructureField qft_structure_map(unsigned kind,double time,double coupling,double lag,
                                                  double separation,double balance,unsigned depth) {
    QftStructureField map={.kind=kind};
    double time_drive=time+lag,drive=sin(.59*time_drive+.36*kind),cross=cos(.47*time_drive+.51*kind);
    if (kind==QFT_STRUCT_ELLIPTIC) {
        QftEllipticMap *m=&map.rule.elliptic;
        m->a=-.77+.20*coupling+.14*drive;
        m->b=.96+.14*cross+.05*balance;
        m->shift=.26*balance+.19*drive;
        double x0=.39+.46*separation+.12*cross,x1=.87-.39*separation+.16*drive;
        m->chord[0]=(QftCurvePoint){x0,sqrt(qft_curve_value(x0,m->a,m->b)),0};
        m->chord[1]=(QftCurvePoint){x1,-sqrt(qft_curve_value(x1,m->a,m->b)),0};
    } else if (kind==QFT_STRUCT_JACOBI) {
        double rate=.27+.24*coupling;
        map.rule.jacobi=(QftJacobiMap){{rate*(1.+.26*balance),rate*(1.-.26*balance)},
                                      .39*separation+.21*drive,.33*cross,.24*drive-.16*cross};
    } else if (kind==QFT_STRUCT_UMBILIC) {
        double split=.34+.48*separation,angle=.61*time_drive;
        double s0=(.30+.13*coupling)*(1.+.42*balance),s1=(.34+.12*coupling)*(1.-.42*balance);
        map.rule.umbilic[0]=(QftUmbilicStage){{-split,.28*drive},{s0*cos(angle),s0*sin(angle)},
                                             .78+.21*cross+.06*coupling};
        map.rule.umbilic[1]=(QftUmbilicStage){{split,.25*cross},{s1*cos(angle+1.25),s1*sin(angle+1.25)},
                                             .84+.19*drive+.05*coupling};
    } else if (kind==QFT_STRUCT_HYPERBOLIC) {
        QftHyperbolicMap *m=&map.rule.hyperbolic;
        const double quadrant=0x1.921fb54442d18p+0;
        for (unsigned i=0;i<4;++i) {
            double sign=i&1u?-1.:1.;
            double angle=quadrant*i+.24*time_drive+sign*(.16+.28*separation);
            double distance=1.26-.056*coupling+sign*.083*balance+.041*drive;
            m->mirror[i]=(QftHyperbolicMirror){{distance*cos(angle),distance*sin(angle)},distance*distance-1.};
        }
        double a=.25+.22*coupling+.19*drive,b=-.32-.18*coupling+.17*cross;
        m->rotation[0]=(QftMapPoint){cos(a),sin(a)};
        m->rotation[1]=(QftMapPoint){cos(b),sin(b)};
    } else {
        double phase=.41*time_drive+.29*drive,scale=.365+.029*cross;
        QftYangMap *m=&map.rule.yang;
        m->rotation=(QftMapPoint){scale*cos(phase),scale*sin(phase)};
        double bond=.43+.34*coupling;
        double walls[]={exp(-2.*(bond+.29*separation+.11*drive)),
                        exp(-2.*(bond+.25*balance+.13*cross)),
                        exp(-2.*(bond-.27*separation-.17*balance))};
        qft_yang_coefficients(m->coefficient,walls,depth);
    }
    return map;
}
#endif

QFT_STRUCT_FN QftMapPoint qft_yang_polynomial(const double *coefficients,unsigned depth,QftMapPoint z,QftMapPoint *derivative) {
    QftMapPoint p={coefficients[depth],0.},d={0.,0.};
    for (unsigned i=depth;i>0;--i) {
        d=qft_disk_sum(qft_complex_product(d,z),p);
        p=qft_complex_product(p,z);
        p.x+=coefficients[i-1];
    }
    *derivative=d;
    return p;
}

QFT_STRUCT_FN QftMapReading qft_structure_read(unsigned kind,const QftStructureField *map,double x,double y,unsigned depth) {
    if (kind==QFT_STRUCT_ELLIPTIC) {
        const QftEllipticMap *m=&map->rule.elliptic;
        double lift=.50+.72*x/(1.+__builtin_fabs(x))+.22*y/(1.+__builtin_fabs(y))+.58*m->shift;
        double height=__builtin_sqrt(qft_curve_value(lift,m->a,m->b));
        QftCurvePoint p={lift,y<.14*lift?-height:height,0};
        double proximity=1.;
        for (unsigned i=0;i<depth;++i) {
            QftCurvePoint q=m->chord[i&1u];
            if (p.y*q.y<0.) {
                double gap=__builtin_fabs(p.x-q.x);
                if (gap<proximity) proximity=gap;
            }
            p=qft_curve_add(p,q,m->a);
            // Once the orbit enters the large-affine-coordinate region,
            // record the first pole approach instead of continuing near infinity.
            if (p.infinity || p.x>0x1p16) {
                double life=(double)(i+1)/(depth+1.);
                return (QftMapReading){.32+1.22*life,p.y>=0.?.92:-.92,life*2.7+.3*proximity};
            }
        }
        double delta=p.x-lift;
        return (QftMapReading){.16+1.04/(1.+7.*proximity)+.27/(1.+3.*delta*delta),
                               p.y/(1.+__builtin_fabs(p.y)),.82*p.x/(1.+__builtin_fabs(p.x))+.33*proximity};
    }
    if (kind==QFT_STRUCT_JACOBI) {
        const QftJacobiMap *m=&map->rule.jacobi;
        QftSymmetric3 a={.52*x+m->gap,.48*y-m->gap,-.36*x-.28*y+m->shift,
                         .46*y+.29*m->field,.44*x-.35*m->field,.28*(x-y)+.34*m->shift};
        double initial=a.e01*a.e01+a.e12*a.e12+a.e02*a.e02;
        qft_jacobi_sweep(&a,depth,m->rate[0],m->rate[1]);
        if (depth>3) qft_jacobi_sweep(&a,depth-3,m->rate[1],m->rate[0]);
        double residual=a.e01*a.e01+a.e12*a.e12+a.e02*a.e02;
        double drop=(initial-residual)/(1.+initial);
        return (QftMapReading){.16+.99*drop+.24/(1.+7.*residual),1.63*a.e02,.66*a.d0-.45*a.d2+.29*drop};
    }
    if (kind==QFT_STRUCT_UMBILIC) {
        const QftUmbilicStage *s=map->rule.umbilic;
        QftMapPoint p={.50*x,.50*y};
        QftMapJacobian total={1.,0.,0.,1.};
        double life=1.;
        for (unsigned i=0;i<depth;++i) {
            total=qft_jacobian_product(qft_umbilic_step(&p,&s[i&1u]),total);
            if (qft_map_norm2(p)>24.) {
                life=(double)(i+1)/(depth+1.);
                break;
            }
        }
        double det=total.xx*total.yy-total.xy*total.yx,absdet=__builtin_fabs(det);
        double density=1./(.55+2.6*absdet);
        return (QftMapReading){.14+1.28*life*density,det/(1.+absdet),.81*p.x/(1.+p.x*p.x)+.62*p.y/(1.+p.y*p.y)+.41*life};
    }
    if (kind==QFT_STRUCT_HYPERBOLIC) {
        const QftHyperbolicMap *m=&map->rule.hyperbolic;
        double normal=1./__builtin_sqrt(1.+x*x+y*y);
        QftMapPoint p={x*normal,y*normal};
        unsigned word=0,reflections=0;
        double nearest=1.;
        for (unsigned i=0;i<depth;++i) {
            p=qft_complex_product(m->rotation[i&1u],p);
            int hit=-1;
            double gap=0.,offset=1.+qft_map_norm2(p);
            for (unsigned k=0;k<4;++k) {
                QftMapPoint c=m->mirror[k].center;
                // Orthogonality to the unit circle gives |c|^2 - r^2 = 1.
                double distance=offset-2.*(c.x*p.x+c.y*p.y);
                if (__builtin_fabs(distance)<nearest) nearest=__builtin_fabs(distance);
                if (distance<gap) {gap=distance;hit=(int)k;}
            }
            word=5*word+(unsigned)(hit+1);
            if (hit>=0) {
                p=qft_hyperbolic_invert(p,&m->mirror[hit]);
                ++reflections;
            }
        }
        double family=(double)(word%19)/19.;
        return (QftMapReading){.15+.69/(1.+14.*nearest)+.59*reflections/(depth+1.),
                               2.*family-1.,.79*p.x-.72*p.y+.24*family};
    }
    const QftYangMap *m=&map->rule.yang;
    QftMapPoint z=qft_complex_product(m->rotation,(QftMapPoint){x,y}),derivative;
    QftMapPoint value=qft_yang_polynomial(m->coefficient,depth,z,&derivative);
    double radius=__builtin_sqrt(qft_map_norm2(z)),sum=m->coefficient[depth];
    for (unsigned i=depth;i>0;--i) sum=sum*radius+m->coefficient[i-1];
    double norm2=qft_map_norm2(value),amplitude=__builtin_sqrt(norm2);
    double cancellation=1.-amplitude/sum;
    QftMapPoint phase=qft_complex_product(qft_complex_product(z,derivative),qft_disk_conjugate(value));
    double slope=-phase.y/(1e-12+norm2);
    return (QftMapReading){.13+1.52*cancellation,slope/(1.+__builtin_fabs(slope)),
                           .71*value.x/(.023+amplitude)+.62*cancellation};
}

#undef QFT_STRUCT_FN
#endif
