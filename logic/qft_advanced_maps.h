#ifndef QFT_ADVANCED_MAPS_H
#define QFT_ADVANCED_MAPS_H
#include "qft_runner_maps.h"

#ifdef __HIP_DEVICE_COMPILE__
#define QFT_ADV_FN static __attribute__((device)) inline
#else
#define QFT_ADV_FN static inline
#endif

typedef struct { double xx,xy,yx,yy; } QftMapJacobian;
typedef struct { double x,y,z; } QftTraceTriple;
typedef struct { double w,x,y,z; } QftMapQuaternion;
typedef struct { QftMapQuaternion phase[2]; } QftLoopAxis;
typedef struct { QftMapPoint c[2],memory,shift; } QftComplexHenon;
typedef struct { double a,b,mix,ratio_sum; } QftSpectralTrace;
typedef struct { QftMapPoint center; double mass,core2,shear; } QftLensPlane;
typedef struct { QftMapPoint center[2]; double first,second,turn; } QftLoopDrive;
typedef struct { double a,b,x_center,y_center; } QftResonanceStage;

enum { QFT_ADV_HENON,QFT_ADV_TRACE,QFT_ADV_LENS,QFT_ADV_HOLONOMY,QFT_ADV_RESONANCE };
#define QFT_ADVANCED_MAPS(X) X(complex_henon,QFT_ADV_HENON) X(spectral_trace,QFT_ADV_TRACE) \
                             X(two_plane_lens,QFT_ADV_LENS) X(holonomy,QFT_ADV_HOLONOMY) \
                             X(shear_resonance,QFT_ADV_RESONANCE)

typedef struct {
    unsigned kind;
    union {
        QftComplexHenon henon;
        QftSpectralTrace trace;
        QftLensPlane lens[2];
        QftLoopDrive loop;
        QftResonanceStage shear[2];
    } rule;
} QftAdvancedMap;

#ifndef __HIP_DEVICE_COMPILE__
static inline QftAdvancedMap qft_advanced_map(unsigned kind,double time,double coupling,double lag,
                                              double separation,double balance) {
    QftAdvancedMap map={.kind=kind};
    double t=time+lag,drive=sin(.63*t+.38*kind),cross=cos(.51*t+.49*kind);
    if (kind==QFT_ADV_HENON) {
        QftComplexHenon *h=&map.rule.henon;
        h->c[0]=(QftMapPoint){-.63+.14*drive+.21*balance,.19+.16*cross+.16*coupling};
        h->c[1]=(QftMapPoint){-.47-.19*cross-.21*balance,-.26+.18*drive-.12*coupling};
        h->memory=(QftMapPoint){.23+.085*coupling,.12+.065*drive};
        h->shift=(QftMapPoint){.61*separation+.16*cross,.19*drive-.23*separation};
    } else if (kind==QFT_ADV_TRACE) {
        double ratio=1.12+.31*coupling+.22*separation+.095*cross;
        map.rule.trace=(QftSpectralTrace){.39*drive+.58*balance,.43*cross-.58*balance,
                                          .25+.25*separation,ratio+1./ratio};
    } else if (kind==QFT_ADV_LENS) {
        double distance=.68+.63*separation;
        map.rule.lens[0]=(QftLensPlane){{-distance+.23*drive,.33*cross},
                                       (.48+.28*coupling)*(1.+.65*balance),.24+.05*cross,.13*drive};
        map.rule.lens[1]=(QftLensPlane){{distance+.21*cross,.34*drive},
                                       (.52+.27*coupling)*(1.-.65*balance),.23+.05*drive,-.14*cross};
    } else if (kind==QFT_ADV_HOLONOMY) {
        double spread=.52+.57*separation;
        map.rule.loop=(QftLoopDrive){{{-spread,.33*drive},{spread,.32*cross}},
                                    (.48+.42*coupling)*(1.+.52*balance),
                                    (.56+.34*coupling)*(1.-.52*balance),.54*drive+.29*cross};
    } else {
        map.rule.shear[0]=(QftResonanceStage){(2.1+2.7*coupling)*(1.+.47*balance),
                                             -(1.8+2.6*coupling)*(1.-.44*balance),
                                             .34*separation+.20*drive,-.31*separation+.17*cross};
        map.rule.shear[1]=(QftResonanceStage){(1.7+2.5*coupling)*(1.-.47*balance),
                                             -(2.0+2.8*coupling)*(1.+.44*balance),
                                             -.34*separation-.18*cross,.31*separation+.15*drive};
    }
    return map;
}
#endif

QFT_ADV_FN QftMapPoint qft_complex_product(QftMapPoint a,QftMapPoint b) {
    return (QftMapPoint){a.x*b.x-a.y*b.y,a.x*b.y+a.y*b.x};
}

QFT_ADV_FN QftMapPoint qft_complex_henon_step(QftMapPoint p,QftMapPoint previous,QftMapPoint c,QftMapPoint a) {
    QftMapPoint memory=qft_complex_product(a,previous);
    return (QftMapPoint){p.x*p.x-p.y*p.y+c.x-memory.x,2.*p.x*p.y+c.y-memory.y};
}

QFT_ADV_FN QftTraceTriple qft_trace_step(QftTraceTriple t) {
    return (QftTraceTriple){2.*t.x*t.y-t.z,t.x,t.y};
}

QFT_ADV_FN double qft_fricke_invariant(QftTraceTriple t) {
    return t.x*t.x+t.y*t.y+t.z*t.z-2.*t.x*t.y*t.z-1.;
}

QFT_ADV_FN QftMapJacobian qft_jacobian_product(QftMapJacobian a,QftMapJacobian b) {
    return (QftMapJacobian){a.xx*b.xx+a.xy*b.yx,a.xx*b.xy+a.xy*b.yy,
                            a.yx*b.xx+a.yy*b.yx,a.yx*b.xy+a.yy*b.yy};
}

QFT_ADV_FN QftMapJacobian qft_lens_step(QftMapPoint *p,const QftLensPlane *lens) {
    double x=p->x-lens->center.x,y=p->y-lens->center.y;
    double inv=1./(lens->core2+x*x+y*y),gain=lens->mass*inv,radial=2.*gain*inv;
    p->x-=(gain+lens->shear)*x;
    p->y-=(gain-lens->shear)*y;
    double off=radial*x*y;
    return (QftMapJacobian){1.-gain-lens->shear+radial*x*x,off,off,
                            1.-gain+lens->shear+radial*y*y};
}

QFT_ADV_FN QftMapQuaternion qft_map_quaternion_product(QftMapQuaternion a,QftMapQuaternion b) {
    return (QftMapQuaternion){a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z,
                             a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,
                             a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,
                             a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w};
}

QFT_ADV_FN QftMapQuaternion qft_map_quaternion_inverse(QftMapQuaternion q) {
    return (QftMapQuaternion){q.w,-q.x,-q.y,-q.z};
}

QFT_ADV_FN QftMapQuaternion qft_map_cayley(double x,double y,double z) {
    double radius=x*x+y*y+z*z,scale=1./(1.+radius);
    return (QftMapQuaternion){(1.-radius)*scale,2.*x*scale,2.*y*scale,2.*z*scale};
}

/* UV differs from VU by twice the cross product of the vector parts.
   Expand UV (VU)^-1 using that difference and unit norm. */
QFT_ADV_FN QftMapQuaternion qft_map_commutator(QftMapQuaternion u,QftMapQuaternion v) {
    double x=u.y*v.z-u.z*v.y,y=u.z*v.x-u.x*v.z,z=u.x*v.y-u.y*v.x;
    double mx=u.w*v.x+v.w*u.x-x,my=u.w*v.y+v.w*u.y-y,mz=u.w*v.z+v.w*u.z-z;
    double scalar=u.w*v.w-u.x*v.x-u.y*v.y-u.z*v.z;
    return (QftMapQuaternion){1.-2.*(x*x+y*y+z*z),
                              2.*(scalar*x-(y*mz-z*my)),
                              2.*(scalar*y-(z*mx-x*mz)),
                              2.*(scalar*z-(x*my-y*mx))};
}

QFT_ADV_FN QftLoopAxis qft_loop_column(const QftLoopDrive *s,double x) {
    double t=x-s->center[0].x,u=x-s->center[1].x+.21;
    double a=s->first/(1.+.41*t*t),b=s->first/(1.+.49*u*u);
    return (QftLoopAxis){{qft_map_cayley(a*t,a*(.55+s->turn),a*(.21+.23*t*t)),
                          qft_map_cayley(b*(.26+.37*u*u),b*u,b*(.55-s->turn))}};
}

QFT_ADV_FN QftLoopAxis qft_loop_row(const QftLoopDrive *s,double y) {
    double t=y-s->center[1].y,u=y-s->center[0].y-.19;
    double a=s->second/(1.+.36*t*t),b=s->second/(1.+.48*u*u);
    return (QftLoopAxis){{qft_map_cayley(a*(.61-s->turn),a*t,-a*(.33+.21*t*t)),
                          qft_map_cayley(b*u,b*(.61+s->turn),-b*(.24+.32*u*u))}};
}

QFT_ADV_FN QftMapReading qft_loop_read(QftLoopAxis u,QftLoopAxis v,unsigned depth) {
    QftMapQuaternion stage[]={qft_map_commutator(u.phase[0],v.phase[0]),qft_map_commutator(v.phase[1],u.phase[1])};
    QftMapQuaternion h={1.,0.,0.,0.};
    double peak=0.;
    for (unsigned i=0;i<depth;++i) {
        h=qft_map_quaternion_product(stage[i&1u],h);
        double effect=1.-h.w;
        if (effect>peak) peak=effect;
    }
    return (QftMapReading){.13+1.05*peak,h.z,1.34*(1.-h.w)+.58*(h.x+h.y)};
}

/* Period two, with matching values and first derivatives on the seam. */
QFT_ADV_FN double qft_resonance_wave(double t,double *derivative) {
    t=qft_cat_wrap(t);
    double r=__builtin_fabs(t),u=1.-r,q=1.+.34*t;
    *derivative=(u*u-2.*r*u)*q+.34*t*u*u;
    return t*u*u*q;
}

QFT_ADV_FN void qft_resonance_step(QftMapPoint *p,QftMapJacobian *j,const QftResonanceStage *s) {
    double slope_x,slope_y;
    p->x=qft_cat_wrap(p->x+s->a*qft_resonance_wave(p->y-s->y_center,&slope_x));
    p->y=qft_cat_wrap(p->y+s->b*qft_resonance_wave(p->x-s->x_center,&slope_y));
    double a=s->a*slope_x,b=s->b*slope_y;
    j->xx+=a*j->yx;
    j->xy+=a*j->yy;
    j->yx+=b*j->xx;
    j->yy+=b*j->xy;
}

QFT_ADV_FN QftMapReading qft_advanced_read(unsigned kind,const QftAdvancedMap *map,double x,double y,unsigned depth) {
    if (kind==QFT_ADV_HENON) {
        const QftComplexHenon *h=&map->rule.henon;
        QftMapPoint p={.48*x,.48*y},previous={.37*p.x+h->shift.x,-.37*p.y+h->shift.y};
        QftMapPoint tangent={1.,0.},previous_tangent={.37,0.};
        double last_radius=p.x*p.x+p.y*p.y,life=1.;
        for (unsigned i=0;i<depth;++i) {
            QftMapPoint product=qft_complex_product(p,tangent);
            QftMapPoint history=qft_complex_product(h->memory,previous_tangent);
            previous_tangent=tangent;
            tangent=(QftMapPoint){2.*product.x-history.x,2.*product.y-history.y};
            QftMapPoint next=qft_complex_henon_step(p,previous,h->c[i&1u],h->memory);
            previous=p;
            p=next;
            last_radius=p.x*p.x+p.y*p.y;
            if (last_radius>20.) {
                life=(double)(i+1)/(depth+1.);
                break;
            }
        }
        double stretch=tangent.x*tangent.x+tangent.y*tangent.y;
        double relief=stretch/(3.+stretch);
        return (QftMapReading){.14+.92*relief*life,p.x/(1.+__builtin_fabs(p.x)),
                               .9*relief+.31*life+.41*p.y/(1.+last_radius)};
    }
    if (kind==QFT_ADV_TRACE) {
        const QftSpectralTrace *s=&map->rule.trace;
        double a=.89*x+s->a,b=.89*y+s->mix*x+s->b;
        QftTraceTriple t={.5*(a*b-s->ratio_sum),.5*b,.5*a};
        double invariant=qft_fricke_invariant(t),lifetime=1.,margin=1.;
        for (unsigned i=0;i<depth;++i) {
            t=qft_trace_step(t);
            double absolute=__builtin_fabs(t.x),gap=__builtin_fabs(absolute-1.);
            if (gap<margin) margin=gap;
            if (absolute>12.) {
                lifetime=(double)(i+1)/(depth+1.);
                break;
            }
        }
        double gap=__builtin_fabs(t.x)-1.;
        return (QftMapReading){.19+.84*lifetime/(1.+5.*margin),gap/(1.+__builtin_fabs(gap)),
                               .83*t.x/(1.+__builtin_fabs(t.x))+.51*invariant/(1.+__builtin_fabs(invariant))};
    }
    if (kind==QFT_ADV_LENS) {
        QftMapPoint p={x,y};
        QftMapJacobian j={1.,0.,0.,1.};
        for (unsigned i=0;i<depth;++i) {
            QftMapJacobian one=qft_lens_step(&p,&map->rule.lens[i&1u]);
            j=qft_jacobian_product(one,j);
        }
        double det=j.xx*j.yy-j.xy*j.yx,absolute=__builtin_fabs(det);
        return (QftMapReading){.19+1.24/(.51+2.7*absolute),det/(1.+absolute),
                               .89*(p.x*p.x+p.y*p.y)+.41*det/(1.+absolute)};
    }
    if (kind==QFT_ADV_HOLONOMY) {
        const QftLoopDrive *s=&map->rule.loop;
        return qft_loop_read(qft_loop_column(s,x),qft_loop_row(s,y),depth);
    }
    const QftResonanceStage *s=map->rule.shear;
    QftMapPoint p={qft_cat_wrap(.55*x),qft_cat_wrap(.55*y)},start=p;
    QftMapJacobian j={1.,0.,0.,1.};
    for (unsigned i=0;i<depth;++i) qft_resonance_step(&p,&j,&s[i&1u]);
    double strain=j.xx*j.xx+j.xy*j.xy+j.yx*j.yx+j.yy*j.yy;
    double trace=j.xx+j.yy,edge=__builtin_fabs(trace)-2.;
    double dx=qft_cat_wrap(p.x-start.x),dy=qft_cat_wrap(p.y-start.y);
    return (QftMapReading){.11+1.16*(strain-2.)/(5.+strain),edge/(1.+__builtin_fabs(edge)),
                           .81*p.x-.72*p.y+.45*(dx*dx+dy*dy)};
}

#undef QFT_ADV_FN
#endif
