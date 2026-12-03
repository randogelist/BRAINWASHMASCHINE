#ifndef QFT_CARRY_H
#define QFT_CARRY_H

#include "qft_field.h"

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_C_INLINE static __attribute__((device,always_inline)) inline
#define QFT_C_ABS(x) __builtin_fabs(x)
#define QFT_C_TRUNC(x) __builtin_trunc(x)
#define QFT_C_FINITE(x) __builtin_isfinite(x)
#else
#define QFT_C_INLINE static inline
#define QFT_C_ABS(x) fabs(x)
#define QFT_C_TRUNC(x) trunc(x)
#define QFT_C_FINITE(x) isfinite(x)
#endif

enum { QFT_C_LACE, QFT_C_CHAINS, QFT_C_SCALES, QFT_C_ALL };
typedef struct { unsigned x,y,depth; int valid; } QftCarryCell;
typedef struct { unsigned count,longest,top,transitions; } QftCarries;

/* floor(2^d*t) modulo 2^d, also for negative and large finite coordinates.
   Reducing the magnitude first avoids overflow; negating the integer ceiling
   handles even a negative subnormal immediately to the left of the seam. */
QFT_C_INLINE unsigned qft_carry_coordinate(double t,unsigned size) {
    double mag=QFT_C_ABS(t);
    double scaled=(mag-QFT_C_TRUNC(mag))*(double)size;
    unsigned whole=(unsigned)scaled;
    return t<0. ? (0u-whole-(scaled>(double)whole))&(size-1u) : whole;
}

QFT_C_INLINE QftCarryCell qft_carry_cell(const QftFieldMap *map,double x,double y,
                                        unsigned depth,double c,double s) {
    QftCarryCell cell={0};
    if (!map || depth>16 || !(map->a>0.) || !(QFT_C_ABS(c*c+s*s-1.)<=0x1p-49)) return cell;
    double across=1.75*(x*c+y*s),down=y*c-x*s;
    double u=map->c.re+map->a*(down+across),v=map->c.im+map->a*(down-across);
    if (!QFT_C_FINITE(u) || !QFT_C_FINITE(v)) return cell;
    unsigned size=1u<<depth;
    cell.x=qft_carry_coordinate(u,size);
    cell.y=qft_carry_coordinate(v,size);
    cell.depth=depth;cell.valid=1;
    return cell;
}

/* Full-adder reference. Count every emitted carry, including the final one.
   top is one plus the highest carried bit. transitions counts boundaries
   between adjacent scales, including the highest carried bit to zero. */
QFT_C_INLINE QftCarries qft_carry_reference(QftCarryCell cell) {
    QftCarries r={0};
    unsigned incoming=0,run=0;
    for (unsigned i=0;i<cell.depth;++i) {
        unsigned digit=((cell.x>>i)&1u)+((cell.y>>i)&1u)+incoming;
        unsigned carry=digit>>1;
        if (i && carry!=incoming) ++r.transitions;
        if (carry) {
            ++r.count;r.top=i+1;++run;
            if (run>r.longest) r.longest=run;
        } else run=0;
        incoming=carry;
    }
    r.transitions+=incoming;
    return r;
}

/* A column with two ones generates a carry. A mixed column propagates the
   incoming carry precisely when its sum bit is zero. No bit above depth-1
   can be set for two depth-bit operands. Eroding runs by one bit gives
   their maximum length without revisiting each column of the addition. */
QFT_C_INLINE QftCarries qft_carry_observe(QftCarryCell cell,unsigned view) {
    unsigned mask=(cell.x&cell.y)|((cell.x|cell.y)&~(cell.x+cell.y));
    QftCarries r={0};
    if (view==QFT_C_LACE || view==QFT_C_ALL) r.count=(unsigned)__builtin_popcount(mask);
    if (view==QFT_C_CHAINS || view==QFT_C_ALL) {
        for (unsigned run=mask;run;run&=run>>1) ++r.longest;
    }
    if (view==QFT_C_SCALES || view==QFT_C_ALL) {
        if (mask) r.top=(unsigned)(sizeof mask*8)- (unsigned)__builtin_clz(mask);
        r.transitions=(unsigned)__builtin_popcount(mask^(mask>>1));
    }
    return r;
}

#undef QFT_C_INLINE
#undef QFT_C_ABS
#undef QFT_C_TRUNC
#undef QFT_C_FINITE
#endif
