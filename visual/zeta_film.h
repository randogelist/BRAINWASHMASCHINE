#ifndef QFT_ZETA_FILM_H
#define QFT_ZETA_FILM_H
#ifdef __HIP_DEVICE_COMPILE__
#define ZF static __attribute__((device,always_inline)) inline
#else
#define ZF static inline
#endif
typedef struct { unsigned left,right; } ZetaFilm;
ZF void zf_put(ZetaFilm *p,unsigned w,unsigned h,int x,int y,unsigned sign,float a) {
    if((unsigned)x>=w || (unsigned)y>=h || a<.5f)return;
    unsigned *cell=sign?&p[y*w+x].right:&p[y*w+x].left;
#ifdef __HIP_DEVICE_COMPILE__
    __atomic_fetch_add(cell,(unsigned)(a+.5f),__ATOMIC_RELAXED);
#else
    *cell+=(unsigned)(a+.5f);
#endif
}
ZF void zf_splat(ZetaFilm *p,unsigned w,unsigned h,double x,double y,unsigned sign,float weight) {
    int a=(int)__builtin_floor(x),b=(int)__builtin_floor(y);
    float u=(float)(x-a),v=(float)(y-b);
    zf_put(p,w,h,a,b,sign,(weight*(1.f-u))*(1.f-v));
    zf_put(p,w,h,a+1,b,sign,(weight*u)*(1.f-v));
    zf_put(p,w,h,a,b+1,sign,(weight*(1.f-u))*v);
    zf_put(p,w,h,a+1,b+1,sign,(weight*u)*v);
}
ZF void zf_stroke(const ZetaMap *m,ZetaFilm *p,unsigned w,unsigned h,unsigned view,
                  unsigned i,unsigned lane,unsigned stride) {
    ZetaEdge e=zp_edge(m,i,view);
    double a=.5*(w<h?w:h)/m->scale;
    double x=.5*(w-1.)+a*e.start.x,y=.5*(h-1.)-a*e.start.y;
    double dx=a*(e.end.x-e.start.x),dy=a*(e.start.y-e.end.y);
    double l=__builtin_fabs(dx)>__builtin_fabs(dy)?__builtin_fabs(dx):__builtin_fabs(dy);
    unsigned count=(unsigned)l+1u;
    double inv=1./count;
    float ink=m->kind==ZP_PACKET?720.f:(m->kind==ZP_TREE?4300.f:2300.f);
    if(m->kind!=ZP_PACKET && view==2) ink*=.07f;
    float energy=ink*(float)(__builtin_sqrt(dx*dx+dy*dy)*inv);
    for(unsigned j=lane;j<count;j+=stride) {
        double f=(j+.5)*inv;
        zf_splat(p,w,h,x+dx*f,y+dy*f,e.sign,energy);
    }
    if(!lane && m->kind!=ZP_PACKET) {
        float weight=4200.f/(1.f+.10f*e.level*e.level);
        if(view==2) weight*=9.f;
        zf_splat(p,w,h,x+dx,y+dy,e.sign,weight);
    }
}
ZF float zf_sum(ZetaFilm s) {return (float)s.left+(float)s.right;}
ZF ArchiveInk zf_color(const ZetaFilm *p,unsigned x,unsigned y,unsigned w,unsigned h,
                        unsigned kind,unsigned view,float gain) {
    unsigned i=y*w+x;
    float a=(float)p[i].left,b=(float)p[i].right;
    float sum=a+b,glow=0.f;
    if(x>=3 && y>=3 && x+3<w && y+3<h) {
        glow=.095f*(zf_sum(p[i-1])+zf_sum(p[i+1])+zf_sum(p[i-w])+zf_sum(p[i+w]));
        glow+=.014f*(zf_sum(p[i-3])+zf_sum(p[i+3])+zf_sum(p[i-3*w])+zf_sum(p[i+3*w]));
        glow+=.028f*(zf_sum(p[i-2*w-2])+zf_sum(p[i-2*w+2])+zf_sum(p[i+2*w-2])+zf_sum(p[i+2*w+2]));
    }
    float ratio=(b+4.f)/(sum+8.f);
    float k=gain*(kind==ZP_PACKET?.00064f:(kind==ZP_TREE?.0026f:.00135f));
    float core=k*sum,halo=k*glow;
    float light=core/(1.f+core),bloom=halo/(1.f+halo);
    ArchiveInk night={.012f,.026f,.066f},paper={.99f,.94f,.81f};
    ArchiveInk cold={.12f,.86f,1.f},warm={1.f,.43f,.12f},mist={.11f,.27f,.66f};
    if(kind==ZP_PACKET) {
        cold=(ArchiveInk){.17f,.91f,.86f};warm=(ArchiveInk){1.f,.19f,.43f};
        mist=(ArchiveInk){.21f,.09f,.48f};
    } else if(kind==ZP_TORUS) {
        cold=(ArchiveInk){.56f,.31f,1.f};warm=(ArchiveInk){.98f,.79f,.35f};
        mist=(ArchiveInk){.25f,.095f,.46f};
    }
    ArchiveInk tint=ai_mix(cold,warm,ratio);
    if(view==1) {
        tint=ai_mix((ArchiveInk){.015f,.18f,.22f},(ArchiveInk){.67f,.065f,.027f},ratio);
        return ai_mix(ai_mix(paper,tint,.48f*bloom),tint,light);
    }
    ArchiveInk v=ai_mix(ai_mix(night,mist,bloom),tint,light);
    return ai_mix(v,paper,core/(core+12.f));
}
ZF ArchiveInk zf_field(const ZetaMap *m,unsigned x,unsigned y,unsigned w,unsigned h,
                       unsigned view,float gain) {
    unsigned side=w<h?w:h;
    ArchiveZ p=aq_z(m->scale*((2.*x+1.-w)/side),m->scale*((h-1.-2.*y)/side));
    ArchiveReading r=zp_orbit(m,aq_mul(p,m->roots[0]));
    if(m->kind==ZP_NEWTON && view==0) {
        float x0=(float)r.end.x,y0=(float)r.end.y;
        float mag=1.f/__builtin_sqrtf(.0001f+x0*x0+y0*y0);
        float axis=.5f+.5f*x0*mag;
        float depth=(float)r.n;
        float f=depth/(depth+4.f);
        float d=(float)r.line*38.f/gain;
        float q=(float)r.ring*16.f/gain;
        ArchiveInk night={.019f,.031f,.09f},ivory={.99f,.94f,.79f};
        ArchiveInk c=ai_mix((ArchiveInk){.08f,.75f,.75f},(ArchiveInk){1.f,.31f,.135f},axis);
        c=ai_mix(c,(ArchiveInk){.49f,.31f,.91f},.84f*y0*y0*mag*mag);
        float band=(float)(r.n%3u);
        c=ai_mix(night,c,(.24f+.32f*band)*(.36f+f));
        c=ai_mix(c,ivory,.40f/(1.f+q*q));
        return ai_mix(c,ivory,.88f/(1.f+d*d));
    }
    return ai_color(r,m->kind==ZP_NEWTON?ARCH_GP:ARCH_ECHO,view,gain);
}
#undef ZF
#endif
