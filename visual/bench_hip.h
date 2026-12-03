#ifndef BENCH_HIP_H
#define BENCH_HIP_H
#include <stdint.h>

typedef struct RenderGpu RenderGpu;
RenderGpu *render_gpu_open(void);
const char *render_gpu_name(RenderGpu *gpu);
double render_gpu_compile_ms(RenderGpu *gpu);
double render_gpu_module_load_ms(RenderGpu *gpu);
double render_gpu_dispatch_ms(RenderGpu *gpu);
int render_gpu_resize(RenderGpu *gpu,unsigned width,unsigned height);
int render_gpu_submit(RenderGpu *gpu,unsigned width,unsigned height,
                      unsigned first_row,unsigned row_count,unsigned depth,
                      double cos_phase,double sin_phase);
/* Complete one submitted band and copy its interleaved uint32 RGB pairs. */
int render_gpu_read(RenderGpu *gpu,uint32_t *output);
void render_gpu_close(RenderGpu *gpu);
#endif
