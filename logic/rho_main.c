#include "qft_rho_batch.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(FILE *out) {
    fputs(
        "Usage: qft_rho [X_WEIGHT Y_WEIGHT DEGREE SECTOR STEP]\n"
        "       qft_rho --batch DEGREE SECTOR STEP < weights.txt\n"
        "Batch input: one nonnegative X_WEIGHT Y_WEIGHT pair per line.\n"
        "DEGREE is 1..16. SECTOR is 0 (vacuum) or 1 (vacuum-orthogonal).\n"
        "STEP is the dyadic proper-time index 0..32.\n"
        "Default run: qft_rho 1 1 4 1 3\n",
        out
    );
}

static int parse_double(const char *text, double *value) {
    char *end;
    errno = 0;
    *value = strtod(text, &end);
    return end != text && *end == 0 && errno == 0 && qft_rho_finite(*value);
}

static int parse_unsigned(const char *text, unsigned limit, unsigned *value) {
    char *end;
    unsigned long parsed;
    errno = 0;
    parsed = strtoul(text, &end, 10);
    if (end == text || *end != 0 || errno != 0 || parsed > limit) return 0;
    *value = (unsigned)parsed;
    return 1;
}

static int print_row(
    QftRhoSeed seed,
    unsigned degree,
    unsigned sector,
    unsigned step,
    QftRhoDyadicResult result
) {
    printf(
        "{\"x_weight\":%.17g,\"y_weight\":%.17g,"
        "\"degree\":%u,\"sector\":%u,\"step\":%u,",
        seed.x_weight,
        seed.y_weight,
        degree,
        sector,
        step
    );

    if (result.valid == 0u) {
        puts(
            "\"valid\":false,\"z0\":null,\"z1\":null,\"z2\":null,"
            "\"loss\":null,\"curvature\":null,"
            "\"effective_defect\":null,\"relative_depletion\":null}"
        );
        return 1;
    }

    printf(
        "\"valid\":true,\"z0\":%.17g,\"z1\":%.17g,\"z2\":%.17g,"
        "\"loss\":%.17g,\"curvature\":%.17g,"
        "\"effective_defect\":%.17g,\"relative_depletion\":%.17g}\n",
        result.z0,
        result.z1,
        result.z2,
        result.loss,
        result.curvature,
        result.effective_defect,
        result.relative_depletion
    );
    return 0;
}

static int stream_batch(unsigned degree, unsigned sector, unsigned step) {
    enum { CHUNK = 256 };
    QftRhoSeed seeds[CHUNK];
    QftRhoDyadicResult results[CHUNK];
    char line[1024];
    const char *spaces = " \t\r\v\f";
    const char *error = NULL;
    size_t line_number = 0u;
    size_t count = 0u;
    int status = 0;

    for (;;) {
        size_t used = 0u;
        int c;
        ++line_number;

        while ((c = getc(stdin)) != EOF && c != '\n') {
            if (used == sizeof line - 1u || c == '\0') {
                error = "line too long or contains a NUL byte";
                break;
            }
            line[used++] = (char)c;
        }

        if (ferror(stdin)) error = "input read error";
        line[used] = 0;

        if (error == NULL) {
            const char *x_text = strtok(line, spaces);
            if (x_text != NULL) {
                const char *y_text = strtok(NULL, spaces);
                if (y_text == NULL || strtok(NULL, spaces) != NULL ||
                    !parse_double(x_text, &seeds[count].x_weight) ||
                    !parse_double(y_text, &seeds[count].y_weight)) {
                    error = "expected two finite numbers";
                } else {
                    ++count;
                }
            }
        }

        if (count == CHUNK || c == EOF || error != NULL) {
            size_t i;
            qft_rho_dyadic_evaluate_batch(
                seeds,
                count,
                degree,
                sector,
                step,
                results
            );
            for (i = 0u; i < count; ++i)
                status |= print_row(seeds[i], degree, sector, step, results[i]);
            if (ferror(stdout)) {
                fputs("Output write error\n", stderr);
                return 2;
            }
            count = 0u;
        }

        if (error != NULL || c == EOF) break;
    }

    if (fflush(stdout) == EOF) {
        fputs("Output write error\n", stderr);
        return 2;
    }
    if (error != NULL) {
        fprintf(stderr, "Batch input line %zu: %s\n", line_number, error);
        return 2;
    }
    return status;
}

int main(int argc, char **argv) {
    QftRhoSeed seed = {1.0, 1.0};
    unsigned degree = 4u;
    unsigned sector = 1u;
    unsigned step = 3u;
    int batch;

    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        usage(stdout);
        return 0;
    }

    batch = argc > 1 && strcmp(argv[1], "--batch") == 0;

    if (batch) {
        if (argc != 5 ||
            !parse_unsigned(argv[2], QFT_RHO_MAX_DEGREE, &degree) || degree == 0u ||
            !parse_unsigned(argv[3], 1u, &sector) ||
            !parse_unsigned(argv[4], QFT_RHO_MAX_STEP, &step)) {
            usage(stderr);
            return 2;
        }
        return stream_batch(degree, sector, step);
    }

    if (argc != 1) {
        if (argc != 6 ||
            !parse_double(argv[1], &seed.x_weight) ||
            !parse_double(argv[2], &seed.y_weight) ||
            !parse_unsigned(argv[3], QFT_RHO_MAX_DEGREE, &degree) || degree == 0u ||
            !parse_unsigned(argv[4], 1u, &sector) ||
            !parse_unsigned(argv[5], QFT_RHO_MAX_STEP, &step)) {
            usage(stderr);
            return 2;
        }
    }

    return print_row(
        seed,
        degree,
        sector,
        step,
        qft_rho_dyadic_evaluate(
            seed.x_weight,
            seed.y_weight,
            degree,
            sector,
            step
        )
    );
}
