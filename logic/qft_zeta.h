#ifndef QFT_ZETA_H
#define QFT_ZETA_H
#include "qft_archive.h"
#define ZP_PI 3.1415926535897932384626433832795
#ifdef __HIP_DEVICE_COMPILE__
#define ZP static __attribute__((device,always_inline)) inline
#else
#include <math.h>
#define ZP static inline
#endif
enum { ZP_TREE, ZP_PACKET, ZP_TORUS, ZP_NEWTON, ZP_MEMORY };
typedef struct {
    ArchiveZ roots[24],turn[16],a,b,c;
    double length[16],radius,scale;
    unsigned kind,depth,roots_n,count;
} ZetaMap;
typedef struct { ArchiveZ start,end; unsigned level,sign; } ZetaEdge;

#ifndef __HIP_DEVICE_COMPILE__
/* Direct defects, avoiding the subtraction of nearly equal values.
   Euler-Maclaurin tail at 64 through B_8 for exponents 3..65. */
static inline double zp_defect(unsigned j) {
    double p=2.*j+1.,t=pow(64.,-p),s=64.*t/(p-1.)+.5*t;
    const double b[]={1./12.,-1./720.,1./30240.,-1./1209600.};
    t*=p/64.;
    for(unsigned k=0;k<4;k++) {
        s+=b[k]*t;
        t*=(p+2.*k+1.)*(p+2.*k+2.)/4096.;
    }
    for(unsigned n=63;n>=2;n--) s+=pow((double)n,-p);
    return s;
}
static inline ArchiveZ zp_unit(double x) {return aq_z(cos(x),sin(x));}
static inline ZetaMap zp_map(unsigned kind,unsigned depth,double phase,double extent,double gain,
                             double u,double v) {
    ZetaMap m={0};
    m.kind=kind; m.depth=depth>16?16:depth;
    m.scale=.32+.68*extent;
    m.roots[0]=zp_unit(phase);
    if (kind==ZP_NEWTON) {
        /* w = 9+6z. D_4(w)(1-eta*w*F_4(w)), made monic in z. */
        const double r[]={-5./6.,0.,7./6.};
        double b0=0.,b1=0.,b2=0.;
        for(unsigned i=0;i<3;i++) {
            double x=r[(i+1)%3],y=r[(i+2)%3],w=1./(i+2.);
            b2+=w; b1-=(x+y)*w; b0+=x*y*w;
        }
        ArchiveZ eta=aq_z(.48*(gain-1.)+.69*u,.15+.79*v);
        ArchiveZ lead=aq_add(aq_z(1.,0.),aq_scale(eta,b2));
        m.a=aq_div(aq_add(aq_z(-1./3.,0.),aq_scale(eta,b1+1.5*b2)),lead);
        m.b=aq_div(aq_add(aq_z(-35./36.,0.),aq_scale(eta,b0+1.5*b1)),lead);
        m.c=aq_div(aq_scale(eta,1.5*b0),lead);
        m.scale*=1.8;
    } else if(kind==ZP_MEMORY) {
        m.scale*=1.52;
        m.a=aq_z(-.63+.32*u,.152+.31*v);
        m.b=aq_z(.079*gain+.04*v,.048*u);
        m.c=aq_z(.06+.13*v,.16+.15*u);
    } else {
        /* A thread gets its own immutable table after first use. */
        static _Thread_local double value[32];
        if(value[0]==0.) for(unsigned i=0;i<32;i++) value[i]=zp_defect(i+1);
        unsigned d=m.depth;
        if(kind==ZP_PACKET) {
            m.count=1u<<d;
            m.roots[0]=zp_unit(phase+.19*v);
            m.roots[1]=zp_unit(phase+.42+1.7*u-.32*v);
            m.radius=.91;
            for(unsigned j=0;j<d;j++) {
                double w=0.;
                for(unsigned i=j;i<32;i+=d) w+=value[i];
                /* Binary angular code with the periodic AR-16 correction. */
                double f=ZP_PI/(2u<<j)+(ZP_PI/5.)*(.25+3.1*gain+2.7*v)*w;
                m.turn[j]=zp_unit(f);
            }
        } else {
            int graded=kind==ZP_TORUS;
            m.roots_n=graded?7:21;
            double lambda=graded?.655+.094*(gain-1.)+.051*u:
                                 .25+(gain-1.)*(gain>1.?.515:.17);
            m.radius=graded?.15+.08*v:.225+.22*u;
            double len=(.947-m.radius)*(1.-lambda)*1.023;
            if(graded) len*=1.085;
            for(unsigned j=0;j<m.roots_n;j++) {
                double phi=phase+.32*v+2.*ZP_PI*j/m.roots_n;
                m.roots[j]=zp_unit(phi);
            }
            for(unsigned j=0;j<d;j++) {
                double angle=ZP_PI/7.+(ZP_PI/5.)*value[j];
                if(graded) {
                    double a=2.*ZP_PI*ldexp(value[j],(int)j+1);
                    double b=2.*ZP_PI*pow(3.,j+1)*value[j];
                    angle+=.43*(.5-cos(a)*u+sin(b)*v)+.245*sin(b);
                }
                m.turn[j]=zp_unit(angle);
                m.length[j]=len; len*=lambda;
            }
            m.count=m.roots_n*((2u<<d)-2u);
        }
    }
    return m;
}
#endif
ZP ArchiveZ zp_signed(ArchiveZ z,unsigned bit) {return aq_z(z.x,bit?z.y:-z.y);}
ZP ZetaEdge zp_edge(const ZetaMap *m,unsigned i,unsigned view) {
    ZetaEdge e;
    if(m->kind==ZP_PACKET) {
        unsigned d=m->depth,mask=(1u<<d)-1,shift=(view==2?3u:1u)%(d?d:1);
        unsigned word=((i<<shift)|(i>>(d-shift)))&mask;
        ArchiveZ a=m->roots[0],b=m->roots[1];
        for(unsigned j=0;j<d;j++) {
            unsigned bit=1u<<(d-1-j);
            a=aq_mul(a,zp_signed(m->turn[j],i&bit));
            b=aq_mul(b,zp_signed(m->turn[j],word&bit));
        }
        e.start=aq_scale(a,m->radius);
        e.end=aq_scale(b,m->radius);
        e.level=d; e.sign=(i>>((d?d:1)-1))&1u;
    } else {
        unsigned per=(2u<<m->depth)-2u;
        unsigned node=i%per+2;
        unsigned level=31u-__builtin_clz(node);
        ArchiveZ dir=m->roots[i/per],p=aq_scale(dir,m->radius);
        e.start=p;
        for(unsigned j=0;j<level;j++) {
            dir=aq_mul(dir,zp_signed(m->turn[j],node&(1u<<(level-1-j))));
            e.start=p;
            p=aq_add(p,aq_scale(dir,m->length[j]));
        }
        e.end=p; e.level=level; e.sign=node&1u;
    }
    return e;
}
ZP ArchiveZ zp_polynomial(const ZetaMap *m,ArchiveZ z) {
    return aq_madd(z,aq_madd(z,aq_add(z,m->a),m->b),m->c);
}
ZP ArchiveReading zp_orbit(const ZetaMap *m,ArchiveZ z) {
    ArchiveZ mem=aq_z(0,0),seed=z;
    ArchiveReading r={z,z,1.,1.,aq_norm(z),0,0,0};
    double denom=1.;
    for(unsigned j=0;j<m->depth;j++) {
        ArchiveZ old=z,t=aq_sq(z);
        if(m->kind==ZP_NEWTON) {
            ArchiveZ dp=aq_madd(z,aq_add(aq_scale(z,3.),aq_scale(m->a,2.)),m->b);
            z=aq_sub(z,aq_div(zp_polynomial(m,z),dp));
        } else {
            /* w=6.5+2.5z. 2.5 F_3(w)=(5z-1)/(6(1-z^2)). */
            ArchiveZ f=aq_div(aq_z((5.*z.x-1.)/6.,(5.*z.y)/6.),aq_z(1.-t.x,-t.y));
            z=aq_madd(m->b,f,aq_madd(m->c,mem,aq_add(t,m->a)));
            mem=aq_scale(aq_add(mem,aq_sub(old,seed)),.5);
        }
        double n=aq_norm(z),line=__builtin_fabs(__builtin_fma(.27,z.x,z.y)-.07);
        double ring=__builtin_fabs(n-.55);
        if(line<r.line){r.line=line;r.hit=j;r.near_z=z;}
        if(ring*denom<r.ring*(n+.55)){r.ring=ring;denom=n+.55;r.band=j;}
        r.n=j+1;r.r2=n;
        if(m->kind==ZP_NEWTON) {
            if(n>1.e16 || aq_norm(aq_sub(z,old))<1.e-10) break;
        } else if(n>100.) break;
    }
    r.ring/=denom;r.end=z;return r;
}
#undef ZP
#endif
