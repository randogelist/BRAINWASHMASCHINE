#ifndef INSPECTOR_GEOMETRY_H
#define INSPECTOR_GEOMETRY_H

#include <stdint.h>

/* All lengths are physical pixels. Reserve 288 logical pixels for controls,
   capped at two fifths of the monitor width on narrow or high-DPI displays. */
static inline int inspector_docked_side(int client_width,int client_height,unsigned dpi) {
    if (client_width<1 || client_height<1) return 1;
    uint64_t panel=(uint64_t)dpi*3u;
    uint64_t cap=(uint64_t)client_width*2u/5u;
    if (panel>cap) panel=cap;
    int side=client_width-(int)panel;
    if (side>client_height) side=client_height;
    return side>1080?1080:side;
}

#endif
