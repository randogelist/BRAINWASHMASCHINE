#include "qft_critical_dual.h"
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(FILE *out) {
    fputs("Usage: qft_logic [W_REAL W_IMAG DEPTH PHASE LINEAR QUADRATIC]\n"
          "Evaluate the frozen kick at w = W_REAL + i*W_IMAG.\n"
          "DEPTH counts kicks (0..16). PHASE is the shared output rotation in radians.\n"
          "LINEAR and QUADRATIC are kick gains (0..2).\n"
          "Default run: qft_logic -1.3 0.77 3 0.31 1 1\n"
          "drift is C at the chosen depth. dual is its derivative with respect to PHASE.\n",out);
}

static int parse_double(const char *arg, double *value) {
    char *end;
    errno = 0;
    *value = strtod(arg,&end);
    return end != arg && *end == 0 && !errno && isfinite(*value);
}

static int parse_depth(const char *arg, int *depth) {
    char *end;
    errno = 0;
    long result = strtol(arg,&end,10);
    if (end == arg || *end || errno || result < 0 || result > QFT_CRITICAL_MAX_DEPTH)
        return 0;
    *depth = (int)result;
    return 1;
}

int main(int argc, char **argv) {
    double re = -1.3, im = 0.77, phase = 0.31, linear = 1, quadratic = 1;
    int depth = 3;
    if (argc == 2 && !strcmp(argv[1],"--help")) {
        usage(stdout);
        return 0;
    }
    if (argc != 1 && (argc != 7 || !parse_double(argv[1],&re) ||
        !parse_double(argv[2],&im) || !parse_depth(argv[3],&depth) ||
        !parse_double(argv[4],&phase) || !parse_double(argv[5],&linear) ||
        !parse_double(argv[6],&quadratic) || linear < 0 || linear > 2 ||
        quadratic < 0 || quadratic > 2)) {
        usage(stderr);
        return 2;
    }
    QftCriticalResponse r = qft_critical_evaluate(re,im,depth,phase,linear,quadratic);
    printf("{\"w_real\":%.17g,\"w_imag\":%.17g,\"depth\":%d,\"phase\":%.17g,"
           "\"linear\":%.17g,\"quadratic\":%.17g,",re,im,depth,phase,linear,quadratic);
    if (!r.valid) {
        puts("\"valid\":false,\"drift\":null,\"dual\":null}");
        return 1;
    }
    printf("\"valid\":true,\"drift\":%.17g,\"dual\":%.17g}\n",r.drift,r.dual);
    return 0;
}
