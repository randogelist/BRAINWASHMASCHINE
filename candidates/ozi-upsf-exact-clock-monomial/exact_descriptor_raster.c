#include "reference_kernel.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define N 1080u

static unsigned char scale_u64(uint64_t value, uint64_t maximum) {
    return maximum ? (unsigned char)((value * 255u) / maximum) : 0u;
}

static void exact_pixel(uint32_t row, uint32_t column,
                        unsigned char rgb[3]) {
    OziExactClock clock = {N, row, row % N};
    OziExactMonomial term = {0u, 0u};
    if (!ozi_exact_clock_multiplier(clock, column, &term)) {
        rgb[0] = 255u;
        rgb[1] = 0u;
        rgb[2] = 255u;
        return;
    }

    uint32_t magnitude = ozi_exact_abs_frequency(N, column);
    uint64_t attenuation = (uint64_t)255u * N /
                           (N + term.denominator_power_two);

    rgb[0] = scale_u64(term.root_exponent, N - 1u);
    rgb[1] = (unsigned char)attenuation;
    rgb[2] = scale_u64(magnitude, N / 2u);
}

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1] :
        "ozi_upfs_exact_descriptor_1080.ppm";
    if (argc > 2) {
        fprintf(stderr, "Usage: %s [OUTPUT.ppm]\n", argv[0]);
        return 2;
    }

    FILE *file = fopen(path, "wb");
    if (!file) {
        perror(path);
        return 1;
    }

    fprintf(file, "P6\n%u %u\n255\n", N, N);
    unsigned char pixels[3u * N];
    for (uint32_t row = 0u; row < N; ++row) {
        for (uint32_t column = 0u; column < N; ++column)
            exact_pixel(row, column, pixels + 3u * column);
        if (fwrite(pixels, 3u, N, file) != N) {
            fclose(file);
            return 1;
        }
    }

    if (fclose(file) != 0) return 1;
    printf("COMPLETE exact descriptor raster %s %ux%u\n", path, N, N);
    return 0;
}
