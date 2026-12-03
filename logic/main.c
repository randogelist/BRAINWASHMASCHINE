#include "qft_batch.h"
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(FILE *out) {
    fputs("Usage: qft_logic [W_REAL W_IMAG DEPTH PHASE LINEAR QUADRATIC]\n"
          "       qft_logic --batch DEPTH PHASE LINEAR QUADRATIC < seeds.txt\n"
          "Batch input: one pair per line, up to 1023 bytes. Blank lines are ignored.\n"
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

static int print_row(QftSeed seed, int depth, double phase, double linear, double quadratic,
                     QftCriticalResponse r) {
    printf("{\"w_real\":%.17g,\"w_imag\":%.17g,\"depth\":%d,\"phase\":%.17g,"
           "\"linear\":%.17g,\"quadratic\":%.17g,",seed.re,seed.im,depth,phase,linear,quadratic);
    if (!r.valid) {
        puts("\"valid\":false,\"drift\":null,\"dual\":null}");
        return 1;
    }
    printf("\"valid\":true,\"drift\":%.17g,\"dual\":%.17g}\n",r.drift,r.dual);
    return 0;
}

static int stream_batch(int depth, double phase, double linear, double quadratic) {
    enum { CHUNK=256 };
    QftSeed seeds[CHUNK];
    QftCriticalResponse results[CHUNK];
    char line[1024];
    const char *spaces=" \t\r\v\f";
    const char *error=NULL;
    size_t line_number=0, count=0;
    int status=0;
    for (;;) {
        size_t used=0;
        int c;
        ++line_number;
        while ((c=getc(stdin))!=EOF && c!='\n') {
            if (used==sizeof line-1 || c=='\0') {
                error="line too long or contains a NUL byte";
                break;
            }
            line[used++]=(char)c;
        }
        if (ferror(stdin)) error="input read error";
        line[used]=0;
        if (!error) {
            const char *re=strtok(line,spaces);
            if (re) {
                const char *im=strtok(NULL,spaces);
                if (!im || strtok(NULL,spaces) || !parse_double(re,&seeds[count].re) ||
                    !parse_double(im,&seeds[count].im)) error="expected two finite numbers";
                else ++count;
            }
        }
        if (count==CHUNK || c==EOF || error) {
            qft_critical_evaluate_batch(seeds,count,depth,phase,linear,quadratic,results);
            for (size_t i=0; i<count; ++i)
                status |= print_row(seeds[i],depth,phase,linear,quadratic,results[i]);
            if (ferror(stdout)) { fputs("Output write error\n",stderr); return 2; }
            count=0;
        }
        if (error || c==EOF) break;
    }
    if (fflush(stdout)==EOF) { fputs("Output write error\n",stderr); return 2; }
    if (error) { fprintf(stderr,"Batch input line %zu: %s\n",line_number,error); return 2; }
    return status;
}

int main(int argc, char **argv) {
    QftSeed seed={-1.3,.77};
    double phase=.31, linear=1, quadratic=1;
    int depth=3;
    if (argc==2 && !strcmp(argv[1],"--help")) { usage(stdout); return 0; }
    int batch=argc>1 && !strcmp(argv[1],"--batch");
    if (argc!=1) {
        int p=batch?2:3;
        if (argc!=p+4 ||
            (!batch && (!parse_double(argv[1],&seed.re) || !parse_double(argv[2],&seed.im))) ||
            !parse_depth(argv[p],&depth) || !parse_double(argv[p+1],&phase) ||
            !parse_double(argv[p+2],&linear) || !parse_double(argv[p+3],&quadratic) ||
            linear<0 || linear>2 || quadratic<0 || quadratic>2) {
            usage(stderr);
            return 2;
        }
    }
    if (batch) return stream_batch(depth,phase,linear,quadratic);
    QftCriticalResponse r=qft_critical_evaluate(seed.re,seed.im,depth,phase,linear,quadratic);
    return print_row(seed,depth,phase,linear,quadratic,r);
}
