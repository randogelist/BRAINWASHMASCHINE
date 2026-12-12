#ifndef QFT_RUNNER_MAPS_H
#define QFT_RUNNER_MAPS_H

#ifdef __HIP_DEVICE_COMPILE__
#define QFT_MAP_FN static __attribute__((device)) inline
#else
#include <math.h>
#define QFT_MAP_FN static inline
#endif

typedef struct { double x,y; } QftMapPoint;
typedef struct { double intensity,polarity,level; } QftMapReading;
typedef struct { double a,b,shift; } QftQuadraticKick;
typedef struct { double mu,shift; } QftMcMillanKick;
typedef struct { QftMapPoint pole[2]; double threshold[2],axis,inv_axis,inv_axis2,slope; } QftEllipseMap;
typedef struct { double ab,bc,ca; } QftCyclicRates;
typedef struct { QftMapPoint center[3]; QftCyclicRates rate[2]; } QftCyclicMap;
typedef struct { QftMapPoint shift[2]; double edge[3]; } QftMirrorMap;
typedef struct { double a,b,c,d,shift; } QftTinkerbellKick;
typedef struct { QftMapPoint center; double push,twist,contraction; } QftSpiralKick;
typedef struct { double shear,x_shift,y_shift; } QftCatKick;
typedef struct { double cost[3],bias[3]; } QftRelayKick;
typedef struct { double a,b,c; } QftRelayState;

enum { QFT_MAP_HENON, QFT_MAP_MCMILLAN, QFT_MAP_ELLIPSE, QFT_MAP_CYCLIC, QFT_MAP_MIRROR,
       QFT_MAP_LOZI, QFT_MAP_TINKERBELL, QFT_MAP_SPIRAL, QFT_MAP_CAT, QFT_MAP_RELAY };

typedef struct {
    unsigned kind;
    union {
        QftQuadraticKick henon[2];
        QftMcMillanKick mcmillan[2];
        QftEllipseMap ellipse;
        QftCyclicMap cyclic;
        QftMirrorMap mirror;
        QftQuadraticKick lozi[2];
        QftTinkerbellKick tinkerbell[2];
        QftSpiralKick spiral[2];
        QftCatKick cat[2];
        QftRelayKick relay[2];
    } rule;
} QftRunnerMap;

#ifndef __HIP_DEVICE_COMPILE__
/* Time sets the algebraic coefficients for one portrait. No time steps are
   integrated between frames. The signed lag advances only the drive. */
static inline QftRunnerMap qft_runner_map(unsigned kind,double time,double coupling,double lag,
                                           double separation,double balance) {
    QftRunnerMap map={.kind=kind};
    double t=time+lag;
    double drive=sin(.71*t+.39*kind),cross=cos(.49*t+.62*kind);
    if (kind==QFT_MAP_HENON) {
        map.rule.henon[0]=(QftQuadraticKick){1.09+.18*coupling+.14*drive+.12*balance,
                                           .26+.045*cross,.37*separation+.19*cross};
        map.rule.henon[1]=(QftQuadraticKick){1.13+.14*coupling-.12*cross-.12*balance,
                                           .24+.045*drive,-.37*separation-.16*drive};
    } else if (kind==QFT_MAP_MCMILLAN) {
        map.rule.mcmillan[0]=(QftMcMillanKick){1.51+.39*coupling+.22*drive+.27*balance,
                                             .63*separation+.17*cross};
        map.rule.mcmillan[1]=(QftMcMillanKick){1.66+.39*coupling-.19*cross-.27*balance,
                                             -.63*separation-.14*drive};
    } else if (kind==QFT_MAP_ELLIPSE) {
        QftEllipseMap *e=&map.rule.ellipse;
        double angle=.43*t+.23*cross,spread=1.6+.64*separation;
        e->pole[0]=(QftMapPoint){cos(angle),sin(angle)};
        e->pole[1]=(QftMapPoint){cos(angle+spread),sin(angle+spread)};
        double width=.13+.12*coupling;
        e->threshold[0]=cos(width*(1.+.65*balance));
        e->threshold[1]=cos(width*(1.-.65*balance));
        double axis2=.57+.13*cross-.07*coupling;
        e->axis=sqrt(axis2);
        e->inv_axis=1./e->axis;
        e->inv_axis2=1./axis2;
        e->slope=.42*drive+.18*balance;
    } else if (kind==QFT_MAP_CYCLIC) {
        QftCyclicMap *p=&map.rule.cyclic;
        const double turn=0x1.921fb54442d18p+2;
        for (unsigned i=0;i<3;++i) {
            double angle=turn*i/3.+.34*t+.12*drive*i,radius=(1.03+.81*separation)*(.83+.12*i);
            p->center[i]=(QftMapPoint){radius*cos(angle),radius*sin(angle)};
        }
        double speed=.24+.21*coupling;
        p->rate[0]=(QftCyclicRates){speed*(.82+.13*drive+.21*balance),
                                   speed*(1.07+.15*cross),speed*(.98-.19*balance)};
        p->rate[1]=(QftCyclicRates){speed*(1.03-.16*cross),
                                   speed*(.83+.14*drive-.21*balance),speed*(1.02+.18*balance)};
    } else if (kind==QFT_MAP_MIRROR) {
        QftMirrorMap *m=&map.rule.mirror;
        m->edge[0]=.71+.28*separation+.11*drive;
        m->edge[1]=.80+.20*separation+.07*cross;
        m->edge[2]=.70+.30*separation-.05*drive;
        m->shift[0]=(QftMapPoint){(.29+.21*coupling)*(1.+.40*balance),.24*cross+.08};
        m->shift[1]=(QftMapPoint){-.31*drive-.11,(.24+.19*coupling)*(1.-.40*balance)};
    } else if (kind==QFT_MAP_LOZI) {
        map.rule.lozi[0]=(QftQuadraticKick){1.29+.17*coupling+.14*drive+.12*balance,
                                          .31+.07*cross,.41*separation+.14*cross};
        map.rule.lozi[1]=(QftQuadraticKick){1.42+.15*coupling-.12*cross-.12*balance,
                                          .28+.07*drive,-.41*separation-.16*drive};
    } else if (kind==QFT_MAP_TINKERBELL) {
        map.rule.tinkerbell[0]=(QftTinkerbellKick){.76+.08*coupling+.09*drive,-.57+.16*balance,
                                                .54+.15*cross,.48+.14*balance,.35*separation+.11*cross};
        map.rule.tinkerbell[1]=(QftTinkerbellKick){.80+.05*coupling-.08*cross,-.51-.16*balance,
                                                .69-.15*drive,.41-.14*balance,-.35*separation-.11*drive};
    } else if (kind==QFT_MAP_SPIRAL) {
        double spread=.42+.53*separation;
        map.rule.spiral[0]=(QftSpiralKick){{-spread,.32*drive},.31*(1.+.62*balance),
                                          .23+.49*coupling+.28*cross,.83+.035*drive};
        map.rule.spiral[1]=(QftSpiralKick){{spread,.30*cross},-.29*(1.-.62*balance),
                                          -.29-.39*coupling+.29*drive,.84-.035*cross};
    } else if (kind==QFT_MAP_CAT) {
        map.rule.cat[0]=(QftCatKick){(.38+.55*coupling)*(1.+.63*balance),.23*drive+.38*separation,.20*cross};
        map.rule.cat[1]=(QftCatKick){-(.42+.49*coupling)*(1.-.63*balance),.24*cross-.38*separation,.22*drive};
    } else {
        double spread=.22+.25*separation,advance=.08+.15*coupling;
        map.rule.relay[0]=(QftRelayKick){{spread+.10*cross,spread+.13,spread-.08*drive},
                                        {advance*(1.+.74*balance),.13*drive,-.11*cross}};
        map.rule.relay[1]=(QftRelayKick){{spread+.17,spread+.09*drive,spread-.09*cross},
                                        {-.12*drive,advance*(1.-.74*balance),.12*cross}};
    }
    return map;
}
#endif

QFT_MAP_FN QftMapPoint qft_henon_kick(QftMapPoint p,QftQuadraticKick kick) {
    double x=p.x-kick.shift;
    return (QftMapPoint){kick.a-x*x+kick.b*p.y+kick.shift,x};
}

QFT_MAP_FN QftMapPoint qft_mcmillan_kick(QftMapPoint p,QftMcMillanKick kick) {
    double x=p.x-kick.shift,y=p.y-kick.shift;
    return (QftMapPoint){p.y,kick.shift-x+kick.mu*y/(1.+y*y)};
}

QFT_MAP_FN double qft_mcmillan_invariant(QftMapPoint p,QftMcMillanKick kick) {
    double x=p.x-kick.shift,y=p.y-kick.shift,xy=x*y;
    return x*x+y*y+xy*xy-kick.mu*xy;
}

/* p starts on the ellipse. The nonzero root of its next line intersection
   is explicit, so tracing a reflection needs no root iteration. */
QFT_MAP_FN double qft_ellipse_reflect(QftMapPoint *p,QftMapPoint *d,double inv_axis2) {
    double dot=p->x*d->x+inv_axis2*p->y*d->y;
    double length=-2.*dot/(d->x*d->x+inv_axis2*d->y*d->y);
    p->x+=length*d->x;
    p->y+=length*d->y;
    double nx=p->x,ny=inv_axis2*p->y;
    double impulse=2.*(d->x*nx+d->y*ny)/(nx*nx+ny*ny);
    d->x-=impulse*nx;
    d->y-=impulse*ny;
    return length;
}

QFT_MAP_FN void qft_cyclic_kick(double *a,double *b,double *c,QftCyclicRates rate) {
    double ab=rate.ab*(*a)*(*b),bc=rate.bc*(*b)*(*c),ca=rate.ca*(*c)*(*a);
    *a+=ab-ca;
    *b+=bc-ab;
    *c+=ca-bc;
}

QFT_MAP_FN unsigned qft_mirror_fold(QftMapPoint *p,const double *edge) {
    const double s=0x1.bb67ae8584caap-1;
    double a=p->x-edge[0],b=-.5*p->x+s*p->y-edge[1],c=-.5*p->x-s*p->y-edge[2];
    if (a<=0. && b<=0. && c<=0.) return 0;
    if (a>=b && a>=c) {
        p->x-=2.*a;
        return 1;
    }
    if (b>=c) {
        p->x+=b;
        p->y-=2.*s*b;
        return 2;
    }
    p->x+=c;
    p->y+=2.*s*c;
    return 3;
}

QFT_MAP_FN QftMapReading qft_runner_read(const QftRunnerMap *map,double x,double y,unsigned depth) {
    if (map->kind==QFT_MAP_HENON) {
        QftMapPoint start={.56*x,.54*y},p=start;
        double closest=2.+.16*(x*x+y*y),fold=__builtin_fabs(p.x);
        for (unsigned i=0;i<depth;++i) {
            p=qft_henon_kick(p,map->rule.henon[i&1u]);
            double dx=p.x-start.x,dy=p.y-start.y,r2=dx*dx+dy*dy;
            if (r2<closest) closest=r2;
            if (__builtin_fabs(p.x)<fold) fold=__builtin_fabs(p.x);
            if (__builtin_fabs(p.x)>4.) {
                double life=(double)(i+1)/(depth+1);
                return (QftMapReading){.1+.44*life,p.x/(1.+__builtin_fabs(p.x))-.5,life*3.+.21*fold};
            }
        }
        return (QftMapReading){.29+1.35/(1.+8.*closest),p.x,.88*fold+.32*p.y};
    }
    if (map->kind==QFT_MAP_MCMILLAN) {
        QftMapPoint p={.64*x,.64*y};
        QftMcMillanKick anchor=map->rule.mcmillan[0];
        double initial=qft_mcmillan_invariant(p,anchor);
        for (unsigned i=0;i<depth;++i) p=qft_mcmillan_kick(p,map->rule.mcmillan[i&1u]);
        double final=qft_mcmillan_invariant(p,anchor),drift=(final-initial)/(1.+__builtin_fabs(initial));
        return (QftMapReading){.18+1.08*__builtin_fabs(drift),drift,.34*p.x-.52*p.y};
    }
    if (map->kind==QFT_MAP_ELLIPSE) {
        const QftEllipseMap *e=&map->rule.ellipse;
        double u=.58*x,uu=u*u,inv=1./(1.+uu);
        QftMapPoint p={(1.-uu)*inv,2.*u*inv*e->axis};
        double tangent=.57*y+e->slope,ny=e->inv_axis2*p.y;
        QftMapPoint d={-p.x+tangent*ny,-ny-tangent*p.x};
        double travel=0.,min_gap=1.;
        for (unsigned i=0;i<depth;++i) {
            travel+=qft_ellipse_reflect(&p,&d,e->inv_axis2);
            double normalized_y=p.y*e->inv_axis;
            for (unsigned hole=0;hole<2;++hole) {
                double gap=e->threshold[hole]-(p.x*e->pole[hole].x+normalized_y*e->pole[hole].y);
                if (gap<0.) return (QftMapReading){1.28-.78*i/(depth+1.),hole?-.83:.83,.26*travel+.37*i};
                if (gap<min_gap) min_gap=gap;
            }
        }
        return (QftMapReading){.19+.56/(1.+34.*min_gap),.42*p.y,.31*travel+.49*p.x};
    }
    if (map->kind==QFT_MAP_CYCLIC) {
        const QftCyclicMap *m=&map->rule.cyclic;
        double weight[3];
        for (unsigned i=0;i<3;++i) {
            double dx=x-m->center[i].x,dy=y-m->center[i].y;
            weight[i]=1./(.31+dx*dx+dy*dy);
        }
        double total=1./(weight[0]+weight[1]+weight[2]);
        double a=total*weight[0],b=total*weight[1],c=total*weight[2],initial=b;
        for (unsigned i=0;i<depth;++i) qft_cyclic_kick(&a,&b,&c,m->rate[i&1u]);
        double peak=a>b?a:b;
        peak=peak>c?peak:c;
        return (QftMapReading){2.3*(peak-1./3.),1.8*(a-c),3.1*b+1.7*(b-initial)};
    }
    const QftMirrorMap *m=&map->rule.mirror;
    QftMapPoint p={x,y};
    unsigned word=0,reflections=0;
    for (unsigned i=0;i<depth;++i) {
        QftMapPoint shift=m->shift[i&1u];
        p.x+=shift.x;p.y+=shift.y;
        unsigned hit=qft_mirror_fold(&p,m->edge);
        word=4*word+hit;
        reflections+=hit!=0;
    }
    double dx=p.x-x,dy=p.y-y,travel=dx*dx+dy*dy;
    double branch=(double)(word%13)/13.;
    return (QftMapReading){.16+1.05*travel/(1.+travel)+.32*reflections/(depth+1.),2.*branch-1.,p.x-.83*p.y+.24*branch};
}


QFT_MAP_FN QftMapPoint qft_lozi_kick(QftMapPoint p,QftQuadraticKick kick) {
    double x=p.x-kick.shift;
    return (QftMapPoint){1.-kick.a*__builtin_fabs(x)+kick.b*p.y+kick.shift,x};
}

QFT_MAP_FN QftMapPoint qft_tinkerbell_kick(QftMapPoint p,QftTinkerbellKick kick) {
    double x=p.x-kick.shift,y=p.y;
    return (QftMapPoint){x*x-y*y+kick.a*x+kick.b*y+kick.shift,2.*x*y+kick.c*x+kick.d*y};
}

QFT_MAP_FN QftMapPoint qft_spiral_kick(QftMapPoint p,QftSpiralKick kick) {
    double x=p.x-kick.center.x,y=p.y-kick.center.y;
    double tangent=kick.twist/(.62+x*x+y*y),square=tangent*tangent;
    double scale=kick.contraction/(1.+square);
    return (QftMapPoint){kick.center.x+kick.push+scale*((1.-square)*x-2.*tangent*y),
                         kick.center.y+scale*(2.*tangent*x+(1.-square)*y)};
}

QFT_MAP_FN double qft_cat_wrap(double x) {
    return x-2.*__builtin_floor(.5*(x+1.));
}

/* Both integer matrices have unit determinant. The periodic shear uses the
   already wrapped second coordinate and so also descends to the torus. */
QFT_MAP_FN QftMapPoint qft_cat_kick(QftMapPoint p,QftCatKick kick,unsigned stage) {
    double sum=p.x+p.y,x=sum+(stage?0.:p.x),y=sum+(stage?p.y:0.);
    y=qft_cat_wrap(y+kick.y_shift);
    x=qft_cat_wrap(x+kick.x_shift+kick.shear*y*(1.-__builtin_fabs(y)));
    return (QftMapPoint){x,y};
}

QFT_MAP_FN double qft_relay_channel(double own,double incoming,double cost,double bias) {
    double proposal=incoming-cost;
    return (own>proposal?own:proposal)+bias;
}

QFT_MAP_FN QftRelayState qft_relay_kick(QftRelayState p,const QftRelayKick *kick,unsigned stage) {
    QftRelayState next={
        qft_relay_channel(p.a,stage?p.c:p.b,kick->cost[0],kick->bias[0]),
        qft_relay_channel(p.b,stage?p.a:p.c,kick->cost[1],kick->bias[1]),
        qft_relay_channel(p.c,stage?p.b:p.a,kick->cost[2],kick->bias[2])
    };
    double peak=next.a>next.b?next.a:next.b;
    peak=peak>next.c?peak:next.c;
    return (QftRelayState){next.a-peak,next.b-peak,next.c-peak};
}

QFT_MAP_FN QftMapReading qft_extended_map_read(const QftRunnerMap *map,double x,double y,unsigned depth) {
    if (map->kind==QFT_MAP_LOZI || map->kind==QFT_MAP_TINKERBELL) {
        int lozi=map->kind==QFT_MAP_LOZI;
        QftMapPoint p={lozi?.53*x:.44*x,lozi?.54*y:.44*y};
        double last=p.x,closest=2.+.13*(p.x*p.x+p.y*p.y),orientation=0.;
        unsigned crossings=0;
        for (unsigned i=0;i<depth;++i) {
            QftMapPoint before=p;
            p=lozi?qft_lozi_kick(p,map->rule.lozi[i&1u]):qft_tinkerbell_kick(p,map->rule.tinkerbell[i&1u]);
            double dx=p.x-before.x,dy=p.y-before.y,r2=dx*dx+dy*dy;
            if (r2<closest) closest=r2;
            crossings+=(last<0.)!=(p.x<0.);
            orientation+=before.x*p.y-before.y*p.x;
            last=p.x;
            if (__builtin_fabs(p.x)>4. || __builtin_fabs(p.y)>4.) {
                double life=(double)(i+1)/(depth+1);
                return (QftMapReading){.14+.59*life,p.x/(1.+__builtin_fabs(p.x)),life*2.7+.15*p.y};
            }
        }
        if (lozi) return (QftMapReading){.21+.53*crossings/(depth+1.)+.56/(1.+7.*closest),
                                        p.x,.49*p.y+.23*crossings};
        return (QftMapReading){.20+1.11/(1.+7.*closest),orientation,.37*p.x+.51*p.y};
    }
    if (map->kind==QFT_MAP_SPIRAL) {
        QftMapPoint p={x,y};
        double previous=p.x*p.x+p.y*p.y,radial=0.,angular=0.;
        for (unsigned i=0;i<depth;++i) {
            QftMapPoint before=p;
            p=qft_spiral_kick(p,map->rule.spiral[i&1u]);
            double radius=p.x*p.x+p.y*p.y;
            radial+=__builtin_fabs(radius-previous);
            angular+=before.x*p.y-before.y*p.x;
            previous=radius;
        }
        return (QftMapReading){.13+1.18*radial/(2.+radial),angular/(1.+radial),.66*previous+.36*p.y};
    }
    if (map->kind==QFT_MAP_CAT) {
        QftMapPoint p={qft_cat_wrap(.65*x),qft_cat_wrap(.65*y)};
        double transport=0.,flux=0.;
        for (unsigned i=0;i<depth;++i) {
            QftMapPoint before=p;
            p=qft_cat_kick(p,map->rule.cat[i&1u],i&1u);
            transport+=__builtin_fabs(p.x-before.x)+__builtin_fabs(p.y-before.y);
            flux+=p.x-p.y;
        }
        return (QftMapReading){.17+.31*transport/(depth+1.),flux/(depth+1.),1.24*p.x+.73*p.y};
    }
    QftRelayState p={x+.17*y,y-.22*x,-.51*x-.65*y};
    double spread=0.,bias=0.,trace=0.;
    for (unsigned i=0;i<=depth;++i) {
        double hi=p.a>p.b?p.a:p.b,lo=p.a<p.b?p.a:p.b;
        hi=hi>p.c?hi:p.c;
        lo=lo<p.c?lo:p.c;
        spread+=hi-lo;
        bias+=p.a-p.c;
        trace+=.95*p.b-.46*p.c;
        if (i<depth) p=qft_relay_kick(p,&map->rule.relay[i&1u],i&1u);
    }
    return (QftMapReading){.23+1.12*spread/(.8*(depth+1.)+spread),bias/(depth+1.),trace/(depth+1.)};
}

#undef QFT_MAP_FN
#endif
