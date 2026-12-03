#ifndef QFT_BENCH_PROFILE_H
#define QFT_BENCH_PROFILE_H

#include "qft_critical_dual.h"
#include <stdint.h>

typedef struct {
    uint64_t kicks;          /* Completed state transitions; zero for depth zero. */
    uint64_t inverse_kicks;  /* Transitions whose output uses the reciprocal chart. */
    uint64_t chart_switches; /* Transitions with different input and output charts. */
} QftWork;

/* Compile qft_critical_dual.c with QFT_BENCH_PROFILE for this entry point.
   Supply a non-null accumulator, initialized to zero once per workload.
   If a lift is undefined, earlier completed transitions still count. */
QftCriticalResponse qft_critical_profile(double seed_re, double seed_im,
                                         int depth, double phase,
                                         double linear, double quadratic,
                                         QftWork *work);

#endif
