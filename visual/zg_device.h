#include "qft_generators.h"
#include "zg_film.h"
extern "C" __attribute__((global))
void zg_clear(unsigned n,ZgFilm *p) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if(i<n) p[i]=(ZgFilm){0,0};
}
extern "C" __attribute__((global))
void zg_resolve_wreath(unsigned n,const ZgFine *p,ZgFilm *out) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if(i<n)out[i]=zg_resolve(p[i]);
}
/* Each root owns the same breadth-first prefix order. Split the first
   254 long segments over 16 lanes and keep one lane per short segment. */
static __attribute__((device,always_inline)) inline
unsigned zg_distribute(unsigned id,unsigned depth,unsigned *lane,unsigned *lanes) {
    unsigned per=(2u<<depth)-2u,work=per+254u*15u,local=id%work;
    *lane=local<254u*16u?local%16u:0u;
    *lanes=local<254u*16u?16u:1u;
    return (id/work)*per+(local<254u*16u?local/16u:local-254u*15u);
}
extern "C" __attribute__((global))
void zg_edges(unsigned w,unsigned h,const ZgTable *table,ZgCamera camera,unsigned lanes,ZgFilm *film) {
    unsigned id=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned lane=0,idx;
    if(!lanes)idx=zg_distribute(id,camera.depth,&lane,&lanes);
    else {idx=id/lanes;lane=id%lanes;}
    /* Spread neighboring atomic additions across tiles. Permute only whole
       blocks, preserving the tail and every original geometry index. */
    if(camera.depth>9 && idx<(camera.count&~65535u) && camera.kind==ZG_COMMUTATOR) {
        idx=(idx&~65535u)|((idx*1733u)&65535u);
    }
    if(idx<camera.count)
        zg_write_edge(table,&camera,film,w,h,idx,lane,lanes);
}
extern "C" __attribute__((global))
void zg_basis(const ZgTable *t,ZgCamera camera,unsigned n,ArchiveZ *basis) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if(i>=n)return;
    if(camera.kind==ZG_WREATH) {
        basis[i]=aq_z(zg_radial(t,camera.depth,i),0.);
    } else if(camera.kind==ZG_MOBIUS) {
        basis[i]=i<2?aq_z(0.,0.):zg_mobius(t,i,31u-__builtin_clz(i));
    } else {
        unsigned per=2u<<camera.depth;
        unsigned node=i%per;
        basis[i]=node<2?aq_scale(t->roots[i/per],t->radius):
            zg_edge(t,ZG_TREE,camera.depth,(i/per)*(per-2u)+node-2u).b;
    }
}
extern "C" __attribute__((global))
void zg_reuse(unsigned w,unsigned h,const ZgTable *t,ZgCamera camera,const ArchiveZ *basis,ZgFilm *film) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned lane=0,lanes=1;
    if(camera.kind==ZG_CONCENTRIC)i=zg_distribute(i,camera.depth,&lane,&lanes);
    if(i>=camera.count)return;
    ZgEdge e;
    if(camera.kind==ZG_WREATH) {
        unsigned m=camera.count/6u;
        i=(i&~(m-1u))|((i*1733u)&(m-1u));
        unsigned j=i+1==camera.count?0:i+1;
        e.a=zg_wreath_position(t,camera.depth,i,basis[i&(m-1u)].x);
        e.b=zg_wreath_position(t,camera.depth,j,basis[j&(m-1u)].x);
        e.sign=aq_norm(e.a)<aq_norm(e.b);
        e.level=1;
    } else {
        if(camera.kind==ZG_MOBIUS && i<(camera.count&~65535u))i=(i&~65535u)|((i*1733u)&65535u);
        unsigned stride=2u<<camera.depth,per=stride-2u;
        unsigned node=i%per+2u,root=i/per;
        unsigned offset=camera.kind==ZG_MOBIUS?0:(root%6)*stride;
        ArchiveZ transform=camera.kind==ZG_MOBIUS?t->roots[root]:t->layer[root/6];
        e.a=aq_mul(transform,basis[offset+(node>>1)]);
        e.b=aq_mul(transform,basis[offset+node]);
        e.sign=node&1u;
        e.level=31u-__builtin_clz(node);
    }
    zg_raster(e,&camera,film,w,h,lane,lanes);
}
extern "C" __attribute__((global))
void zg_shade(unsigned w,unsigned h,unsigned kind,unsigned view,float gain,float hc,float hs,
              float exp,const ZgFilm *film,unsigned *pixels) {
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if(x>=w || y>=h) return;
    ArchiveInk c=zg_color(film,x,y,w,h,kind,view,gain);
    pixels[y*w+x]=display_rgb((Ink){c.r,c.g,c.b},hc,hs,exp);
}
