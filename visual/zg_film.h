#ifndef ZG_FILM_H
#define ZG_FILM_H
/* Pixel coordinates and palette are display choices. Geometry stays in world units. */
typedef struct {
    unsigned kind,depth,view,count;
    ArchiveZ origin,rotation;
    double radius;
    float ink;
} ZgCamera;
#ifdef __HIP_DEVICE_COMPILE__
#define ZGV static __attribute__((device,always_inline)) inline
#else
#define ZGV static inline
ZGV ZgCamera zg_camera(const ZgTable *t,unsigned kind,unsigned d,unsigned view,
                      double angle,double span,double weight,double u,double v) {
    ZgCamera f={0};
    f.kind=kind; f.depth=d; f.view=view;
    unsigned roots=(kind==ZG_MOBIUS && view==1)?1u:6u;
    f.count=zg_count(kind,d,roots);
    f.rotation=zg_unit(angle+.42*u);
    double r=kind==ZG_MOBIUS?.093:kind==ZG_WREATH?5.08:4.;
    if(kind==ZG_COMMUTATOR) r=.262;
    if(kind==ZG_BERNOULLI) r=2.65;
    if(kind==ZG_CRYSTAL) r=4.57;
    if(kind==ZG_EULER) r=3.38;
    /* Additional geometry can extend beyond the depth-nine frame. Use a
       fixed margin by depth, never a camera that tracks the clock. */
    if(view!=2 && d>ZG_GRID_DEPTH)r*=1.+.015*(d-ZG_GRID_DEPTH);
    if(view==2) {
        if(kind==ZG_COMMUTATOR) {
            f.origin=aq_z(t->defect[1],0.); r=.036;
        } else if(kind==ZG_BERNOULLI) {
            f.origin=t->signed_term[0]; r=1.04;
        } else if(kind==ZG_MOBIUS) {
            f.origin=zg_edge(t,kind,d,1).b; r=.013;
        } else if(kind==ZG_HANKEL) {
            f.origin=zg_edge(t,kind,d,1).b; r=.155;
        } else if(kind==ZG_WREATH) {
            f.origin=aq_z(.81,.22); r=1.48;
        } else {
            unsigned k=d>2?12u:d>1?5u:1u;
            f.origin=zg_edge(t,kind,d,k).b; r=1.2;
        }
    }
    f.radius=r*(.45+.55*span)*(1.+.145*v);
    f.ink=(float)(.28+.72*weight);
    /* Match visual density as the number of signed words doubles.
       Keep the sample positions and geometric depth unchanged. */
    if(d>ZG_GRID_DEPTH && (kind==ZG_WREATH || kind==ZG_BERNOULLI)) {
        const float k[]={1.f,.72f,.52f,.37f,.27f,.19f,.14f,.10f};
        float scale=k[d-ZG_GRID_DEPTH];
        if(kind==ZG_WREATH) {
            /* Short, rapidly decaying waves need less attenuation. Anchor
               the display gain to the centre so it never pulses with time. */
            double a=(.72-t->ratio)/.12;
            if(a>0.)scale+=(1.f-scale)*.24f*(float)(a>1.?1.:a);
        }
        f.ink*=scale;
    }
    return f;
}
#endif
#ifndef ZG_CAMERA_ONLY
/* Integer accumulation is exact. A projected line contributes at most
   five samples per pixel. Deep-level ink bounds make even coincident
   primitives safe in 32 bits. See the 64-bit audit in test_zg_depth.c. */
/* Deep wreaths have millions of subpixel strokes. Accumulate twelve
   additional fractional bits before rounding each completed pixel.
   At depth 16 even 5 samples from every segment in a single cell yield
   at most 5 * 6291456 * (445 * .316 * .858 + 1) < 2^32 after rounding. */
typedef struct { unsigned long long left,right; } ZgFine;
ZGV void zg_put(ZgFine *p,unsigned w,unsigned h,int x,int y,unsigned sign,float a) {
    if((unsigned)x>=w || (unsigned)y>=h || a<.5f)return;
    unsigned long long *cell=sign?&p[y*w+x].right:&p[y*w+x].left;
#ifdef __HIP_DEVICE_COMPILE__
    __atomic_fetch_add(cell,(unsigned long long)(a+.5f),__ATOMIC_RELAXED);
#else
    *cell+=(unsigned long long)(a+.5f);
#endif
}
ZGV void zg_fine_splat(ZgFine *p,unsigned w,unsigned h,double x,double y,unsigned sign,float weight) {
    int a=(int)__builtin_floor(x),b=(int)__builtin_floor(y);
    float u=(float)(x-a),v=(float)(y-b);
    zg_put(p,w,h,a,b,sign,(weight*(1.f-u))*(1.f-v));
    zg_put(p,w,h,a+1,b,sign,(weight*u)*(1.f-v));
    zg_put(p,w,h,a,b+1,sign,(weight*(1.f-u))*v);
    zg_put(p,w,h,a+1,b+1,sign,(weight*u)*v);
}
#ifdef ZG_AUDIT_WIDE
typedef ZgFine ZgFilm;
#define zg_splat zg_fine_splat
ZGV float zg_sum(ZgFilm s) {return (float)s.left+(float)s.right;}
#else
typedef ZetaFilm ZgFilm;
#define zg_splat zf_splat
#define zg_sum zf_sum
#endif
ZGV ZgFilm zg_resolve(ZgFine s) {
    #ifdef ZG_AUDIT_WIDE
    return (ZgFilm){(s.left+2048u)>>12,(s.right+2048u)>>12};
#else
    return (ZgFilm){(unsigned)((s.left+2048u)>>12),(unsigned)((s.right+2048u)>>12)};
#endif
}
ZGV ArchiveZ zg_screen(ArchiveZ p,const ZgCamera *f) {
    return aq_mul(aq_sub(p,f->origin),f->rotation);
}
ZGV void zg_raster(ZgEdge e,const ZgCamera *f,ZgFilm *film,
                   unsigned w,unsigned h,unsigned lane,unsigned stride) {
    ArchiveZ a=zg_screen(e.a,f),b=zg_screen(e.b,f);
    double k=.5*(w<h?w:h)/f->radius;
    double x=.5*(w-1.)+k*a.x,y=.5*(h-1.)-k*a.y;
    if(f->kind==ZG_BERNOULLI) {
        if(!lane) {
            /* Equal-mass points, including multiplicity. Separable binomial footprint.
               Integer coefficients total 256 for each complete 5x5 stencil. */
            const unsigned h5[5]={1,4,6,4,1};
            for(unsigned j=0;j<5;j++) for(unsigned i=0;i<5;i++)
                zg_splat(film,w,h,x+i-2.,y+j-2.,e.sign,f->ink*132.f*(float)(h5[i]*h5[j]));
        }
        return;
    }
    double dx=k*(b.x-a.x),dy=k*(a.y-b.y);
    if((x< -2. && x+dx< -2.) || (x>w+1. && x+dx>w+1.) ||
       (y< -2. && y+dy< -2.) || (y>h+1. && y+dy>h+1.)) return;
    double l=__builtin_fabs(dx)>__builtin_fabs(dy)?__builtin_fabs(dx):__builtin_fabs(dy);
    unsigned count=(unsigned)(l*1.65)+1u;
    double inv=1./count;
    float power=f->kind==ZG_WREATH?445.f:f->kind==ZG_HANKEL?1370.f:1120.f;
    if(f->kind==ZG_CONCENTRIC) power=470.f;
    if(f->kind==ZG_COMMUTATOR) power=1550.f;
    float strength=power*f->ink;
    if(f->kind==ZG_HANKEL) strength/=(float)(1u<<((e.level-1u)*3u/4u));
    else if(e.level>ZG_GRID_DEPTH) {
        const float ink[]={1.f,.56f,.31f,.175f,.098f,.055f,.031f,.0175f};
        strength*=ink[e.level-ZG_GRID_DEPTH];
    }
    float energy=strength*(float)(__builtin_sqrt(dx*dx+dy*dy)*inv);
    for(unsigned j=lane;j<count;j+=stride) {
        double s=(j+.5)*inv;
        if(f->kind==ZG_WREATH && f->depth>ZG_GRID_DEPTH)
            zg_fine_splat((ZgFine *)film,w,h,x+s*dx,y+s*dy,e.sign,energy*4096.f);
        else zg_splat(film,w,h,x+s*dx,y+s*dy,e.sign,energy);
    }
    if(!lane && f->kind!=ZG_WREATH) {
        float dots=(e.level==f->depth?1.4f:e.level<=3?4.f:1.f);
        if((f->kind==ZG_MOBIUS || f->kind==ZG_COMMUTATOR) && e.level>4) dots*=.04f;
        zg_splat(film,w,h,x+dx,y+dy,e.sign,strength*dots);
        if(e.level==1) zg_splat(film,w,h,x,y,e.sign,2.4f*strength);
    }
}
ZGV void zg_write_edge(const ZgTable *t,const ZgCamera *f,ZgFilm *film,
                       unsigned w,unsigned h,unsigned idx,unsigned lane,unsigned stride) {
    zg_raster(zg_edge(t,f->kind,f->depth,idx),f,film,w,h,lane,stride);
}
ZGV float zg_cross(const ZgFilm *p,unsigned w,unsigned i,unsigned k) {
    return zg_sum(p[i-k])+zg_sum(p[i+k])+zg_sum(p[i-k*w])+zg_sum(p[i+k*w]);
}
ZGV float zg_diag(const ZgFilm *p,unsigned w,unsigned i,unsigned k) {
    return zg_sum(p[i-k*w-k])+zg_sum(p[i+k*w-k])+zg_sum(p[i-k*w+k])+zg_sum(p[i+k*w+k]);
}
ZGV ArchiveInk zg_color(const ZgFilm *p,unsigned x,unsigned y,unsigned w,unsigned h,
                        unsigned kind,unsigned view,float gain) {
    unsigned i=y*w+x;
    float a=(float)p[i].left,b=(float)p[i].right;
    float sum=a+b,nearby=0.f,bloom=0.f;
    if(x>=6 && y>=6 && x+6<w && y+6<h) {
        nearby=.115f*zg_cross(p,w,i,1)+.055f*zg_diag(p,w,i,1);
        bloom=.036f*zg_cross(p,w,i,2)+.021f*zg_diag(p,w,i,2)+
              .009f*(zg_cross(p,w,i,4)+zg_diag(p,w,i,3))+
              .004f*(zg_cross(p,w,i,6)+zg_diag(p,w,i,5));
    }
    float u=((float)x+.5f-.5f*w)/(float)(w<h?w:h);
    float v=((float)y+.5f-.5f*h)/(float)(w<h?w:h);
    float tone=1.f/(1.f+8.f*(u*u+v*v));
    float mix=(b+48.f)/(sum+96.f);
    float k=(kind==ZG_WREATH?.0013f:.0025f)*gain;
    float linear=k*(sum+nearby),halo=k*(.50f*nearby+bloom);
    float light=linear/(1.f+linear),fog=halo/(1.f+halo);
    const ArchiveInk mist[]={{.03f,.32f,.62f},{.55f,.08f,.52f},{.26f,.13f,.74f},{.04f,.47f,.44f},{.68f,.18f,.12f},
        {.11f,.24f,.68f},{.48f,.17f,.12f},{.53f,.12f,.45f},{.05f,.39f,.64f},
        {.19f,.17f,.62f},{.16f,.32f,.54f},{.05f,.41f,.26f},{.14f,.22f,.66f}};
    const ArchiveInk edge[]={{.08f,.96f,.86f},{.98f,.17f,.43f},{.49f,.31f,1.f},{.16f,1.f,.63f},{1.f,.28f,.19f},
        {.17f,.89f,1.f},{1.f,.40f,.13f},{.99f,.27f,.64f},{.05f,.82f,1.f},
        {.19f,.91f,1.f},{.22f,.77f,.98f},{.34f,.98f,.54f},{.42f,.31f,.99f}};
    const ArchiveInk core[]={{1.f,.56f,.17f},{1.f,.86f,.36f},{.15f,.95f,1.f},{1.f,.78f,.26f},{1.f,.84f,.39f},
        {.92f,.65f,1.f},{1.f,.91f,.42f},{.99f,.84f,.46f},{.23f,1.f,.71f},
        {1.f,.39f,.59f},{.74f,.99f,1.f},{1.f,.78f,.21f},{1.f,.74f,.24f}};
    if(view==1) {
        ArchiveInk bg=ai_mix((ArchiveInk){.93f,.89f,.78f},(ArchiveInk){1.f,.985f,.905f},tone);
        ArchiveInk ink=ai_mix((ArchiveInk){.018f,.10f,.18f},(ArchiveInk){.64f,.092f,.035f},mix);
        return ai_mix(ai_mix(bg,ink,.44f*fog),ink,light);
    }
    ArchiveInk bg=ai_mix((ArchiveInk){.009f,.019f,.062f},mist[kind],.10f*tone);
    ArchiveInk tint=ai_mix(edge[kind],core[kind],.07f+.86f*mix);
    ArchiveInk lit=ai_mix(ai_mix(bg,mist[kind],.74f*fog),tint,light);
    return ai_mix(lit,(ArchiveInk){1.f,.988f,.87f},linear/(linear+12.f));
}
#endif
#undef ZGV
#endif
