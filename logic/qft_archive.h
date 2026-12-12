#ifndef QFT_ARCHIVE_H
#define QFT_ARCHIVE_H
#ifdef __HIP_DEVICE_COMPILE__
#define AQ static __attribute__((device,always_inline)) inline
#else
#define AQ static inline
#endif
typedef struct { double x,y; } ArchiveZ;
typedef struct { ArchiveZ a,b,c; double scale,ox,oy; unsigned kind; } ArchiveMap;
typedef struct {
    ArchiveZ end,near_z;
    double line,ring,r2;
    unsigned n,hit,band;
} ArchiveReading;
enum { ARCH_ECHO,ARCH_GOLPHI,ARCH_GP,ARCH_POTTS,ARCH_CAYLEY };
AQ ArchiveZ aq_z(double x,double y) { return (ArchiveZ){x,y}; }
AQ ArchiveZ aq_add(ArchiveZ a,ArchiveZ b) { return aq_z(a.x+b.x,a.y+b.y); }
AQ ArchiveZ aq_sub(ArchiveZ a,ArchiveZ b) { return aq_z(a.x-b.x,a.y-b.y); }
AQ ArchiveZ aq_scale(ArchiveZ a,double s) { return aq_z(a.x*s,a.y*s); }
AQ ArchiveZ aq_mul(ArchiveZ a,ArchiveZ b) {
    return aq_z(__builtin_fma(a.x,b.x,-a.y*b.y),__builtin_fma(a.x,b.y,a.y*b.x));
}
AQ ArchiveZ aq_madd(ArchiveZ a,ArchiveZ b,ArchiveZ c) {
    return aq_z(__builtin_fma(a.x,b.x,__builtin_fma(-a.y,b.y,c.x)),
                __builtin_fma(a.x,b.y,__builtin_fma(a.y,b.x,c.y)));
}
AQ ArchiveZ aq_sq(ArchiveZ a) { return aq_z((a.x-a.y)*(a.x+a.y),2.*a.x*a.y); }
AQ double aq_norm(ArchiveZ a) { return __builtin_fma(a.x,a.x,a.y*a.y); }
AQ ArchiveZ aq_div(ArchiveZ a,ArchiveZ b) {
    double r=aq_norm(b);
    if (r<1.e-40) return aq_z(1.e12,0.);
    double inv;
#ifdef AQ_RECIPROCAL
    inv=AQ_RECIPROCAL(r);
#else
    inv=1./r;
#endif
    return aq_scale(aq_mul(a,aq_z(b.x,-b.y)),inv);
}
/* Time inputs are the two coordinates of the transport circle. */
AQ ArchiveMap aq_map(unsigned k,double zoom,double gain,double u,double v) {
    ArchiveMap m={aq_z(0,0),aq_z(0,0),aq_z(0,0),1.,0.,0.,k};
    switch(k) {
    case ARCH_ECHO:
        m.scale=1.54;
        m.a=aq_z(-.729+.26*u,.195+.32*v);
        m.b=aq_z(.06+.13*v,.23*gain+.09*u);
        m.c=aq_z(.10*(gain-1.)+.04*u,.07*v);
        break;
    case ARCH_GOLPHI:
        m.scale=1.54;
        m.a=aq_z(-.21+.21*u,-.156+.19*v);
        m.b=aq_z(.057+.079*gain+.035*v,.068*u);
        break;
    case ARCH_GP:
        m.scale=1.72;
        /* Divide the polynomial and its derivative by the same nonzero
           leading coefficient once. The stored pair is (a/b,1/b). */
        m.b=aq_div(aq_z(1.,0.),aq_z(-.95+.56*v,.37+.86*u));
        m.a=aq_mul(aq_z(.58+.7*u,-.08+.8*v),m.b);
        m.c=aq_z(.76+.33*gain+.09*u,.09*v);
        break;
    case ARCH_POTTS:
        m.scale=3.35; m.ox=-.72;
        m.a=aq_z(1.45+1.55*gain+2.35*u,2.1*v);
        break;
    default:
        m.scale=1.62;
        m.a=aq_z(.45+.20*u,.15*v);
        m.b=aq_z(.026+.062*gain+.038*v,-.024+.067*u);
        m.c=aq_z(-.61+.28*u,.23+.24*v);
    }
    m.scale*=.26+.74*zoom;
    return m;
}
/* Center and rescale the first four terms of Phi(s,1) by s=3z-4.
   Phi_4(3z-4,1)=(16/9)(z^2+1/3)/((z^2-1)(z^2-1/9)). */
AQ ArchiveZ aq_phi(ArchiveZ z) {
    ArchiveZ t=aq_sq(z);
    return aq_div(aq_scale(aq_add(t,aq_z(1./3.,0)),16./9.),
                  aq_mul(aq_sub(t,aq_z(1,0)),aq_sub(t,aq_z(1./9.,0))));
}
AQ ArchiveZ aq_step(const ArchiveMap *m,ArchiveZ z,ArchiveZ seed,ArchiveZ *memory) {
    ArchiveZ t=aq_sq(z),one=aq_z(1.,0.);
    switch(m->kind) {
    case ARCH_ECHO: {
        ArchiveZ d=aq_sub(z,seed),old=*memory;
        *memory=aq_scale(aq_add(old,d),.5);
        return aq_add(aq_add(t,m->a),aq_mul(old,aq_add(m->b,aq_mul(m->c,d))));
    }
    case ARCH_GOLPHI:
        return aq_add(m->a,aq_mul(m->b,aq_phi(z)));
    case ARCH_GP: {
        double xx=z.x*z.x,yy=z.y*z.y;
        ArchiveZ z3=aq_z(z.x*__builtin_fma(-3.,yy,xx),z.y*__builtin_fma(3.,xx,-yy));
        ArchiveZ q=aq_sub(one,z);
        ArchiveZ p=aq_madd(z,aq_add(m->a,z3),m->b);
        ArchiveZ dp=aq_z(__builtin_fma(4.,z3.x,m->a.x),__builtin_fma(4.,z3.y,m->a.y));
        ArchiveZ den=aq_madd(q,dp,aq_scale(p,-1.));
        return aq_madd(aq_scale(m->c,-1.),aq_div(aq_mul(q,p),den),z);
    }
    case ARCH_POTTS: {
        ArchiveZ s=aq_div(t,aq_z(__builtin_fma(2.,z.x,m->a.x),__builtin_fma(2.,z.y,m->a.y)));
        return aq_mul(s,aq_add(s,aq_z(2.,0.)));
    }
    default: {
        ArchiveZ f=aq_div(aq_mul(m->a,z),aq_sq(aq_add(m->a,z)));
        return aq_add(aq_add(t,m->c),aq_mul(aq_scale(m->b,4.),f));
    }
    }
}
AQ ArchiveReading aq_measure(const ArchiveMap *m,ArchiveZ z,unsigned depth,unsigned view) {
    ArchiveZ seed=z,mem=aq_z(0,0);
    ArchiveReading r={z,z,1.,1.,aq_norm(z),0,0,0};
    double ring_den=1.;
    for (unsigned j=0;j<depth;j++) {
        ArchiveZ old=z;
        z=aq_step(m,z,seed,&mem);
        double n=aq_norm(z);
        double line=__builtin_fabs(__builtin_fma(.18,z.x,z.y)-.08);
        double ring=__builtin_fabs(n-.64);
        if (view!=1 && line<r.line) { r.line=line; r.hit=j; r.near_z=z; }
        if ((view==2 || (view==0 && m->kind!=ARCH_GP)) && ring*ring_den<r.ring*(n+.64)) {
            r.ring=ring; ring_den=n+.64; r.band=j;
        }
        r.n=j+1; r.r2=n;
        if (m->kind==ARCH_GP) {
            if (n>1.e16 || aq_norm(aq_sub(z,old))<1.e-9) break;
        } else if (m->kind!=ARCH_GOLPHI && n>100.) break;
        else if (m->kind==ARCH_GOLPHI && n>1.e16) z=m->a;
    }
    r.ring/=ring_den;
    r.end=z;
    return r;
}
AQ ArchiveReading aq_orbit(const ArchiveMap *m,ArchiveZ z,unsigned depth) {
    return aq_measure(m,z,depth,2);
}
#undef AQ
#endif
