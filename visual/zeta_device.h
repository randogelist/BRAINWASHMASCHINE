#include "qft_zeta.h"
#include "zeta_film.h"
extern "C" __attribute__((global))
void qft_zeta_clear(unsigned n,ZetaFilm *p) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if(i<n) p[i]=(ZetaFilm){0,0};
}
extern "C" __attribute__((global))
void qft_zeta_strokes(unsigned w,unsigned h,ZetaMap m,unsigned view,unsigned lanes,ZetaFilm *p) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned idx=i/lanes;
    if(idx<m.count) zf_stroke(&m,p,w,h,view,idx,i%lanes,lanes);
}
static __attribute__((device,always_inline)) inline
void zeta_pixel(unsigned w,unsigned h,ZetaMap m,float gain,float hc,float hs,float exp,
                unsigned view,ZetaFilm *film,unsigned *pixels) {
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if(x>=w || y>=h)return;
    ArchiveInk c=m.kind<ZP_NEWTON?zf_color(film,x,y,w,h,m.kind,view,gain):zf_field(&m,x,y,w,h,view,gain);
    pixels[y*w+x]=display_rgb((Ink){c.r,c.g,c.b},hc,hs,exp);
}
#define ZP_KERNEL(K) \
extern "C" __attribute__((global)) \
void qft_zeta_##K(unsigned w,unsigned h,ZetaMap m,float gain,float hc,float hs,float exp, \
                   unsigned view,ZetaFilm *film,unsigned *pixels) { \
    m.kind=K;zeta_pixel(w,h,m,gain,hc,hs,exp,view,film,pixels); \
}
ZP_KERNEL(0)
ZP_KERNEL(1)
ZP_KERNEL(2)
ZP_KERNEL(3)
ZP_KERNEL(4)
#undef ZP_KERNEL
