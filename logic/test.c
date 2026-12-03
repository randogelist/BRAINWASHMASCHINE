#include "qft_critical_dual.h"
#include <float.h>
#include <math.h>
#include <stdio.h>

/* Independent reference in unit homogeneous coordinates. It never uses the
   affine chart switch or derivative recurrence in the evaluator. */
static double reference(double ur, double ui, int depth, double phase, double l, double b) {
    double vr = 1, vi = 0;
    for (int step = 0; ; ++step) {
        double norm = hypot(hypot(ur,ui),hypot(vr,vi));
        ur /= norm; ui /= norm; vr /= norm; vi /= norm;
        double uv_r = ur*vr - ui*vi, uv_i = ur*vi + ui*vr;
        double vv_r = vr*vr - vi*vi, vv_i = 2*vr*vi;
        double nr = uv_r + .5*l*vv_r - .5*b*(ur*ur - ui*ui);
        double ni = uv_i + .5*l*vv_i - b*ur*ui;
        vr = vv_r - uv_r;
        vi = vv_i - uv_i;
        if (step == depth) return nr*nr + ni*ni + vr*vr + vi*vi - 1;
        ur = cos(phase)*nr - sin(phase)*ni;
        ui = sin(phase)*nr + cos(phase)*ni;
    }
}

static int check_reference(void) {
    int checked = 0;
    for (int k = 0; k < 127; ++k) {
        double re = ((43*k)%127 - 63)/22.0, im = ((37*k)%127 - 63)/19.0;
        double phase = ((41*k)%127)*.024, l = .25+(k%7)*.25, b = .25+(k%8)*.25;
        for (int n = 0; n <= 12; ++n) {
            double h = 1e-6;
            double drift = reference(re,im,n,phase,l,b);
            double dual = (reference(re,im,n,phase+h,l,b)-reference(re,im,n,phase-h,l,b))/(2*h);
            QftCriticalResponse r = qft_critical_evaluate(re,im,n,phase,l,b);
            if (!r.valid || fabs(r.drift-drift)>2e-10 || fabs(r.dual-dual)>2e-6*(1+fabs(dual))) {
                fprintf(stderr,"Reference mismatch at seed %.17g %.17g, depth %d\n",re,im,n);
                return 0;
            }
            ++checked;
        }
    }
    printf("%d orbit and phase-derivative comparisons passed\n",checked);
    return 1;
}

static int check_limits(void) {
    QftCriticalResponse pole = qft_critical_evaluate(1,0,1,.7,1,1);
    QftCriticalResponse huge = qft_critical_evaluate(DBL_MAX,DBL_MAX,0,.7,1,1);
    QftCriticalResponse fixed = qft_critical_evaluate(0,1,QFT_CRITICAL_MAX_DEPTH,0,.6,1.4);
    return pole.valid && fabs(pole.drift+.75)<1e-14 && pole.dual==0 &&
           huge.valid && fabs(huge.drift+.75)<1e-14 && huge.dual==0 &&
           fixed.valid && fabs(fixed.drift)<1e-12 &&
           !qft_critical_evaluate(1,0,1,0,0,2).valid &&
           !qft_critical_evaluate(1,0,-1,0,1,1).valid &&
           !qft_critical_evaluate(1,0,QFT_CRITICAL_MAX_DEPTH+1,0,1,1).valid &&
           !qft_critical_evaluate(0,0,0,NAN,1,1).valid &&
           !qft_critical_evaluate(0,0,0,0,1,2.1).valid;
}

int main(void) {
    if (!check_reference()) return 1;
    if (!check_limits()) { fputs("Projective or input-domain check failed\n",stderr); return 1; }
    puts("Projective poles, large seeds, gain compensation and input limits passed");
    return 0;
}
