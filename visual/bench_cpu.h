#ifndef QFT_BENCH_CPU_H
#define QFT_BENCH_CPU_H

#include <stdint.h>

typedef struct RenderCpu RenderCpu;
RenderCpu *render_cpu_open(unsigned workers);
/* Call from one controlling thread. On success all pixels in the requested
   band have been written, drift then dual, starting at output[0]. */
int render_cpu_draw(RenderCpu *cpu, unsigned width, unsigned height,
                    unsigned first_row, unsigned row_count, unsigned depth,
                    double phase, uint32_t *interleaved_output);
void render_cpu_close(RenderCpu *cpu);
#endif
