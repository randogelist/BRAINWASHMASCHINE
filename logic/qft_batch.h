#ifndef QFT_BATCH_H
#define QFT_BATCH_H
#include "qft_critical_dual.h"
#include <stddef.h>

#ifndef QFT_BATCH_TILE
#define QFT_BATCH_TILE 32
#endif
#if QFT_BATCH_TILE < 1 || QFT_BATCH_TILE > 256
#error "QFT_BATCH_TILE must be between 1 and 256"
#endif

typedef struct { double re, im; } QftSeed;

/* Seeds and output are disjoint arrays of count elements in the same order.
   At count zero either pointer may be null. Invalid shared parameters produce
   invalid outputs for every seed; an undefined seed only affects its slot. */
void qft_critical_evaluate_batch(const QftSeed *seeds, size_t count,
                                 int depth, double phase, double linear,
                                 double quadratic, QftCriticalResponse *out);
#endif
