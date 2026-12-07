#ifndef FRONTDOOR_MODEL_H
#define FRONTDOOR_MODEL_H

#include "frontdoor_bigint.h"

#include <stddef.h>
#include <stdint.h>

#define FD_MAX_LEVEL 4U
#define FD_MAX_TAIL 5U

typedef struct fd_fraction {
    uint32_t numerator;
    uint32_t denominator;
} fd_fraction;

typedef struct fd_level_data {
    uint32_t index;
    uint32_t exponent3;
    fd_big a;
    fd_big q;
    fd_big ratio;
    fd_big power_ceiling;
    fd_big weight;
    fd_big alphabet;
    fd_big digit_span;
    long double log2_ratio;
    long double log2_digit_span;
} fd_level_data;

typedef struct fd_model {
    uint32_t base;
    fd_fraction s;
    fd_fraction theta;
    uint32_t max_level;
    fd_level_data level[FD_MAX_LEVEL + 1U];
} fd_model;

typedef struct fd_plot_packet {
    uint32_t level;
    uint32_t tail;
    long double coefficient[FD_MAX_TAIL];
    long double coefficient_sum;
} fd_plot_packet;

int fd_model_build(fd_model *model, uint32_t base, fd_fraction s, uint32_t max_level,
                   char *error, size_t error_size);
void fd_model_free(fd_model *model);
int fd_plot_packet_build(fd_plot_packet *packet, const fd_model *model,
                         uint32_t level, uint32_t tail,
                         char *error, size_t error_size);
long double fd_model_sample_coordinate(const fd_model *model,
                                       const fd_plot_packet *packet,
                                       uint64_t *rng_state,
                                       fd_big *scratch_digit);

#endif
