// aq_div only calls this with finite normal squared norms above 1e-40.
static __attribute__((device)) inline double archive_reciprocal(double d) {
    double x=__builtin_amdgcn_rcp(d);
    x=__builtin_fma(x,__builtin_fma(-d,x,1.),x);
    return __builtin_fma(x,__builtin_fma(-d,x,1.),x);
}
#define AQ_RECIPROCAL archive_reciprocal
#include "qft_archive.h"
#undef AQ_RECIPROCAL
#include "archive_ink.h"
static __attribute__((device,always_inline)) inline
void archive_pixel(unsigned w,unsigned h,unsigned depth,double co,double si,ArchiveMap m,
                        float gain,float hc,float hs,float exposure,unsigned view,unsigned *pixels) {
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=h) return;
    int pair=m.kind==ARCH_GOLPHI && depth;
    if (pair && (y>h-1-y || (y==h-1-y && x>w-1-x))) return;
    unsigned side=w<h?w:h;
    double u=m.scale*((2.*x+1.-w)/side),v=m.scale*((h-1.-2.*y)/side);
    ArchiveZ p=aq_z(m.ox+co*u-si*v,m.oy+si*u+co*v);
    ArchiveReading r=aq_measure(&m,p,depth,view);
    ArchiveInk c=ai_color(r,m.kind,view,gain);
    unsigned rgb=display_rgb((Ink){c.r,c.g,c.b},hc,hs,exposure);
    pixels[y*w+x]=rgb;
    if (pair) pixels[w*h-1-y*w-x]=rgb;
}
#define AQ_KERNEL(K) \
extern "C" __attribute__((global)) \
void qft_render_archive_##K(unsigned w,unsigned h,unsigned d,double co,double si,ArchiveMap m, \
                          float gain,float hc,float hs,float exp,unsigned view,unsigned *pixels) { \
    m.kind=K; archive_pixel(w,h,d,co,si,m,gain,hc,hs,exp,view,pixels); \
}
AQ_KERNEL(0)
AQ_KERNEL(1)
AQ_KERNEL(2)
AQ_KERNEL(3)
AQ_KERNEL(4)
#undef AQ_KERNEL
