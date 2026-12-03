#include "qft_batch.h"
#include "qft_orbit_internal.h"

void qft_critical_evaluate_batch(const QftSeed *restrict seeds, size_t count,
                                 int depth, double phase, double linear,
                                 double quadratic, QftCriticalResponse *restrict out) {
    const QftCriticalResponse invalid = {0,0,0};
    if (!count) return;
    if (!qft_parameters_valid(depth,phase,linear,quadratic)) {
        for (size_t i=0; i<count; ++i) out[i]=invalid;
        return;
    }
    Pair rotation = {cos(phase),sin(phase)};
    Orbit tile[QFT_BATCH_TILE];
    while (count) {
        size_t used = count<QFT_BATCH_TILE ? count : QFT_BATCH_TILE;
        for (size_t i=0; i<used; ++i)
            tile[i]=initial_orbit(seeds[i].re,seeds[i].im);

        /* Keep the live orbits in one small working set for their entire
           depth. Each inner iteration advances an independent seed. */
        for (int step=0; step<depth; ++step) {
            for (size_t i=0; i<used; ++i) {
                if (tile[i].inverted<0) continue;
                Lift h=orbit_lift(tile[i],linear,quadratic);
                if (valid_lift(h)) tile[i]=advance_orbit(h,rotation);
                else tile[i].inverted=-1;
            }
        }
        for (size_t i=0; i<used; ++i) {
            if (tile[i].inverted<0) {out[i]=invalid; continue;}
            Lift h=orbit_lift(tile[i],linear,quadratic);
            out[i]=valid_lift(h)?orbit_response(tile[i],h):invalid;
        }
        seeds+=used; out+=used; count-=used;
    }
}
