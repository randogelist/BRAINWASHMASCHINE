#ifndef INSPECTOR_PAINT_H
#define INSPECTOR_PAINT_H

#include <windows.h>

#define QFT_PANEL_COLOR RGB(27,30,35)

void inspector_paint_track(HDC dc, RECT bounds, int left_center, int right_center,
                           int thumb_center, UINT dpi, int focus, int pressed);
void inspector_paint_switch(HDC dc, RECT bounds, UINT dpi, int linear, int focus, int pressed);
void inspector_paint_base(HDC dc, RECT bounds, UINT dpi, unsigned number, HFONT font,
                          int active, int focus, int pressed);

#endif
