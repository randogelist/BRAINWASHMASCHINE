#include "qft_critical_dual.h"
#include "qft_batch.h"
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

static int close_to(double actual, double expected, double tolerance) {
    return isfinite(actual) && isfinite(expected) &&
           fabs(actual-expected) <= tolerance*(1+fabs(expected));
}

static int check_batch_orbits(void) {
    enum { COUNT=257 };
    QftSeed seeds[COUNT];
    QftCriticalResponse out[COUNT+2];
    const size_t lengths[]={1, 7, 31, 32, 33, COUNT};
    const int depths[]={0, 3, QFT_CRITICAL_MAX_DEPTH};
    const double phase=.31, l=.75, b=1.25, h=1e-8;
    for (int i=0; i<COUNT; ++i)
        seeds[i]=(QftSeed){((i*19)%53-26)/11., ((i*7)%29-14)/6.};

    qft_critical_evaluate_batch(NULL,0,0,0,1,1,NULL);
    for (size_t d=0; d<sizeof depths/sizeof depths[0]; ++d) {
        int n=depths[d];
        for (size_t k=0; k<sizeof lengths/sizeof lengths[0]; ++k) {
            size_t count=lengths[k];
            for (size_t i=0; i<count+2; ++i) out[i]=(QftCriticalResponse){0,0,-1};
            qft_critical_evaluate_batch(seeds,count,n,phase,l,b,out+1);
            if (out[0].valid!=-1 || out[count+1].valid!=-1) {
                fprintf(stderr,"Batch wrote outside a %zu-seed output buffer\n",count);
                return 0;
            }
            for (size_t i=0; i<count; ++i) {
                double x=seeds[i].re, y=seeds[i].im;
                double drift=reference(x,y,n,phase,l,b);
                double dual=(reference(x,y,n,phase+h,l,b)-reference(x,y,n,phase-h,l,b))/(2*h);
                QftCriticalResponse scalar=qft_critical_evaluate(x,y,n,phase,l,b);
                QftCriticalResponse r=out[i+1];
                if (!r.valid || !scalar.valid || !close_to(r.drift,scalar.drift,2e-12) ||
                    !close_to(r.dual,scalar.dual,2e-11) || !close_to(r.drift,drift,2e-10) ||
                    !close_to(r.dual,dual,2e-6)) {
                    fprintf(stderr,"Batch mismatch at seed %zu of %zu, depth %d\n",i,count,n);
                    return 0;
                }
            }
        }
    }
    return 1;
}

static int check_batch_limits(void) {
    const QftSeed seeds[]={{0,0}, {1,0}, {1,1}, {NAN,0}, {DBL_MAX,DBL_MAX},
                           {0,INFINITY}, {DBL_TRUE_MIN,-DBL_TRUE_MIN}, {0,1}};
    enum { COUNT=sizeof seeds/sizeof seeds[0] };
    QftCriticalResponse out[COUNT];
    /* With unit gains the finite pole has an image; with gains (0,2)
       the lift vanishes there. Neighbouring lanes must still finish. */
    for (int singular=0; singular<=1; ++singular) {
        double l=singular?0:1, b=singular?2:1;
        qft_critical_evaluate_batch(seeds,COUNT,1,.7,l,b,out);
        for (int i=0; i<COUNT; ++i) {
            int valid=i!=3 && i!=5 && !(singular && i==1);
            QftCriticalResponse scalar=qft_critical_evaluate(seeds[i].re,seeds[i].im,1,.7,l,b);
            if (out[i].valid!=valid || out[i].valid!=scalar.valid ||
                (valid && (!close_to(out[i].drift,scalar.drift,2e-12) ||
                           !close_to(out[i].dual,scalar.dual,2e-11)))) return 0;
        }
    }
    const struct { int depth; double phase,l,b; } bad[]={
        {-1,0,1,1}, {QFT_CRITICAL_MAX_DEPTH+1,0,1,1}, {1,NAN,1,1},
        {4,.31,INFINITY,.5}, {0,1,1,-.01}, {3,0,NAN,1}
    };
    for (size_t k=0; k<sizeof bad/sizeof bad[0]; ++k) {
        for (int i=0; i<COUNT; ++i) out[i].valid=1;
        qft_critical_evaluate_batch(seeds,COUNT,bad[k].depth,bad[k].phase,bad[k].l,bad[k].b,out);
        for (int i=0; i<COUNT; ++i) if (out[i].valid) return 0;
    }
    return 1;
}

int main(void) {
    if (!check_reference()) return 1;
    if (!check_limits()) { fputs("Projective or input-domain check failed\n",stderr); return 1; }
    puts("Projective poles, large seeds, gain compensation and input limits passed");
    if (!check_batch_orbits()) return 1;
    if (!check_batch_limits()) { fputs("Batch input-domain check failed\n",stderr); return 1; }
    puts("Batch oracle, partial blocks, output bounds and mixed singular seeds passed");
    return 0;
}
