#include "qft_palette.h"
#include <math.h>

static uint32_t channel(double value) {
    return (uint32_t)(255 * fmin(1.,fmax(0.,value)));
}

static uint32_t colour(double value, double field, double line, double shift, double exposure) {
    double hue=(value<0 ? .55 : .065) + shift/(2*3.14159265358979323846);
    hue=6*(hue-floor(hue));
    double brightness=.13+.50*field+line*(.86-.50*field);
    double chroma=brightness*.86*(1-line);
    double middle=chroma*(1-fabs(fmod(hue,2.)-1)),base=brightness-chroma;
    double red=base,green=base,blue=base;
    switch((int)hue%6) {
    case 0: red+=chroma; green+=middle; break;
    case 1: red+=middle; green+=chroma; break;
    case 2: green+=chroma; blue+=middle; break;
    case 3: green+=middle; blue+=chroma; break;
    case 4: red+=middle; blue+=chroma; break;
    default: red+=chroma; blue+=middle; break;
    }
    return (channel(red*exposure)<<16) | (channel(green*exposure)<<8) | channel(blue*exposure);
}

void qft_palette(double drift, double dual, double gain, double hue_radians,
                 double exposure, uint32_t *drift_rgb, uint32_t *dual_rgb) {
    double strength=-expm1(-gain*fabs(dual));
    double line=exp(-45*fabs(drift))*(.70+.30*strength);
    *drift_rgb=colour(drift,-expm1(-2.2*fabs(drift)),line,hue_radians,exposure);
    *dual_rgb=colour(dual,strength,line,hue_radians,exposure);
}
