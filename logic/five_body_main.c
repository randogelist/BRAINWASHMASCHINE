#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "qft_five_body.h"

int main(int argc,char **argv) {
    const char *seed_text=argc==2?argv[1]:"0";
    if (seed_text[0]=='0' && (seed_text[1]=='x' || seed_text[1]=='X')) seed_text+=2;
    size_t digits=strspn(seed_text,"0123456789abcdefABCDEF");
    if (argc>2 || !digits || digits>16 || seed_text[digits]) {
        fputs("Usage: qft_five_body [64-bit hexadecimal seed]\n",stderr);
        return 2;
    }
    uint64_t seed=(uint64_t)strtoull(seed_text,NULL,16);
    QftFiveBodyOrbit *orbit=malloc(sizeof *orbit);
    if (!orbit) return 1;
    qft_five_body_simulate(seed,orbit);
    printf("#seed\t%016llx\n#integrator_dt\t%.17g\n#softening\t%.17g\n",
           (unsigned long long)seed,QFT_FIVE_BODY_STEP,QFT_FIVE_BODY_SOFTENING);
    puts("time\tbody\tmass\tx\ty\tvx\tvy");
    for (unsigned k=0;k<QFT_FIVE_BODY_SAMPLES;++k) for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) {
        QftFiveBodyState state=orbit->sample[k][i];
        printf("%.17g\t%u\t%.17g\t%.17g\t%.17g\t%.17g\t%.17g\n",(double)k/QFT_FIVE_BODY_SAMPLES_PER_SECOND,
               i+1,orbit->mass[i],state.position.x,state.position.y,state.velocity.x,state.velocity.y);
    }
    free(orbit);
    return fflush(stdout)==0 && !ferror(stdout)?0:1;
}
