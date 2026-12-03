#include "inspector_paint.h"
#include <limits.h>
#include <stdint.h>
#include <wchar.h>

/* A top-down 32-bit Windows DIB stores colors as 0x00RRGGBB. */
typedef struct {
    RECT rect;
    int width, height;
    uint32_t *pixels;
} Surface;

static const uint32_t panel = (GetRValue(QFT_PANEL_COLOR) << 16) |
                             (GetGValue(QFT_PANEL_COLOR) << 8) | GetBValue(QFT_PANEL_COLOR);
static const uint32_t focus_color = 0x91afc8;

static int begin_surface(Surface *s, HDC dc, RECT bounds) {
    RECT dirty;
    if (GetClipBox(dc, &dirty) == ERROR) dirty = bounds;
    if (!IntersectRect(&s->rect, &dirty, &bounds)) return 0;
    int64_t w = (int64_t)s->rect.right - s->rect.left, h = (int64_t)s->rect.bottom - s->rect.top;
    if (w > INT_MAX || h > INT_MAX || (uint64_t)w * (uint64_t)h > SIZE_MAX / sizeof *s->pixels)
        return 0;
    s->width = (int)w;
    s->height = (int)h;
    size_t count = (size_t)w * (size_t)h;
    s->pixels = HeapAlloc(GetProcessHeap(), 0, count * sizeof *s->pixels);
    if (!s->pixels) {
        COLORREF old = SetDCBrushColor(dc, QFT_PANEL_COLOR);
        FillRect(dc, &s->rect, (HBRUSH)GetStockObject(DC_BRUSH));
        SetDCBrushColor(dc, old);
        return 0;
    }
    for (size_t i = 0; i < count; ++i) s->pixels[i] = panel;
    return 1;
}

static void end_surface(Surface *s, HDC dc) {
    BITMAPINFO dib = {0};
    dib.bmiHeader.biSize = sizeof dib.bmiHeader;
    dib.bmiHeader.biWidth = s->width;
    dib.bmiHeader.biHeight = -s->height;
    dib.bmiHeader.biPlanes = 1;
    dib.bmiHeader.biBitCount = 32;
    dib.bmiHeader.biCompression = BI_RGB;
    SetDIBitsToDevice(dc, s->rect.left, s->rect.top, s->width, s->height,
                      0, 0, 0, s->height, s->pixels, &dib, DIB_RGB_COLORS);
    HeapFree(GetProcessHeap(), 0, s->pixels);
}

/* Coverage is exact on the straight edges. Curves use an 8 by 8 subpixel grid
   only within one pixel of their boundary. */
static unsigned coverage(int x, int y, double a, double b, double cy, double r) {
    if (x >= a && x + 1.0 <= b) {
        double height = min(y + 1.0, cy + r) - max((double)y, cy - r);
        return height > 0.0 ? (unsigned)(64.0 * height + 0.5) : 0;
    }
    double cx = x + 0.5, dy = y + 0.5 - cy;
    double dx = cx - min(max(cx, a), b);
    double d2 = dx * dx + dy * dy;
    if (r >= 0.75 && d2 <= (r - 0.75) * (r - 0.75)) return 64;
    if (d2 >= (r + 0.75) * (r + 0.75)) return 0;
    unsigned n = 0;
    for (int j = 0; j < 8; ++j) {
        dy = y + (j + 0.5) / 8.0 - cy;
        double remaining = r * r - dy * dy;
        for (int i = 0; i < 8; ++i) {
            double px = x + (i + 0.5) / 8.0;
            dx = px - min(max(px, a), b);
            n += dx * dx <= remaining;
        }
    }
    return n;
}

static uint32_t blend(uint32_t back, uint32_t front, unsigned n) {
    unsigned m = 64 - n;
    unsigned r = (((back >> 16) * m + (front >> 16) * n + 32) >> 6);
    unsigned g = ((((back >> 8) & 255) * m + ((front >> 8) & 255) * n + 32) >> 6);
    unsigned b = (((back & 255) * m + (front & 255) * n + 32) >> 6);
    return (r << 16) | (g << 8) | b;
}

static void capsule(Surface *s, double a, double b, double cy, double r, uint32_t color) {
    if (r <= 0.0) return;
    a -= s->rect.left;
    b -= s->rect.left;
    cy -= s->rect.top;
    int x0 = (int)min(max(0.0, a - r), s->width);
    int x1 = (int)min(max(0.0, b + r + 1.0), s->width);
    int y0 = (int)min(max(0.0, cy - r), s->height);
    int y1 = (int)min(max(0.0, cy + r + 1.0), s->height);
    for (int y = y0; y < y1; ++y) {
        uint32_t *row = s->pixels + (size_t)y * s->width;
        for (int x = x0; x < x1; ++x) {
            unsigned n = coverage(x, y, a, b, cy, r);
            if (n == 64) row[x] = color;
            else if (n) row[x] = blend(row[x], color, n);
        }
    }
}

void inspector_paint_track(HDC dc, RECT bounds, int left_center, int right_center,
                           int thumb_center, UINT dpi, int focus, int pressed) {
    Surface s;
    if (!begin_surface(&s, dc, bounds)) return;
    double scale = (dpi ? dpi : 96) / 96.0;
    double cy = (bounds.top + (double)bounds.bottom) * 0.5;
    double space = (double)bounds.bottom - bounds.top;
    double radius = min(8.0 * scale, space * 0.5);
    double a = min(left_center, right_center), b = max(left_center, right_center);
    double x = min(max((double)thumb_center, a), b);
    capsule(&s, a, b, cy, min(2.0 * scale, radius), 0x414951);
    capsule(&s, a, x, cy, min(2.0 * scale, radius), 0x97a8b7);
    if (focus) {
        capsule(&s, x, x, cy, radius + 3.0 * scale, focus_color);
        capsule(&s, x, x, cy, radius + 1.5 * scale, panel);
    }
    capsule(&s, x, x, cy, radius, pressed ? 0xffffff : 0xe7eaed);
    end_surface(&s, dc);
}

void inspector_paint_switch(HDC dc, RECT bounds, UINT dpi, int linear, int focus, int pressed) {
    Surface s;
    if (!begin_surface(&s, dc, bounds)) return;
    double scale = (dpi ? dpi : 96) / 96.0;
    double w = (double)bounds.right - bounds.left, h = (double)bounds.bottom - bounds.top;
    double cx = bounds.left + w * 0.5, cy = bounds.top + h * 0.5;
    double width = min(w, 38.0 * scale), radius = min(min(h, width) * 0.5, 10.0 * scale);
    double a = cx - width * 0.5 + radius, b = cx + width * 0.5 - radius;
    if (focus) {
        capsule(&s, a, b, cy, radius + 3.0 * scale, focus_color);
        capsule(&s, a, b, cy, radius + 1.5 * scale, panel);
    }
    uint32_t fill = linear ? (pressed ? 0xb94f5a : 0xcb606a) : (pressed ? 0x426aa7 : 0x527fbf);
    capsule(&s, a, b, cy, radius, fill);
    double thumb = linear ? b : a;
    capsule(&s, thumb, thumb, cy, radius * 0.68, 0xf3f4f4);
    end_surface(&s, dc);
}

void inspector_paint_base(HDC dc, RECT bounds, UINT dpi, unsigned number, HFONT font,
                          int active, int focus, int pressed) {
    Surface s;
    if (!begin_surface(&s, dc, bounds)) return;
    double scale = (dpi ? dpi : 96) / 96.0;
    double cx = (bounds.left + (double)bounds.right) * .5;
    double cy = (bounds.top + (double)bounds.bottom) * .5;
    double radius = min(bounds.right - bounds.left, bounds.bottom - bounds.top) * .5 - 4.0 * scale;
    if (focus) {
        capsule(&s, cx, cx, cy, radius + 3.0 * scale, focus_color);
        capsule(&s, cx, cx, cy, radius + 1.5 * scale, panel);
    }
    capsule(&s, cx, cx, cy, radius, active ? 0xb9cbdc : 0x586371);
    capsule(&s, cx, cx, cy, radius - scale,
            active ? (pressed ? 0xb7c7d7 : 0xd7e3ed) : (pressed ? 0x48535f : 0x343b44));
    end_surface(&s, dc);

    wchar_t text[16];
    swprintf(text, sizeof text / sizeof *text, L"%u", number);
    int saved = SaveDC(dc);
    SelectObject(dc, font ? (HGDIOBJ)font : GetStockObject(DEFAULT_GUI_FONT));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, active ? RGB(27,39,50) : RGB(232,237,241));
    DrawTextW(dc, text, -1, &bounds, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX);
    RestoreDC(dc, saved);
}
