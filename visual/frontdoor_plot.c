#include "frontdoor_render.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <windows.h>
#include <shlobj.h>

typedef struct fd_options {
    uint32_t base;
    fd_fraction s;
    uint32_t level;
    uint32_t tail;
    uint64_t points;
    uint32_t size;
    uint64_t seed;
    const wchar_t *outdir;
} fd_options;

static void fd_usage(FILE *stream) {
    fputs(
        "Usage: frontdoor_plot.exe [--b 2..16] [--s P/Q] [--level 0..4] [--tail 1..5]\n"
        "         [--points 1..10000000] [--size 128..4096] [--seed UINT64] [--outdir PATH]\n"
        "Default: --b 2 --s 1/2 --level 0 --tail 3 --points 750000\n"
        "         --size 1200 --seed 441 --outdir output\n",
        stream);
}

static int fd_parse_number(const wchar_t **text, uint64_t maximum, uint64_t *value) {
    wchar_t *end;
    uintmax_t parsed;
    if (**text < L'0' || **text > L'9') {
        return 0;
    }
    errno = 0;
    parsed = wcstoumax(*text, &end, 10);
    if (errno || parsed > maximum) {
        return 0;
    }
    *text = end;
    *value = (uint64_t)parsed;
    return 1;
}

static int fd_parse_u64(const wchar_t *text, uint64_t *value) {
    return fd_parse_number(&text, UINT64_MAX, value) && !*text;
}

static int fd_parse_u32(const wchar_t *text, uint32_t *value) {
    uint64_t parsed;
    if (!fd_parse_number(&text, UINT32_MAX, &parsed) || *text) {
        return 0;
    }
    *value = (uint32_t)parsed;
    return 1;
}

static int fd_parse_fraction(const wchar_t *text, fd_fraction *value) {
    uint64_t numerator;
    uint64_t denominator = 1U;
    if (!fd_parse_number(&text, 32U, &numerator)) {
        return 0;
    }
    if (*text == L'/') {
        ++text;
        if (!fd_parse_number(&text, 32U, &denominator)) {
            return 0;
        }
    }
    if (*text || !denominator || numerator > denominator) {
        return 0;
    }
    *value = (fd_fraction){(uint32_t)numerator, (uint32_t)denominator};
    return 1;
}

static int fd_parse_options(int argc, wchar_t **argv, fd_options *options) {
    *options = (fd_options){
        .base = 2U,
        .s = {1U, 2U},
        .tail = 3U,
        .points = UINT64_C(750000),
        .size = 1200U,
        .seed = UINT64_C(441),
        .outdir = L"output"
    };
    for (int i = 1; i < argc; i += 2) {
        const wchar_t *name = argv[i];
        if (i + 1 == argc) {
            return 0;
        }
        const wchar_t *value = argv[i + 1];
        int valid;
        if (wcscmp(name, L"--b") == 0) {
            valid = fd_parse_u32(value, &options->base);
        } else if (wcscmp(name, L"--s") == 0) {
            valid = fd_parse_fraction(value, &options->s);
        } else if (wcscmp(name, L"--level") == 0) {
            valid = fd_parse_u32(value, &options->level);
        } else if (wcscmp(name, L"--tail") == 0) {
            valid = fd_parse_u32(value, &options->tail);
        } else if (wcscmp(name, L"--points") == 0) {
            valid = fd_parse_u64(value, &options->points);
        } else if (wcscmp(name, L"--size") == 0) {
            valid = fd_parse_u32(value, &options->size);
        } else if (wcscmp(name, L"--seed") == 0) {
            valid = fd_parse_u64(value, &options->seed);
        } else if (wcscmp(name, L"--outdir") == 0) {
            options->outdir = value;
            valid = *value != L'\0';
        } else {
            return 0;
        }
        if (!valid) {
            return 0;
        }
    }
    return options->base >= 2U && options->base <= 16U
        && options->level <= FD_MAX_LEVEL
        && options->tail >= 1U && options->tail <= FD_MAX_TAIL
        && options->tail - 1U <= FD_MAX_LEVEL - options->level
        && options->points >= 1U && options->points <= UINT64_C(10000000)
        && options->size >= 128U && options->size <= 4096U;
}

static int fd_prepare_output(const wchar_t *outdir, wchar_t *bmp_path, wchar_t *report_path) {
    wchar_t directory[MAX_PATH];
    DWORD length = GetFullPathNameW(outdir, MAX_PATH, directory, NULL);
    if (!length || length >= MAX_PATH) {
        return 0;
    }
    const wchar_t *separator = directory[length - 1U] == L'\\' ? L"" : L"\\";
    int bmp_length = swprintf(bmp_path, MAX_PATH, L"%ls%lsfrontdoor_2d.bmp", directory, separator);
    int report_length = swprintf(report_path, MAX_PATH, L"%ls%lsindex.html", directory, separator);
    if (bmp_length < 0 || bmp_length >= MAX_PATH || report_length < 0 || report_length >= MAX_PATH) {
        return 0;
    }
    if (SHCreateDirectoryExW(NULL, directory, NULL) == ERROR_SUCCESS) {
        return 1;
    }
    DWORD attributes = GetFileAttributesW(directory);
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
}

static void fd_print_path(const char *label, const wchar_t *path) {
    char utf8[4 * MAX_PATH];
    if (WideCharToMultiByte(CP_UTF8, 0, path, -1, utf8, sizeof(utf8), NULL, NULL)) {
        printf("%s=%s\n", label, utf8);
    }
}

int wmain(int argc, wchar_t **argv) {
    fd_options options;
    fd_model model;
    fd_plot_packet packet;
    char error[256] = {0};
    wchar_t bmp_path[MAX_PATH];
    wchar_t report_path[MAX_PATH];
    if (argc == 2 && (wcscmp(argv[1], L"--help") == 0 || wcscmp(argv[1], L"-h") == 0)) {
        fd_usage(stdout);
        return 0;
    }
    if (!fd_parse_options(argc, argv, &options)) {
        fputs("FRONTDOOR_2D_SAFE_STOP: invalid argument or finite-stage bound\n", stderr);
        fd_usage(stderr);
        return 2;
    }
    if (!fd_prepare_output(options.outdir, bmp_path, report_path)) {
        fputs("FRONTDOOR_2D_SAFE_STOP: unable to prepare the output directory\n", stderr);
        return 1;
    }
    if (!fd_model_build(&model, options.base, options.s, options.level + options.tail - 1U,
                        error, sizeof(error))) {
        fprintf(stderr, "FRONTDOOR_2D_SAFE_STOP: %s\n", error);
        return 1;
    }
    int ok = fd_plot_packet_build(&packet, &model, options.level, options.tail, error, sizeof(error));
    if (ok) {
        printf("FRONTDOOR_2D_BEGIN b=%u s=%u/%u theta=%u/%u level=%u tail=%u "
               "points=%" PRIu64 " size=%u seed=%" PRIu64 "\n",
               model.base, model.s.numerator, model.s.denominator,
               model.theta.numerator, model.theta.denominator, packet.level, packet.tail,
               options.points, options.size, options.seed);
        fflush(stdout);
        ok = fd_render_density_bmp(&model, &packet, options.points, options.seed,
                                   options.size, bmp_path, error, sizeof(error))
          && fd_write_report(&model, &packet, options.points, options.seed,
                             options.size, report_path, error, sizeof(error));
    }
    fd_model_free(&model);
    if (!ok) {
        fprintf(stderr, "FRONTDOOR_2D_SAFE_STOP: %s\n", error);
        return 1;
    }
    puts("FRONTDOOR_2D_COMPLETE");
    fd_print_path("IMAGE", bmp_path);
    fd_print_path("REPORT", report_path);
    return 0;
}
