#ifndef QFT_FIVE_BODY_FRAME_H
#define QFT_FIVE_BODY_FRAME_H

#ifdef __HIP_DEVICE_COMPILE__
#include "qft_five_body.h"
#else
#include "../logic/qft_five_body.h"
#endif

enum { QFT_FIVE_BODY_TRAIL_SEGMENTS=16 };
typedef struct {
    QftFiveBodyPoint position[QFT_FIVE_BODY_TRAIL_SEGMENTS+1];
    QftFiveBodyPoint lo,hi;
    double mass;
    float radius_pixels;
} QftFiveBodyMarker;

typedef struct {
    QftFiveBodyMarker marker[QFT_FIVE_BODY_COUNT];
    double world_scale;
    double pixel_pitch;
    float contour_mix;
} QftFiveBodyFrame;

#endif
