#ifndef QFT_CRITICAL_DUAL_H
#define QFT_CRITICAL_DUAL_H

enum { QFT_CRITICAL_MAX_DEPTH = 16 };
#define QFT_ADMISSION_TARGET (15.0/16.0)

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

/* Absolute complex duration, held fixed through all kicks and the terminal
   lift. The dual differentiates phase at fixed seed, duration and gains. */
QftCriticalResponse qft_critical_evaluate_time(double seed_re,double seed_im,int depth,double phase,
                                               double linear,double quadratic,double tau_re,double tau_im);

/* Terminal pre-force radius minus QFT_ADMISSION_TARGET, and its right
   derivative in the common output phase, along the forced orbit. */
QftCriticalResponse qft_forced_evaluate_time(double seed_re,double seed_im,int depth,double phase,
                                             double linear,double quadratic,double tau_re,double tau_im);

#endif
