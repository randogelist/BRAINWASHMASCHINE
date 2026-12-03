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
