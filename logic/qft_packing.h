#ifndef QFT_PACKING_H
#define QFT_PACKING_H

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_P_INLINE static __attribute__((device,always_inline)) inline
#define QFT_P_FLOOR(x) __builtin_floor(x)
#define QFT_P_ABS(x) __builtin_fabs(x)
#else
#include <math.h>
#define QFT_P_INLINE static inline
#define QFT_P_FLOOR(x) floor(x)
#define QFT_P_ABS(x) fabs(x)
#endif

enum { QFT_PACKING_DISKS,QFT_PACKING_GENERATION,QFT_PACKING_WORD };
enum { QFT_PACKING_OUTSIDE,QFT_PACKING_GAP,QFT_PACKING_CIRCLE,QFT_PACKING_LINE };
typedef struct { double offset,pole,cosine,sine; } QftPackingMap;
typedef struct { unsigned kind,steps,word; double margin; } QftPackingSample;

#ifndef __HIP_DEVICE_COMPILE__
static inline QftPackingMap qft_packing_map(double linear,double quadratic,double c,double s,double tr,double ti) {
    return (QftPackingMap){.offset=.3125+1.125*(linear-1.)+.8125*tr,
                           .pole=.8125+.5625*quadratic+.4375*ti,.cosine=c,.sine=s};
}
#endif

/* Horizontal translation by 2 preserves the strip packing. Store a small
   residue for the reflection-word color, including for large finite cells. */
QFT_P_INLINE unsigned qft_packing_residue(double cell) {
    return (unsigned)(cell-8.*QFT_P_FLOOR(cell*.125));
}

QFT_P_INLINE QftPackingSample qft_packing_evaluate(const QftPackingMap *map,double sx,double sy,unsigned depth) {
    QftPackingSample out={QFT_PACKING_OUTSIDE,0,0,0.};
    const double scale=.359375;
    double u=scale*(map->cosine*sx-map->sine*sy);
    double v=scale*(map->sine*sx+map->cosine*sy);
    if (u*u+v*v>=1.) return out;

    /* z=a+i(1+t)-2it/(1+u+iv) sends the screen disk to Im z<1.
       The bounding circle stays fixed. Image radii of the odd unit disks
       are 2t/((2k+1-a)^2+(1+t)^2-1), so the loop changes their ratios. */
    double re=1.+u,den=re*re+v*v;
    double factor=2.*map->pole/den;
    double x=map->offset-factor*v,y=1.+map->pole-factor*re;
    double inverse_derivative=den/(2.*map->pole);
    out.kind=QFT_PACKING_GAP;
    unsigned limit=depth<16?depth:16;
    for (unsigned j=0;;++j) {
        double ay=QFT_P_ABS(y);
        if (ay>=1.) {
            out.kind=QFT_PACKING_LINE;
            out.word=5u*out.word+(y>0.?3u:7u);
            out.margin=(ay-1.)*inverse_derivative;
            return out;
        }
        double cell=QFT_P_FLOOR(.5*x+.5);
        double folded=x-2.*cell;
        double dx=QFT_P_ABS(folded)-1.;
        double r2=dx*dx+y*y;
        if (r2<=1.) {
            out.kind=QFT_PACKING_CIRCLE;
            out.word=5u*out.word+qft_packing_residue(cell-(folded<0.?1.:0.));
            out.margin=.5*(1.-r2)*inverse_derivative;
            return out;
        }
        if (j==limit) return out;
        /* The gap is inside the dual unit circle centered at (2*cell,sign(y)).
           Its inversion fixes the bounding line and both tangent seed circles,
           and takes the opposite line to the inscribed circle of radius 1/4. */
        double side=y<0.?-1.:1.,dy=y-side;
        double d2=folded*folded+dy*dy;
        x=folded/d2;
        y=side+dy/d2;
        inverse_derivative*=d2;
        out.word=5u*out.word+2u*qft_packing_residue(cell)+(side<0.?1u:0u);
        out.steps=j+1;
    }
}

#undef QFT_P_FLOOR
#undef QFT_P_ABS
#undef QFT_P_INLINE
#endif
