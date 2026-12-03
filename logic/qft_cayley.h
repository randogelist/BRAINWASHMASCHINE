#ifndef QFT_CAYLEY_H
#define QFT_CAYLEY_H

#include "qft_field.h"

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_CAYLEY_INLINE static __attribute__((device)) inline
#define QFT_CAYLEY_FINITE(x) __builtin_isfinite(x)
#define QFT_CAYLEY_ABS(x) __builtin_fabs(x)
#define QFT_CAYLEY_FMA(a,b,c) __builtin_fma(a,b,c)
#else
#include <math.h>
#define QFT_CAYLEY_INLINE static inline
#define QFT_CAYLEY_FINITE(x) isfinite(x)
#define QFT_CAYLEY_ABS(x) fabs(x)
#define QFT_CAYLEY_FMA(a,b,c) fma(a,b,c)
#endif

QFT_CAYLEY_INLINE double qft_cayley_sub_error(double a,double b,double high) {
    double back=a-high;
    return (a-(high+back))+(back-b);
}

/* Preserve the sign within a few ulps of a fixed circle, including an
   adjacent representable seed whose rounded center subtraction lands on it. */
QFT_CAYLEY_INLINE double qft_cayley_wall(QftHalleyComplex p,QftHalleyComplex center,
                                        QftHalleyComplex offset,double d2,double radius,double r2) {
    double wall=d2-r2;
    if (QFT_CAYLEY_ABS(wall)>0x1p-49*r2) return wall;
    double xx=offset.re*offset.re,yy=offset.im*offset.im;
    double norm_error=xx>=yy?(xx-d2)+yy:(yy-d2)+xx;
    norm_error+=QFT_CAYLEY_FMA(offset.re,offset.re,-xx)+QFT_CAYLEY_FMA(offset.im,offset.im,-yy);
    norm_error+=2.*(offset.re*qft_cayley_sub_error(p.re,center.re,offset.re)+
                    offset.im*qft_cayley_sub_error(p.im,center.im,offset.im));
    return wall+(norm_error-QFT_CAYLEY_FMA(radius,radius,-r2));
}

/* A bounded line profile with half brightness at a distance of one width. */
QFT_CAYLEY_INLINE double qft_cayley_ink(double distance2,double width) {
    double q=distance2/(width*width);
    return 1./(1.+q*q);
}

QFT_CAYLEY_INLINE double qft_cayley_segment2(QftHalleyComplex p,QftHalleyComplex end) {
    double dot=p.re*end.re+p.im*end.im,length2=qft_h_norm(end);
    if (dot<=0.) return qft_h_norm(p);
    if (dot>=length2) return qft_h_norm(qft_h_sub(p,end));
    double cross=p.re*end.im-p.im*end.re;
    return (cross*cross)/length2;
}

QFT_CAYLEY_INLINE QftFieldSample qft_cayley_evaluate(const QftFieldMap *map,
                                                      double x,double y,int depth,double cosine,double sine) {
    const QftFieldSample invalid={-1,0,0,0,0.,0.};
    if (!map || !QFT_CAYLEY_FINITE(x) || !QFT_CAYLEY_FINITE(y) || depth<0 || depth>16 ||
        !(QFT_CAYLEY_ABS(cosine*cosine+sine*sine-1.)<=0x1p-49) ||
        !QFT_CAYLEY_FINITE(map->c.re) || !QFT_CAYLEY_FINITE(map->c.im) ||
        !(map->a>0. && map->a<2.125)) return invalid;
    const QftHalleyComplex center[3]={map->c,{-2.125,1.25},{2.125,1.25}};
    double r2=map->a*map->a;
    if (!(qft_h_norm(center[0])>r2) || !(qft_h_norm(qft_h_sub(center[0],center[1]))>4.*r2) ||
        !(qft_h_norm(qft_h_sub(center[0],center[2]))>4.*r2)) return invalid;
    QftHalleyComplex p=qft_h_mul((QftHalleyComplex){x,y},(QftHalleyComplex){cosine,-sine});
    QftFieldSample out={0,0,1,1,0.,0.};
    int last=-1,rank=0;
    double stretch=1.;
    for (;;) {
        /* Reflection in the center itself reaches the common exterior point
           at infinity. Handles overflowing affine coordinates after inversion. */
        if (!QFT_CAYLEY_FINITE(p.re) || !QFT_CAYLEY_FINITE(p.im)) return out;
        int next=-1;
        double closest_wall=0.,next_d2=0.;
        for (int j=0;j<3;j++) {
            QftHalleyComplex offset=qft_h_sub(p,center[j]);
            double d2=qft_h_norm(offset);
            double signed_wall=qft_cayley_wall(p,center[j],offset,d2,map->a,r2);
            double wall=QFT_CAYLEY_ABS(signed_wall);
            if (j==0 || wall<closest_wall) closest_wall=wall;
            if (j!=last && signed_wall<0.) {next=j;next_d2=d2;}
        }
        if (next<0 || out.steps==depth) {
            /* A circle's squared-radius residual divided by 2r agrees with
               Euclidean radial distance to first order at its fixed circle. */
            double wall=closest_wall/(2.*map->a),width=.028+.004*stretch;
            out.detail=qft_cayley_ink(wall*wall,width);
            if (next>=0) {out.resolved=0;return out;}
            out.strength=qft_cayley_ink(qft_h_norm(p),.105+.004*stretch);
            for (int j=0;j<3;j++) {
                if (out.steps==depth && j!=last) continue;
                double line=.80*qft_cayley_ink(qft_cayley_segment2(p,center[j]),width);
                if (line>out.strength) out.strength=line;
            }
            return out;
        }
        /* Rank within this word length. First letter has three choices and
           each subsequent letter has two choices in ascending index order. */
        rank=last<0?next:2*rank+(next>last?next-1:next);
        ++out.steps;
        out.label=3*(1<<(out.steps-1))-2+rank;
        if (next_d2==0. && p.re==center[next].re && p.im==center[next].im) return out;
        QftHalleyComplex offset=qft_h_sub(p,center[next]);
        double ratio=r2/next_d2;
        if (QFT_CAYLEY_FINITE(ratio)) p=qft_h_add(center[next],qft_h_scale(offset,ratio));
        else p=qft_h_add(center[next],qft_h_div((QftHalleyComplex){r2,0.},
                                               (QftHalleyComplex){offset.re,-offset.im}));
        stretch*=ratio;
        if (stretch>32.) stretch=32.;
        last=next;
    }
}

#undef QFT_CAYLEY_INLINE
#undef QFT_CAYLEY_FINITE
#undef QFT_CAYLEY_ABS
#undef QFT_CAYLEY_FMA
#endif
