#ifndef QFT_GEOMETRIC_MAPS_H
#define QFT_GEOMETRIC_MAPS_H
#include "qft_advanced_maps.h"
#include "qft_moving_fields.h"

#ifdef __HIP_DEVICE_COMPILE__
#define QFT_GEOM_FN static __attribute__((device)) inline
#else
#define QFT_GEOM_FN static inline
#endif

typedef struct { double a[2],seed_shift; } QftLynessMap;
typedef struct { double amplitude,phase_cos,phase_sin,stagger,hop2[2],flux_shift; } QftHarperMap;
typedef struct { QftMapPoint core; double radius2,inv_radius,air_shell,shell_air,shell_core,core_shell,tilt; } QftRefractionMap;
typedef struct { QftMapPoint a,b; } QftDiskTransform;
typedef struct { QftDiskTransform end,middle; } QftDiskCascade;
typedef struct { double cells[4][4]; } QftMatrix4;
typedef struct { QftMatrix4 transform; double bend; } QftGrassmannMap;

enum { QFT_GEOM_LYNESS,QFT_GEOM_HARPER,QFT_GEOM_REFRACTION,QFT_GEOM_MOBIUS,QFT_GEOM_GRASSMANN };
#define QFT_GEOMETRIC_MAPS(X) X(lyness,QFT_GEOM_LYNESS) X(harper,QFT_GEOM_HARPER) \
                              X(refraction,QFT_GEOM_REFRACTION) X(mobius,QFT_GEOM_MOBIUS) \
                              X(grassmann,QFT_GEOM_GRASSMANN)

typedef struct {
    unsigned kind;
    union {
        QftLynessMap lyness;
        QftHarperMap harper;
        QftRefractionMap refraction;
        QftDiskCascade disk;
        QftGrassmannMap grassmann;
    } rule;
} QftGeometricMap;

QFT_GEOM_FN QftMapPoint qft_lyness_step(QftMapPoint p,double a) {
    return (QftMapPoint){p.y,(a+p.y)/p.x};
}

QFT_GEOM_FN double qft_lyness_invariant(QftMapPoint p,double a) {
    return (p.x+1.)*(p.y+1.)*(p.x+p.y+a)/(p.x*p.y);
}

QFT_GEOM_FN QftMapPoint qft_disk_conjugate(QftMapPoint z) {
    return (QftMapPoint){z.x,-z.y};
}

QFT_GEOM_FN QftMapPoint qft_disk_sum(QftMapPoint a,QftMapPoint b) {
    return (QftMapPoint){a.x+b.x,a.y+b.y};
}

QFT_GEOM_FN double qft_map_norm2(QftMapPoint p) {
    return p.x*p.x+p.y*p.y;
}

QFT_GEOM_FN QftDiskTransform qft_disk_product(QftDiskTransform outer,QftDiskTransform inner) {
    return (QftDiskTransform){
        qft_disk_sum(qft_complex_product(outer.a,inner.a),qft_complex_product(outer.b,qft_disk_conjugate(inner.b))),
        qft_disk_sum(qft_complex_product(outer.a,inner.b),qft_complex_product(outer.b,qft_disk_conjugate(inner.a)))
    };
}

QFT_GEOM_FN QftMapPoint qft_disk_apply(QftDiskTransform map,QftMapPoint z,double *stretch) {
    QftMapPoint numerator=qft_disk_sum(qft_complex_product(map.a,z),map.b);
    QftMapPoint denominator=qft_disk_sum(qft_complex_product(qft_disk_conjugate(map.b),z),qft_disk_conjugate(map.a));
    *stretch=1./qft_map_norm2(denominator);
    QftMapPoint p=qft_complex_product(numerator,qft_disk_conjugate(denominator));
    return (QftMapPoint){p.x*(*stretch),p.y*(*stretch)};
}

#ifndef __HIP_DEVICE_COMPILE__
static inline QftMatrix4 qft_matrix4_identity(void) {
    return (QftMatrix4){{{1.,0.,0.,0.},{0.,1.,0.,0.},{0.,0.,1.,0.},{0.,0.,0.,1.}}};
}

static inline QftDiskTransform qft_disk_rotation(double angle,double radius,double direction) {
    double scale=1./sqrt(1.-radius*radius);
    QftMapPoint a={scale*cos(angle),scale*sin(angle)};
    QftMapPoint b={scale*radius*cos(direction),scale*radius*sin(direction)};
    return (QftDiskTransform){a,b};
}

/* Each row addition applies an elementary determinant-one shear. */
static inline void qft_matrix4_shear(QftMatrix4 *m,unsigned target,unsigned source,double amount) {
    for (unsigned j=0;j<4;++j) m->cells[target][j]+=amount*m->cells[source][j];
}

static inline QftGeometricMap qft_geometric_map(unsigned kind,double time,double coupling,double lag,
                                                double separation,double balance,unsigned depth) {
    QftGeometricMap map={.kind=kind};
    double t=time+lag,drive=sin(.61*t+.32*kind),cross=cos(.44*t+.57*kind);
    if (kind==QFT_GEOM_LYNESS) {
        double base=1.+.42*(coupling-1.),offset=.08+.24*balance+.13*drive;
        map.rule.lyness=(QftLynessMap){{base+offset,base-offset},.43*separation+.16*cross};
    } else if (kind==QFT_GEOM_HARPER) {
        double phase=.49*t+.31*drive,hop0=1.+.35*balance,hop1=1.-.35*balance;
        map.rule.harper=(QftHarperMap){.48+.85*coupling,cos(phase),sin(phase),.64*separation,
                                      {hop0*hop0,hop1*hop1},.074*cross};
    } else if (kind==QFT_GEOM_REFRACTION) {
        double radius=.45+.19*separation,index_shell=1.12+.24*coupling-.095*balance;
        double index_core=1.57+.26*coupling+.19*balance;
        map.rule.refraction=(QftRefractionMap){{.21*drive,.19*cross},radius*radius,1./radius,
                                               1./index_shell,index_shell,index_shell/index_core,
                                               index_core/index_shell,.42*sin(.39*t)};
    } else if (kind==QFT_GEOM_MOBIUS) {
        double first=(.19+.106*coupling)*(1.+.38*balance);
        double second=(.23+.085*coupling)*(1.-.39*balance);
        QftDiskTransform step[2]={qft_disk_rotation(.37+.38*drive,first,.73*t+.79*separation),
                                 qft_disk_rotation(-.54+.32*cross,second,-.51*t-1.11*separation)};
        QftDiskTransform product={{1.,0.},{0.,0.}},middle=product;
        for (unsigned i=0;i<depth;++i) {
            product=qft_disk_product(step[i&1u],product);
            if (i+1==(depth+1)/2) middle=product;
        }
        map.rule.disk=(QftDiskCascade){product,middle};
    } else {
        QftMatrix4 m=qft_matrix4_identity();
        double a=(.31+.35*coupling)*(1.+.49*balance),b=(.34+.31*coupling)*(1.-.45*balance);
        for (unsigned i=0;i<depth;++i) {
            if (i&1u) {
                qft_matrix4_shear(&m,2,0,b*(.54+cross));
                qft_matrix4_shear(&m,1,3,-b*(.63+drive));
                qft_matrix4_shear(&m,3,2,.48*b);
                qft_matrix4_shear(&m,0,1,-.38*b);
            } else {
                qft_matrix4_shear(&m,0,3,a*(.61+drive));
                qft_matrix4_shear(&m,2,1,-a*(.48+cross));
                qft_matrix4_shear(&m,1,0,.41*a);
                qft_matrix4_shear(&m,3,2,-.53*a);
            }
        }
        map.rule.grassmann=(QftGrassmannMap){m,.28+.37*separation+.16*drive};
    }
    return map;
}
#endif

/* n faces the incident medium. A negative radicand gives total internal
   reflection; the reflected direction retains unit length. */
QFT_GEOM_FN int qft_snell(QftMapPoint *d,QftMapPoint n,double ratio,double *critical) {
    double c=-(d->x*n.x+d->y*n.y);
    double radicand=1.-ratio*ratio*(1.-c*c);
    *critical=radicand;
    if (radicand<0.) {
        d->x+=2.*c*n.x;
        d->y+=2.*c*n.y;
        return 0;
    }
    double turn=ratio*c-__builtin_sqrt(radicand);
    d->x=ratio*d->x+turn*n.x;
    d->y=ratio*d->y+turn*n.y;
    return 1;
}

QFT_GEOM_FN double qft_circle_far(QftMapPoint p,QftMapPoint d,double radius2) {
    double b=p.x*d.x+p.y*d.y,c=qft_map_norm2(p)-radius2;
    double disc=b*b-c;
    return -b+__builtin_sqrt(disc>0.?disc:0.);
}

QFT_GEOM_FN double qft_circle_near(QftMapPoint p,QftMapPoint d,double radius2) {
    double b=p.x*d.x+p.y*d.y,c=qft_map_norm2(p)-radius2;
    double disc=b*b-c;
    return disc>0.?-b-__builtin_sqrt(disc):-1.;
}

QFT_GEOM_FN QftMapPoint qft_refraction_boundary(double y) {
    double slope=.42*y,normal=1./__builtin_sqrt(1.+slope*slope);
    return (QftMapPoint){-normal,slope*normal};
}

QFT_GEOM_FN QftMapPoint qft_refraction_entry(const QftRefractionMap *m,double x) {
    double tilt=.48*x+m->tilt;
    double tangent=m->air_shell*tilt/__builtin_sqrt(1.+tilt*tilt);
    return (QftMapPoint){__builtin_sqrt(1.-tangent*tangent),tangent};
}

QFT_GEOM_FN QftMapReading qft_refraction_trace(const QftRefractionMap *m,QftMapPoint p,QftMapPoint entry,unsigned depth) {
    QftMapPoint d={-entry.x*p.x-entry.y*p.y,-entry.x*p.y+entry.y*p.x};
    double critical=entry.x*entry.x,outer_critical=critical,outer_cosine=entry.x;
    double transmitted=0.,reflectance=1.;
    double travel=0.,gap=critical,remaining=1.,exit_energy=0.,exit_y=0.;
    unsigned inside=0,at_core=0,cached=0;
    for (unsigned step=0;step<depth;++step) {
        QftMapPoint relative={p.x-m->core.x,p.y-m->core.y};
        double length;
        int hit_core=1;
        // A ray starting on a circle has a zero root and a known second root.
        if (inside) length=-2.*(relative.x*d.x+relative.y*d.y);
        else if (at_core) {
            hit_core=0;
            length=qft_circle_far(p,d,1.);
        } else {
            length=2.*outer_cosine;
            double core=qft_circle_near(relative,d,m->radius2);
            hit_core=core>1e-8 && core<length;
            if (hit_core) length=core;
        }
        at_core=hit_core;
        p.x+=length*d.x;p.y+=length*d.y;
        travel+=length;
        if (hit_core) {
            double sign=inside?-m->inv_radius:m->inv_radius;
            QftMapPoint n={sign*(p.x-m->core.x),sign*(p.y-m->core.y)};
            if (qft_snell(&d,n,inside?m->core_shell:m->shell_core,&critical)) inside^=1u;
            cached=0;
        } else {
            // Specular reflections in the same circle preserve incidence.
            // A core encounter breaks that run and invalidates the cache.
            if (!cached) {
                outer_cosine=p.x*d.x+p.y*d.y;
                double eta=m->shell_air;
                outer_critical=1.-eta*eta*(1.-outer_cosine*outer_cosine);
                if (outer_critical>=0.) {
                    transmitted=__builtin_sqrt(outer_critical);
                    double scaled=eta*outer_cosine;
                    double ratio=(scaled-transmitted)/(scaled+transmitted);
                    reflectance=ratio*ratio;
                } else reflectance=1.;
                cached=1;
            }
            critical=outer_critical;
            if (outer_critical>=0.) {
                double emitted=remaining*(1.-reflectance);
                double outgoing_y=m->shell_air*(d.y-outer_cosine*p.y)+transmitted*p.y;
                exit_energy+=emitted;
                exit_y+=emitted*outgoing_y;
                remaining*=reflectance;
            }
            d.x-=2.*outer_cosine*p.x;
            d.y-=2.*outer_cosine*p.y;
        }
        if (__builtin_fabs(critical)<gap) gap=__builtin_fabs(critical);
    }
    return (QftMapReading){.16+.70/(1.+8.*gap)+.62*exit_energy,exit_y+.41*remaining*d.y,
                           .23*travel+.43*exit_y};
}

QFT_GEOM_FN QftMapReading qft_refraction_read(const QftRefractionMap *m,double x,double y,unsigned depth) {
    return qft_refraction_trace(m,qft_refraction_boundary(y),qft_refraction_entry(m,x),depth);
}

QFT_GEOM_FN QftMapReading qft_harper_read(const QftHarperMap *m,double x,double y,unsigned depth) {
    double flux=.18+.115*x+m->flux_shift;
    double c=qft_field_sine(flux+.25),s=qft_field_sine(flux);
    double u=m->phase_cos,v=m->phase_sin,energy=1.38*y;
    double pp=0.,p=1.,edge=1.;
    int sign=1;
    unsigned inversions=0;
    for (unsigned i=0;i<depth;++i) {
        double site=m->amplitude*u+(i&1u?-m->stagger:m->stagger);
        double next=(energy-site)*p-m->hop2[i&1u]*pp;
        if (next!=0.) {
            int side=next<0.?-1:1;
            inversions+=side!=sign;
            sign=side;
        }
        pp=p;p=next;
        double nu=c*u-s*v;
        v=s*u+c*v;
        u=nu;
        double gap=__builtin_fabs(p);
        if (gap<edge) edge=gap;
    }
    double absolute=__builtin_fabs(p);
    return (QftMapReading){.16+1.23/(1.+5.*absolute)+.28/(1.+11.*edge),
                           1.-2.*inversions/(depth+1.),.47*p/(1.+absolute)+.37*inversions};
}

QFT_GEOM_FN void qft_grassmann_read(const QftGrassmannMap *m,double x,double y,double *plucker) {
    const QftMatrix4 *t=&m->transform;
    double z=.39*y+m->bend*x*y,w=.56*x-.31*y*y;
    double u[4],v[4];
    for (unsigned i=0;i<4;++i) {
        u[i]=t->cells[i][0]+t->cells[i][2]*x+t->cells[i][3]*z;
        v[i]=t->cells[i][1]+t->cells[i][2]*y+t->cells[i][3]*w;
    }
    unsigned k=0;
    for (unsigned i=0;i<4;++i) for (unsigned j=i+1;j<4;++j)
        plucker[k++]=u[i]*v[j]-u[j]*v[i];
}

QFT_GEOM_FN QftMapReading qft_geometric_read(unsigned kind,const QftGeometricMap *map,double x,double y,unsigned depth) {
    if (kind==QFT_GEOM_LYNESS) {
        const QftLynessMap *m=&map->rule.lyness;
        double sx=x+m->seed_shift,sy=y-m->seed_shift;
        QftMapPoint start={1.44+.97*sx/(1.+__builtin_fabs(sx)),1.44+.97*sy/(1.+__builtin_fabs(sy))};
        QftMapPoint p=start;
        double fixed=.5*(m->a[0]+m->a[1]),initial=qft_lyness_invariant(start,fixed);
        double closest=2.+.22*(x*x+y*y);
        for (unsigned i=0;i<depth;++i) {
            p=qft_lyness_step(p,m->a[i&1u]);
            double dx=p.x-start.x,dy=p.y-start.y,r2=dx*dx+dy*dy;
            if (r2<closest) closest=r2;
        }
        double change=(qft_lyness_invariant(p,fixed)-initial)/(1.+initial);
        return (QftMapReading){.16+1.30/(1.+6.*closest),3.7*change,.53*p.x-.36*p.y};
    }
    if (kind==QFT_GEOM_HARPER) return qft_harper_read(&map->rule.harper,x,y,depth);
    if (kind==QFT_GEOM_REFRACTION) return qft_refraction_read(&map->rule.refraction,x,y,depth);
    if (kind==QFT_GEOM_MOBIUS) {
        double inverse=1./__builtin_sqrt(1.+x*x+y*y),stretch,middle_stretch;
        QftMapPoint seed={x*inverse,y*inverse};
        QftMapPoint end=qft_disk_apply(map->rule.disk.end,seed,&stretch);
        QftMapPoint middle=qft_disk_apply(map->rule.disk.middle,seed,&middle_stretch);
        double sweep=middle.x*end.y-middle.y*end.x;
        return (QftMapReading){.17+.77*stretch/(1.+stretch)+.42*middle_stretch/(1.+middle_stretch),
                               1.65*sweep,.89*end.x-.57*end.y+.38*middle.y};
    }
    double p[6];
    qft_grassmann_read(&map->rule.grassmann,x,y,p);
    double norm=0.;
    for (unsigned i=0;i<6;++i) norm+=p[i]*p[i];
    double inv=1./__builtin_sqrt(norm),orientation=p[0]*inv;
    return (QftMapReading){.21+1.21/(1.+38.*orientation*orientation)+.39*__builtin_fabs(p[5]*inv),
                           orientation,inv*(1.16*p[1]-.74*p[4]+.63*p[5])};
}

#undef QFT_GEOM_FN
#endif
