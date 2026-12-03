#include "qft_orbit_internal.h"
#ifdef QFT_BENCH_PROFILE
#include "bench_profile.h"
QftCriticalResponse qft_critical_profile(double seed_re, double seed_im,
                                         int depth, double phase,
                                         double linear, double quadratic,
                                         QftWork *work) {
#else
QftCriticalResponse qft_critical_evaluate(double seed_re, double seed_im,
                                          int depth, double phase,
                                          double linear, double quadratic) {
#endif
    const QftCriticalResponse invalid = {0,0,0};
    if (!qft_parameters_valid(depth,phase,linear,quadratic)) return invalid;
    Orbit o=initial_orbit(seed_re,seed_im);
    if (o.inverted<0) return invalid;
    const Pair rotation={cos(phase),sin(phase)};
    for (int step=0; ; ++step) {
        Lift h=orbit_lift(o,linear,quadratic);
        if (!valid_lift(h)) return invalid;
        if (step==depth) return orbit_response(o,h);
#ifdef QFT_BENCH_PROFILE
        int prior_inverted=o.inverted;
#endif
        o=advance_orbit(h,rotation);
#ifdef QFT_BENCH_PROFILE
        ++work->kicks;
        work->inverse_kicks+=o.inverted;
        work->chart_switches+=o.inverted!=prior_inverted;
#endif
    }
}

#ifndef QFT_BENCH_PROFILE
QftCriticalResponse qft_critical_evaluate_time(double seed_re,double seed_im,int depth,double phase,
                                               double linear,double quadratic,double tau_re,double tau_im) {
    if (tau_re==1. && tau_im==0.)
        return qft_critical_evaluate(seed_re,seed_im,depth,phase,linear,quadratic);
    if (!qft_parameters_valid(depth,phase,linear,quadratic) || !isfinite(tau_re) || !isfinite(tau_im))
        return (QftCriticalResponse){0.,0.,0};
    Orbit o=initial_orbit(seed_re,seed_im);
    if (o.inverted<0) return (QftCriticalResponse){0.,0.,0};
    return orbit_time_evaluate(o,depth,(Pair){cos(phase),sin(phase)},linear,quadratic,(Pair){tau_re,tau_im});
}

QftCriticalResponse qft_forced_evaluate_time(double seed_re,double seed_im,int depth,double phase,
                                             double linear,double quadratic,double tau_re,double tau_im) {
    if (!qft_parameters_valid(depth,phase,linear,quadratic) || !isfinite(tau_re) || !isfinite(tau_im))
        return (QftCriticalResponse){0.,0.,0};
    Orbit o=initial_orbit(seed_re,seed_im);
    if (o.inverted<0) return (QftCriticalResponse){0.,0.,0};
    return orbit_forced_evaluate(o,depth,(Pair){cos(phase),sin(phase)},linear,quadratic,(Pair){tau_re,tau_im});
}
#endif
