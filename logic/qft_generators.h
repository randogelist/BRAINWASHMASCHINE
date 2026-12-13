#ifndef QFT_GENERATORS_H
#define QFT_GENERATORS_H
/* zeta-fractal-generators-v1. The coordinate system contains no clock or raster state. */
#include "qft_archive.h"
#ifdef __HIP_DEVICE_COMPILE__
#define ZG_FN static __attribute__((device,always_inline)) inline
#else
#include <math.h>
#include <stddef.h>
#include <string.h>
#include "zg_parameters.h"
#include "zg_phase.h"
#include "zg_phase_extensions.h"
#include "zg_hankel.h"
#define ZG_FN static inline
#endif
enum { ZG_TREE, ZG_WREATH, ZG_GRADED, ZG_MOBIUS, ZG_HANKEL,
       ZG_SPIRAL, ZG_CONCENTRIC, ZG_PRIME, ZG_COMMUTATOR, ZG_BERNOULLI,
       ZG_CRYSTAL, ZG_EULER, ZG_RESONANCE, ZG_TYPES };
enum { ZG_DEPTH=16, ZG_SAMPLES=49152, ZG_LAYERS=6, ZG_GRID_DEPTH=9,
       ZG_REFINEMENT=1<<(ZG_DEPTH-ZG_GRID_DEPTH), ZG_PREFIXES=2u<<ZG_DEPTH };
#define ZG_PI 0x1.921fb54442d18p+1
#define ZG_RATIO 0.695
#define ZG_RADIUS 0.55
typedef struct {
    double defect[2*ZG_DEPTH],length[ZG_DEPTH],amplitude[ZG_DEPTH];
    ArchiveZ roots[6],turn[ZG_DEPTH],spectrum[ZG_DEPTH][ZG_DEPTH];
    ArchiveZ drift[ZG_DEPTH],layer[ZG_LAYERS],prime[ZG_DEPTH],resonance[ZG_DEPTH],signed_term[ZG_DEPTH];
    double euler[ZG_DEPTH],crystal;
    double ratio,radius;
    ArchiveZ wave[ZG_DEPTH];
    unsigned wave_shifted;
    ArchiveZ graded[ZG_PREFIXES];
    /* The following data never change after initialization. */
    ArchiveZ circle[ZG_SAMPLES];
    double six[ZG_SAMPLES],sine6[ZG_SAMPLES];
    ArchiveZ fine[ZG_REFINEMENT],fine6[ZG_REFINEMENT];
    double prefix_phase[ZG_PREFIXES],prime_turn[ZG_DEPTH],resonance_turn[ZG_DEPTH],eigenangle[ZG_DEPTH][ZG_DEPTH];
} ZgTable;
typedef struct {ArchiveZ a,b; unsigned level,sign;} ZgEdge;
#ifndef __HIP_DEVICE_COMPILE__
ZG_FN ArchiveZ zg_unit(double a) { return aq_z(cos(a),sin(a)); }
ZG_FN int zg_prepare(ZgTable *t) {
    t->radius=ZG_RADIUS; t->ratio=ZG_RATIO; t->wave_shifted=0;
    double *phase=t->prefix_phase;
    if (!zg_phase_prepare16(phase,t->defect)) return 0;
    for(unsigned r=0;r<6;r++) t->roots[r]=zg_unit(2.*ZG_PI*r/6.);
    double length=1.,product=1.;
    t->crystal=1.+t->defect[1];
    for(unsigned m=0;m<ZG_LAYERS;m++)
        t->layer[m]=aq_scale(zg_unit(2.*ZG_PI*m*t->defect[2]),pow(1./t->crystal,m));
    for(unsigned j=0;j<ZG_DEPTH;j++) {
        unsigned s=2*j+3;
        if(!zgx_turns(j+1,&t->prime_turn[j],&t->resonance_turn[j])) return 0;
        t->length[j]=length;
        t->amplitude[j]=ldexp(t->defect[j+1],(int)s)*length;
        t->turn[j]=zg_unit(ZG_PI/7.+(ZG_PI/5.)*t->defect[j+1]);
        t->drift[j]=zg_unit((ZG_PI/11.)*ldexp(t->defect[j+1],(int)s));
        t->prime[j]=zg_unit(ZG_PI/7.+(ZG_PI/5.)*sin(2.*ZG_PI*t->prime_turn[j]));
        t->resonance[j]=zg_unit(ZG_PI/7.+(ZG_PI/5.)*sin(2.*ZG_PI*t->resonance_turn[j]));
        t->signed_term[j]=aq_scale(zg_unit(2.*ZG_PI*t->defect[j+1]),length);
        product/=1.+t->defect[j+1];
        t->euler[j]=length*product;
        double *angles=t->eigenangle[j];
        if(!zg_hankel_angles(j+1,angles)) return 0;
        for(unsigned k=0;k<=j;k++) t->spectrum[j][k]=zg_unit(angles[k]);
        length*=ZG_RATIO;
    }
    for(unsigned node=2;node<ZG_PREFIXES;node++) {
        double f=phase[node];
        if(!(f>=0. && f<1.)) return 0;
        t->graded[node]=zg_unit(ZG_PI/7.+(ZG_PI/5.)*sin(2.*ZG_PI*f));
    }
    for(unsigned i=0;i<ZG_REFINEMENT;i++) {
        double a=2.*ZG_PI*i/(ZG_SAMPLES*ZG_REFINEMENT);
        t->fine[i]=zg_unit(a); t->fine6[i]=zg_unit(6.*a);
    }
    for(unsigned i=0;i<ZG_SAMPLES;i++) {
        unsigned m=ZG_SAMPLES/6;
        t->circle[i]=aq_mul(t->roots[i/m],zg_unit(2.*ZG_PI*(i%m)/ZG_SAMPLES));
        t->six[i]=cos(2.*ZG_PI*(i%m)/m);
        t->sine6[i]=sin(2.*ZG_PI*(i%m)/m);
    }
    return 1;
}
/* Start every edit from the certified neutral table. Only the leading
   geometry fields need to cross the bus when a control changes. */
ZG_FN int zg_tune_header(ZgTable *t,const ZgTable *base,unsigned kind,unsigned d,ZgParameters p) {
    unsigned id=QFT_BASE_ZG_TREE+kind;
    if(!base || !t || t==base || kind>=ZG_TYPES || d<1 || d>ZG_DEPTH || !zg_valid(id,p)) return 0;
    memcpy(t,base,offsetof(ZgTable,graded));
    if(zg_same(p,zg_defaults(id))) {
        if(kind==ZG_GRADED)memcpy(t->graded,base->graded,(2u<<d)*sizeof(ArchiveZ));
        return 1;
    }
    t->ratio=p.ratio;
    double length=1.,product=1.,shift=1.;
    if(kind==ZG_TREE || kind==ZG_WREATH || kind==ZG_SPIRAL || kind==ZG_PRIME ||
       kind==ZG_GRADED || kind==ZG_EULER || kind==ZG_RESONANCE || kind==ZG_HANKEL)
        t->radius=p.extent;
    if(kind==ZG_CRYSTAL) t->crystal=p.extent;
    if(kind==ZG_CONCENTRIC) {
        for(unsigned m=0;m<ZG_LAYERS;m++)
            t->layer[m]=aq_scale(zg_unit(2.*ZG_PI*m*base->defect[2]*p.shape),pow(p.extent,m));
    }
    if(kind==ZG_GRADED) {
        for(unsigned node=2;node<(2u<<d);node++) {
            double theta=ZG_PI/7.+(ZG_PI/5.)*p.shape*sin(2.*ZG_PI*base->prefix_phase[node]+p.phase);
            t->graded[node]=zg_unit(theta);
        }
    }
    if(kind==ZG_WREATH) t->wave_shifted=p.phase!=0.;
    for(unsigned j=0;j<d;j++) {
        const double delta=base->defect[j+1];
        const double standard=ZG_PI/7.+(ZG_PI/5.)*delta;
        double theta=standard+p.phase;
        t->length[j]=length;
        switch(kind) {
        case ZG_TREE: case ZG_CRYSTAL:
            theta=ZG_PI/7.+p.phase+(ZG_PI/5.)*delta*p.shape;
            break;
        case ZG_WREATH:
            t->amplitude[j]=ldexp(delta,2*j+3)*length*p.shape;
            t->wave[j]=zg_unit(j*p.phase);
            break;
        case ZG_MOBIUS:
            t->defect[j+1]=delta*p.shape;
            theta=standard*p.extent+p.phase;
            break;
        case ZG_HANKEL:
            t->spectrum[d-1][j]=zg_unit(base->eigenangle[d-1][j]*p.shape+p.phase);
            break;
        case ZG_SPIRAL:
            t->drift[j]=zg_unit((ZG_PI/11.)*ldexp(delta,2*j+3)*p.shape);
            break;
        case ZG_PRIME: case ZG_RESONANCE: {
            double turn=kind==ZG_PRIME?base->prime_turn[j]:base->resonance_turn[j];
            ArchiveZ step=zg_unit(ZG_PI/7.+(ZG_PI/5.)*p.shape*sin(2.*ZG_PI*turn+p.phase));
            if(kind==ZG_PRIME) t->prime[j]=step;
            else t->resonance[j]=step;
            break;
        }
        case ZG_COMMUTATOR:
            t->defect[j+1]=delta*(j?shift:p.extent);
            shift*=p.shape;
            break;
        case ZG_BERNOULLI:
            t->signed_term[j]=aq_scale(zg_unit(2.*ZG_PI*delta*p.shape+j*p.phase),j?length:p.extent);
            break;
        case ZG_EULER:
            product/=1.+delta;
            t->euler[j]=length*(p.shape==1.?product:pow(product,p.shape));
            break;
        default: break;
        }
        t->turn[j]=zg_unit(theta);
        length*=p.ratio;
    }
    return 1;
}
ZG_FN int zg_tune(ZgTable *t,const ZgTable *base,unsigned kind,unsigned d,ZgParameters p) {
    if(!zg_tune_header(t,base,kind,d,p)) return 0;
    size_t off=offsetof(ZgTable,circle);
    memcpy((unsigned char *)t+off,(const unsigned char *)base+off,sizeof *t-off);
    return 1;
}
#endif
ZG_FN unsigned zg_samples(unsigned d) {
    return d<=ZG_GRID_DEPTH?ZG_SAMPLES:ZG_SAMPLES<<(d-ZG_GRID_DEPTH);
}
ZG_FN unsigned zg_count(unsigned kind,unsigned depth,unsigned roots) {
    if(kind==ZG_WREATH) return zg_samples(depth);
    if(kind==ZG_BERNOULLI) return 1u<<depth;
    if(kind==ZG_COMMUTATOR) roots=1;
    return (kind==ZG_CONCENTRIC?ZG_LAYERS:1u)*roots*((2u<<depth)-2u);
}
ZG_FN ArchiveZ zg_rotate(ArchiveZ z,unsigned bit) {return aq_z(z.x,bit?z.y:-z.y);}
ZG_FN double zg_radial(const ZgTable *t,unsigned depth,unsigned i) {
    /* At least 32 segments per cycle of the highest harmonic. Factor the
       large grid into a coarse point and one of 128 exact angle offsets. */
    unsigned extra=depth>ZG_GRID_DEPTH?depth-ZG_GRID_DEPTH:0u;
    unsigned base=i>>extra;
    double r=t->radius,c=t->six[base],s=t->sine6[base];
    if(extra) {
        unsigned sub=(i&((1u<<extra)-1u))<<(ZG_DEPTH-ZG_GRID_DEPTH-extra);
        ArchiveZ start=aq_mul(aq_z(c,s),t->fine6[sub]);
        c=start.x; s=start.y;
    }
    for(unsigned j=0;j<depth;j++) {
        double wave=t->wave_shifted?c*t->wave[j].x-s*t->wave[j].y:c;
        r+=t->amplitude[j]*wave;
        double next=extra?c*c-s*s:2.*c*c-1.;
        s=2.*c*s;
        c=next;
    }
    return r;
}
ZG_FN ArchiveZ zg_wreath_position(const ZgTable *t,unsigned depth,unsigned i,double r) {
    unsigned extra=depth>ZG_GRID_DEPTH?depth-ZG_GRID_DEPTH:0u;
    ArchiveZ direction=t->circle[i>>extra];
    if(extra) {
        unsigned sub=(i&((1u<<extra)-1u))<<(ZG_DEPTH-ZG_GRID_DEPTH-extra);
        direction=aq_mul(direction,t->fine[sub]);
    }
    return aq_scale(direction,r);
}
ZG_FN ArchiveZ zg_wreath(const ZgTable *t,unsigned depth,unsigned i) {
    return zg_wreath_position(t,depth,i,zg_radial(t,depth,i));
}
/* Rightmost map first. |a| <= 1.25/8, so the denominator stays away from zero. */
ZG_FN ArchiveZ zg_mobius(const ZgTable *t,unsigned word,unsigned level) {
    ArchiveZ z=aq_z(0.,0.);
    for(unsigned j=level;j;j--,word>>=1) {
        double a=(word&1u?.5:-.5)*t->defect[j];
        double x=1.+a*z.x,y=a*z.y;
        double q=t->ratio/(x*x+y*y);
        ArchiveZ f=aq_z(((z.x+a)*x+z.y*y)*q,(z.y*x-(z.x+a)*y)*q);
        z=aq_mul(zg_rotate(t->turn[j-1],word&1u),f);
    }
    return z;
}
/* Affine prefix order is F_1 o ... o F_d, so evaluate from the leaf back. */
ZG_FN ArchiveZ zg_affine(const ZgTable *t,unsigned node,unsigned level) {
    ArchiveZ p=aq_z(0.,0.);
    for(unsigned j=level;j;j--,node>>=1) {
        p=aq_scale(aq_mul(zg_rotate(t->turn[j-1],node&1u),p),t->ratio);
        p.x+=(node&1u)?t->defect[j]:-t->defect[j];
    }
    return p;
}
ZG_FN ArchiveZ zg_crystal(const ZgTable *t,ArchiveZ p) {
    return aq_z(p.x/t->crystal,p.y*t->crystal);
}
ZG_FN ZgEdge zg_edge(const ZgTable *t,unsigned kind,unsigned depth,unsigned i) {
    ZgEdge e;
    if(kind==ZG_BERNOULLI) {
        /* One word, one mass. The repeated vertex denotes a point, never a segment. */
        ArchiveZ p=aq_z(0.,0.);
        for(unsigned j=0;j<depth;j++) {
            double sign=((i>>(depth-j-1))&1u)?1.:-1.;
            p=aq_add(p,aq_scale(t->signed_term[j],sign));
        }
        e.a=e.b=p; e.level=depth; e.sign=i>>(depth-1);
        return e;
    }
    if(kind==ZG_WREATH) {
        e.a=zg_wreath(t,depth,i);
        e.b=zg_wreath(t,depth,i+1==zg_samples(depth)?0:i+1);
        e.level=1;
        e.sign=(unsigned)(aq_norm(e.a)<aq_norm(e.b));
        return e;
    }
    unsigned per=(2u<<depth)-2u,node=i%per+2;
    e.level=31u-__builtin_clz(node);
    e.sign=node&1u;
    if(kind==ZG_COMMUTATOR) {
        e.a=zg_affine(t,node>>1,e.level-1);
        e.b=zg_affine(t,node,e.level);
        return e;
    }
    ArchiveZ dir=t->roots[(i/per)%6];
    if(kind==ZG_MOBIUS) {
        e.a=aq_mul(dir,zg_mobius(t,node>>1,e.level-1));
        e.b=aq_mul(dir,zg_mobius(t,node,e.level));
        return e;
    }
    e.a=e.b=aq_scale(dir,t->radius);
    for(unsigned j=0;j<e.level;j++) {
        unsigned prefix=node>>(e.level-j-1);
        ArchiveZ step=kind==ZG_GRADED?t->graded[prefix]:
                      kind==ZG_PRIME?t->prime[j]:
                      kind==ZG_RESONANCE?t->resonance[j]:
                      kind==ZG_HANKEL?t->spectrum[depth-1][j]:t->turn[j];
        dir=aq_mul(dir,zg_rotate(step,prefix&1u));
        if(kind==ZG_SPIRAL) dir=aq_mul(dir,t->drift[j]);
        e.a=e.b;
        e.b=aq_add(e.a,aq_scale(dir,kind==ZG_EULER?t->euler[j]:t->length[j]));
    }
    if(kind==ZG_CONCENTRIC) {
        ArchiveZ layer=t->layer[i/(6u*per)];
        e.a=aq_mul(layer,e.a);e.b=aq_mul(layer,e.b);
    } else if(kind==ZG_CRYSTAL) {
        e.a=zg_crystal(t,e.a);e.b=zg_crystal(t,e.b);
    }
    return e;
}
#undef ZG_FN
#endif
