#ifndef FRONTDOOR_RENDER_H
#define FRONTDOOR_RENDER_H

#include "frontdoor_model.h"

#include <stddef.h>
#include <stdint.h>

int fd_render_density_bmp(const fd_model *model, const fd_plot_packet *packet,
                          uint64_t points, uint64_t seed, uint32_t size,
                          const wchar_t *path,
                          char *error, size_t error_size);

int fd_write_report(const fd_model *model, const fd_plot_packet *packet,
                    uint64_t points, uint64_t seed, uint32_t image_size,
                    const wchar_t *path, char *error, size_t error_size);

#endif
