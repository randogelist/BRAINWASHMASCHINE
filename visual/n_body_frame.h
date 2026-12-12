#ifndef QFT_N_BODY_FRAME_H
#define QFT_N_BODY_FRAME_H
#include "five_body_frame.h"

#ifdef __HIP_DEVICE_COMPILE__
#include "qft_n_body.h"
#else
#include "../logic/qft_n_body.h"
#endif

enum { QFT_N_BODY_TILE=16, QFT_N_BODY_MASK_WORDS=(QFT_N_BODY_MAX_COUNT+63)/64 };
typedef struct {
    unsigned long long dots[QFT_N_BODY_MASK_WORDS],trails[QFT_N_BODY_MASK_WORDS];
    unsigned short segments[QFT_N_BODY_MAX_COUNT];
} QftNBodyTile;
typedef struct {
    QftFiveBodyMarker marker[QFT_N_BODY_MAX_COUNT];
    float speed[QFT_N_BODY_MAX_COUNT];
    QftNBodySource potential_sources[QFT_N_BODY_MAX_COUNT];
    double potential_scale,potential_softening,potential_softening2,total_mass,herglotz_level;
    double trail_inverse_length2[QFT_N_BODY_MAX_COUNT][QFT_FIVE_BODY_TRAIL_SEGMENTS];
    double pixel_pitch;
    float trail_gain;
    unsigned count,draw_trails;
} QftNBodyFrame;

enum { QFT_HERGLOTZ_SIDE=97,QFT_HERGLOTZ_STRIP=8,QFT_HERGLOTZ_STRIPS=(QFT_HERGLOTZ_SIDE-1)/QFT_HERGLOTZ_STRIP };
#define QFT_HERGLOTZ_EXTENT 2.65
#define QFT_HERGLOTZ_LEVEL 2.65
typedef struct { double height,depth; } QftHerglotzNode;
typedef struct { double lo,hi; } QftHerglotzSpan;
#endif
