#ifndef BENCH_HIP_H
#define BENCH_HIP_H
#include <stdint.h>
#include "../logic/qft_base.h"

typedef struct RenderGpu RenderGpu;
typedef struct {
    unsigned depth;
    double phase,linear_gain,quadratic_gain,dual_gain,hue,exposure;
    unsigned view;
    /* Complex offset from the original unit kick duration. */
    double time_re_offset,time_im_offset;
    /* A zero-initialized settings record uses the original critical-dual base. */
    unsigned base_fractal;
    /* Slot 3 identifies the continuously followed central sheet on the time loop. */
    unsigned root_sheet_swap;
    /* Linked twist horizontal shear reversal strength, within [0,1]. */
    double shear_reversal;
    uint64_t seed;
    double phase_twist,seed_bend,squeeze,pulse_strength;
    double simulation_time; /* Nonnegative model time for continuous playback. */
    double driver_lag,kick_separation,kick_balance;
    unsigned body_count;
    unsigned legacy_zg; /* Replay pre-parameter generator marks with their original camera. */
} QftVisualSettings;
/* Exclusive host QPC intervals for queue submission, stream wait and staging
   memcpy. HIP dispatch and copy-event spans overlap these host intervals.
   The copy span includes driver scheduling between stream markers. An
   unavailable or invalid device span is NAN; the frame is still usable. */
typedef struct {
    double submit_ms,wait_ms,host_copy_ms,dispatch_ms,readback_span_ms;
    /* Host validation and preparation of the kernel arguments before submission. */
    double prepare_ms;
} QftGpuTiming;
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
/* Complete one top-down 0x00RRGGBB frame in the selected model's view (0..2). */
int render_gpu_live(RenderGpu *gpu,unsigned width,unsigned height,
                    const QftVisualSettings *settings,uint32_t *rgb);
int render_gpu_live_timed(RenderGpu *gpu,unsigned width,unsigned height,
                          const QftVisualSettings *settings,uint32_t *rgb,QftGpuTiming *timing);
/* Benchmark reference: solve every McMullen pixel independently. */
int render_gpu_mcmullen_reference(RenderGpu *gpu,unsigned width,unsigned height,
                                  const QftVisualSettings *settings,uint32_t *rgb,QftGpuTiming *timing);
/* Independent GPU evaluation for tested candidates, including serial carry arithmetic. */
int render_gpu_candidate_reference(RenderGpu *gpu,unsigned width,unsigned height,
                                   const QftVisualSettings *settings,uint32_t *rgb,QftGpuTiming *timing);
/* Check the oscillator's raw detector outputs on HIP against the CPU. */
int render_gpu_check_rho(RenderGpu *gpu);
void render_gpu_close(RenderGpu *gpu);
#endif
