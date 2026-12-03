#ifndef QFT_PALETTE_H
#define QFT_PALETTE_H
#include <stdint.h>

/* Map one valid response to 0x00RRGGBB in the drift and phase-derivative panes. */
void qft_palette(double drift, double dual, double gain, double hue_radians,
                 double exposure, uint32_t *drift_rgb, uint32_t *dual_rgb);
#endif
