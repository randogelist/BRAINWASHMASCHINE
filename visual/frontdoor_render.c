#include "frontdoor_render.h"

#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void fd_set_error(char *error, size_t error_size, const char *message) {
    if (error && error_size) {
        snprintf(error, error_size, "%s", message);
    }
}

static void fd_write_u16(FILE *file, uint16_t value) {
    unsigned char bytes[2];
    bytes[0] = (unsigned char)(value & 0xffU);
    bytes[1] = (unsigned char)((value >> 8) & 0xffU);
    fwrite(bytes, 1U, 2U, file);
}

static void fd_write_u32(FILE *file, uint32_t value) {
    unsigned char bytes[4];
    bytes[0] = (unsigned char)(value & 0xffU);
    bytes[1] = (unsigned char)((value >> 8) & 0xffU);
    bytes[2] = (unsigned char)((value >> 16) & 0xffU);
    bytes[3] = (unsigned char)((value >> 24) & 0xffU);
    fwrite(bytes, 1U, 4U, file);
}

static unsigned char fd_clamp_u8(long double value) {
    if (value <= 0.0L) {
        return 0U;
    }
    if (value >= 255.0L) {
        return 255U;
    }
    return (unsigned char)(value + 0.5L);
}

static void fd_palette(long double t, unsigned char *r,
                       unsigned char *g, unsigned char *b) {
    long double x = t;
    long double rr;
    long double gg;
    long double bb;
    if (x < 0.0L) {
        x = 0.0L;
    }
    if (x > 1.0L) {
        x = 1.0L;
    }
    rr = 18.0L + 237.0L * powl(x, 1.80L);
    gg = 24.0L + 231.0L * powl(x, 1.15L);
    bb = 38.0L + 217.0L * powl(x, 0.72L);
    *r = fd_clamp_u8(rr);
    *g = fd_clamp_u8(gg);
    *b = fd_clamp_u8(bb);
}

static void fd_splat(uint32_t *density, uint32_t size, uint32_t x, uint32_t y) {
    int dx;
    int dy;
    for (dy = -1; dy <= 1; ++dy) {
        int py = (int)y + dy;
        if (py < 0 || py >= (int)size) {
            continue;
        }
        for (dx = -1; dx <= 1; ++dx) {
            int px = (int)x + dx;
            uint32_t weight;
            size_t index;
            if (px < 0 || px >= (int)size) {
                continue;
            }
            weight = (dx == 0 && dy == 0) ? 4U : ((dx == 0 || dy == 0) ? 2U : 1U);
            index = (size_t)py * size + (size_t)px;
            if (UINT32_MAX - density[index] < weight) {
                density[index] = UINT32_MAX;
            } else {
                density[index] += weight;
            }
        }
    }
}

int fd_render_density_bmp(const fd_model *model, const fd_plot_packet *packet,
                          uint64_t points, uint64_t seed, uint32_t size,
                          const wchar_t *path,
                          char *error, size_t error_size) {
    uint32_t *density;
    size_t pixel_count;
    uint64_t rng_x = seed ^ UINT64_C(0x243f6a8885a308d3);
    uint64_t rng_y = seed ^ UINT64_C(0x13198a2e03707344);
    fd_big digit_x;
    fd_big digit_y;
    uint64_t i;
    uint32_t max_density = 0U;
    long double log_max_density;
    FILE *file;
    uint32_t row_stride;
    uint32_t image_bytes;
    unsigned char *row;
    uint32_t y;
    if (!model || !packet || !path || size < 128U || size > 4096U
        || points < 1U || points > UINT64_C(10000000)) {
        fd_set_error(error, error_size, "invalid render arguments");
        return 0;
    }
    pixel_count = (size_t)size * size;
    if (pixel_count / size != size) {
        fd_set_error(error, error_size, "image size overflow");
        return 0;
    }
    density = (uint32_t *)calloc(pixel_count, sizeof(uint32_t));
    if (!density) {
        fd_set_error(error, error_size, "unable to allocate the density buffer");
        return 0;
    }
    fd_big_init(&digit_x);
    fd_big_init(&digit_y);
    for (i = 0U; i < points; ++i) {
        long double ux = fd_model_sample_coordinate(model, packet, &rng_x, &digit_x);
        long double uy = fd_model_sample_coordinate(model, packet, &rng_y, &digit_y);
        uint32_t px;
        uint32_t py;
        if (ux < 0.0L || uy < 0.0L) {
            fd_big_free(&digit_x);
            fd_big_free(&digit_y);
            free(density);
            fd_set_error(error, error_size, "unable to sample an admissible digit");
            return 0;
        }
        px = (uint32_t)floorl(ux * (long double)(size - 1U) + 0.5L);
        py = (uint32_t)floorl((1.0L - uy) * (long double)(size - 1U) + 0.5L);
        if (px >= size) {
            px = size - 1U;
        }
        if (py >= size) {
            py = size - 1U;
        }
        fd_splat(density, size, px, py);
    }
    fd_big_free(&digit_x);
    fd_big_free(&digit_y);
    for (i = 0U; i < pixel_count; ++i) {
        if (density[i] > max_density) {
            max_density = density[i];
        }
    }
    if (!max_density) {
        free(density);
        fd_set_error(error, error_size, "the density image is empty");
        return 0;
    }
    log_max_density = log1pl((long double)max_density);
    row_stride = (size * 3U + 3U) & ~3U;
    image_bytes = row_stride * size;
    file = _wfopen(path, L"wb");
    if (!file) {
        free(density);
        fd_set_error(error, error_size, "unable to create the BMP image");
        return 0;
    }
    fwrite("BM", 1U, 2U, file);
    fd_write_u32(file, 54U + image_bytes);
    fd_write_u16(file, 0U);
    fd_write_u16(file, 0U);
    fd_write_u32(file, 54U);
    fd_write_u32(file, 40U);
    fd_write_u32(file, size);
    fd_write_u32(file, size);
    fd_write_u16(file, 1U);
    fd_write_u16(file, 24U);
    fd_write_u32(file, 0U);
    fd_write_u32(file, image_bytes);
    fd_write_u32(file, 2835U);
    fd_write_u32(file, 2835U);
    fd_write_u32(file, 0U);
    fd_write_u32(file, 0U);
    row = (unsigned char *)calloc(row_stride, 1U);
    if (!row) {
        fclose(file);
        free(density);
        fd_set_error(error, error_size, "unable to allocate a BMP row");
        return 0;
    }
    for (y = 0U; y < size; ++y) {
        uint32_t x;
        uint32_t source_y = size - 1U - y;
        memset(row, 0, row_stride);
        for (x = 0U; x < size; ++x) {
            uint32_t count = density[(size_t)source_y * size + x];
            long double t;
            unsigned char r;
            unsigned char g;
            unsigned char b;
            if (!count) {
                r = 7U;
                g = 9U;
                b = 15U;
            } else {
                t = log1pl((long double)count) / log_max_density;
                fd_palette(t, &r, &g, &b);
            }
            row[3U * x + 0U] = b;
            row[3U * x + 1U] = g;
            row[3U * x + 2U] = r;
        }
        if (fwrite(row, 1U, row_stride, file) != row_stride) {
            free(row);
            fclose(file);
            free(density);
            fd_set_error(error, error_size, "unable to write the BMP pixel data");
            return 0;
        }
    }
    free(row);
    free(density);
    int write_failed = ferror(file);
    if (fclose(file) != 0 || write_failed) {
        fd_set_error(error, error_size, "unable to finalize the BMP image");
        return 0;
    }
    return 1;
}

static int fd_write_big_row(FILE *file, const char *name, const fd_big *value) {
    char *decimal = fd_big_to_decimal(value);
    int ok;
    if (!decimal) {
        return 0;
    }
    ok = fprintf(file, "<tr><th>%s</th><td><code>%s</code></td></tr>\n", name, decimal) >= 0;
    free(decimal);
    return ok;
}

int fd_write_report(const fd_model *model, const fd_plot_packet *packet,
                          uint64_t points, uint64_t seed, uint32_t image_size,
                          const wchar_t *path,
                          char *error, size_t error_size) {
    FILE *file;
    uint32_t n;
    file = _wfopen(path, L"wb");
    if (!file) {
        fd_set_error(error, error_size, "unable to create the HTML report");
        return 0;
    }
    fprintf(file,
        "<!doctype html><html><head><meta charset=\"utf-8\"><title>FRONTDOOR 2D</title>"
        "<style>body{background:#0b0d12;color:#e8edf5;font-family:Segoe UI,Arial,sans-serif;"
        "max-width:1180px;margin:2rem auto;padding:0 1rem}img{width:min(92vw,1024px);height:auto;"
        "border:1px solid #495268;background:#000}code{color:#bfe7ff;word-break:break-all}"
        "table{border-collapse:collapse;width:100%%;margin:1rem 0}th,td{border:1px solid #31394a;"
        "padding:.45rem;text-align:left;vertical-align:top}h1,h2{color:#fff}.ok{color:#91f0b5}</style>"
        "</head><body><h1>FRONTDOOR 2D arithmetic blow-up</h1>"
        "<p class=\"ok\">BRAINWASHMASCHINE native C renderer completed successfully.</p>"
        "<img src=\"frontdoor_2d.bmp\" alt=\"FRONTDOOR two-dimensional product plot\">"
        "<h2>Run parameters</h2><table>"
        "<tr><th>base b</th><td>%u</td></tr>"
        "<tr><th>dimension s</th><td>%u/%u</td></tr>"
        "<tr><th>theta</th><td>%u/%u</td></tr>"
        "<tr><th>blow-up level m</th><td>%u</td></tr>"
        "<tr><th>finite tail L</th><td>%u</td></tr>"
        "<tr><th>points</th><td>%" PRIu64 "</td></tr>"
        "<tr><th>image</th><td>%u x %u</td></tr>"
        "<tr><th>seed</th><td>%" PRIu64 "</td></tr></table>",
        model->base, model->s.numerator, model->s.denominator,
        model->theta.numerator, model->theta.denominator,
        packet->level, packet->tail,
        points, image_size, image_size, seed);
    fprintf(file,
        "<h2>Exact finite arithmetic</h2>"
        "<p>For each level n: q_n=b^(3^(n+1))+1, r_n=a_n^2-a_n+1, "
        "w_n=min(floor(r_n/2),max((n+3)^2,ceil(q_n^theta))), and M_n=floor(r_n/w_n). "
        "The program constructs q_n,r_n,w_n,M_n with its own unsigned BigInt arithmetic. "
        "The scalar packet and sampled coordinates use long double before rasterization.</p>");
    for (n = packet->level; n < packet->level + packet->tail; ++n) {
        char heading[64];
        snprintf(heading, sizeof(heading), "level n=%u", n);
        fprintf(file, "<h3>%s</h3><table>", heading);
        if (!fd_write_big_row(file, "q_n", &model->level[n].q)
            || !fd_write_big_row(file, "r_n", &model->level[n].ratio)
            || !fd_write_big_row(file, "ceil(q_n^theta)", &model->level[n].power_ceiling)
            || !fd_write_big_row(file, "w_n", &model->level[n].weight)
            || !fd_write_big_row(file, "M_n", &model->level[n].alphabet)) {
            fclose(file);
            fd_set_error(error, error_size, "unable to write exact arithmetic rows");
            return 0;
        }
        fprintf(file, "</table>");
    }
    fprintf(file, "<h2>Scalar coefficient packet</h2><table><tr><th>ell</th><th>A_ell</th></tr>");
    for (n = 0U; n < packet->tail; ++n) {
        fprintf(file, "<tr><td>%u</td><td><code>%.21Lg</code></td></tr>",
                n, packet->coefficient[n]);
    }
    fprintf(file,
        "</table><p>The displayed coordinate is Z=(sum A_ell u_ell)/(sum A_ell), "
        "where u_ell=(c_(m+ell)-1)/(M_(m+ell)-1). Two independent digit streams give "
        "the plotted point (Z_x,Z_y) in the affine blow-up of H_(b,s) x H_(b,s).</p>"
        "<p>Certified theorem source: NumberTheory.Frontdoor.frontdoor_native at "
        "<code>0ccf9f5b1a18d5a4b221d79dff5b31f9f96490e6</code>. "
        "The plot shows a sampled finite cylinder of the certified family.</p>"
        "</body></html>");
    int write_failed = ferror(file);
    if (fclose(file) != 0 || write_failed) {
        fd_set_error(error, error_size, "unable to finalize the HTML report");
        return 0;
    }
    return 1;
}
