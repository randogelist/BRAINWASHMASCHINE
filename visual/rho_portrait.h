#ifndef QFT_RHO_PORTRAIT_H
#define QFT_RHO_PORTRAIT_H
#ifdef __HIP_DEVICE_COMPILE__
#include "qft_rho_dyadic.h"
#else
#include "../logic/qft_rho_dyadic.h"
#endif

typedef struct { double center, half_width; } QftRhoPortrait;
enum { QFT_RHO_STEPS = QFT_RHO_MAX_STEP + 1, QFT_RHO_BANDS = 2 * QFT_RHO_STEPS };

#ifdef __HIP_DEVICE_COMPILE__
#define QFT_RHO_PORTRAIT_FN static __attribute__((device)) inline
#else
#define QFT_RHO_PORTRAIT_FN static inline
#endif

/* Horizontal coordinate in octaves, with linear interpolation of the
   mantissa between adjacent, exactly representable powers of two. */
QFT_RHO_PORTRAIT_FN QftRhoDyadicResult qft_rho_portrait_sample(
    QftRhoPortrait map,double x,unsigned degree,unsigned band
) {
    double octave = map.center + (x / 3.0) * map.half_width;
    double magnitude = octave < 0.0 ? -octave : octave;
    if (magnitude > 64.0) magnitude = 64.0;
    unsigned exponent = (unsigned)magnitude;
    double weight = qft_rho_unsigned_power(2.0,exponent) * (1.0 + magnitude - exponent);
    return qft_rho_dyadic_evaluate(octave < 0.0 ? 1.0 : weight,
                                  octave < 0.0 ? weight : 1.0,
                                  degree,band / QFT_RHO_STEPS,band % QFT_RHO_STEPS);
}

#undef QFT_RHO_PORTRAIT_FN
#endif
