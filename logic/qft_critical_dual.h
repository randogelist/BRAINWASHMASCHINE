#ifndef QFT_CRITICAL_DUAL_H
#define QFT_CRITICAL_DUAL_H

enum { QFT_CRITICAL_MAX_DEPTH = 16 };

typedef struct {
    double drift;
    double dual;
    int valid;
} QftCriticalResponse;

/* Use a finite seed, depth 0..16, a finite phase in radians and gains in
   [0,2]. The phase derivative holds the seed fixed and varies the same
   output phase at every kick. Read drift and dual only when valid is 1. */
QftCriticalResponse qft_critical_evaluate(double seed_re, double seed_im,
                                           int depth, double phase,
                                           double linear, double quadratic);

#endif
