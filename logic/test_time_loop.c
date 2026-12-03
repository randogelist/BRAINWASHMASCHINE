#include "qft_time_loop.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static void check(int ok,const char *name) {
    if (!ok) { fprintf(stderr,"time loop: %s\n",name);exit(1); }
}
static void point(QftTimeLoop *l,int64_t t,double turn,double x,double y) {
    QftTimePoint p=qft_time_loop_sample(l,t);
    check(p.turn==turn && p.re_offset==x && p.im_offset==y,"exact phase and cardinal coordinates");
}

int main(void) {
    const double pi=0x1.921fb54442d18p+1;
    QftTimeLoop loop;
    qft_time_loop_init(&loop,1024,0);
    point(&loop,1000000000,0.,0.,0.);
    check(qft_time_loop_set(&loop,.25,.5,0.,0),"valid input");
    point(&loop,0,0.,.5,0.);point(&loop,1024,.25,0.,.5);
    point(&loop,2048,.5,-.5,0.);point(&loop,3072,.75,0.,-.5);
    point(&loop,4096,0.,.5,0.);
    QftTimePoint sparse=qft_time_loop_sample(&loop,1234567);
    for (int i=0;i<1234567;i+=311) (void)qft_time_loop_sample(&loop,i);
    QftTimePoint dense=qft_time_loop_sample(&loop,1234567);
    check(dense.turn==sparse.turn && dense.re_offset==sparse.re_offset &&
          dense.im_offset==sparse.im_offset,"dropped-frame independence");
    qft_time_loop_set(&loop,0.,.5,0.,1024);
    point(&loop,4000,.25,0.,.5);
    qft_time_loop_set(&loop,-.25,.5,0.,4096);
    point(&loop,4096,.25,0.,.5);point(&loop,5120,0.,.5,0.);
    point(&loop,6144,.75,0.,-.5);
    qft_time_loop_pause(&loop,1,6144);
    point(&loop,8192,.75,0.,-.5);
    qft_time_loop_set(&loop,1.,.5,pi*.5,8192);
    point(&loop,8192,.75,.5,0.);
    qft_time_loop_restart(&loop,8192);
    point(&loop,9216,0.,0.,.5);
    qft_time_loop_pause(&loop,0,9216);
    point(&loop,9472,.25,-.5,0.);
    qft_time_loop_visible(&loop,0,9472);
    point(&loop,9900,.25,-.5,0.);
    qft_time_loop_visible(&loop,1,10000);
    point(&loop,10256,.5,0.,-.5);
    qft_time_loop_set(&loop,1.,0.,pi*.5,10256);
    point(&loop,11000,.5,0.,0.);
    check(!qft_time_loop_set(&loop,NAN,.5,0.,11000),"invalid frequency rejected");
    qft_time_loop_set(&loop,1.,1.,0.,11000);
    qft_time_loop_restart(&loop,11000);
    for (int i=0;i<1024;i++) {
        QftTimePoint p=qft_time_loop_sample(&loop,11000+i);
        double a=2.*pi*p.turn;
        check(fabs(p.re_offset-cos(a))<8e-16 && fabs(p.im_offset-sin(a))<8e-16,
              "binary64 reference across all quadrants");
    }
    puts("Time-loop closure, cardinal angles, zero frequency, reversal, phase continuity and frame skipping passed.");
    return 0;
}
