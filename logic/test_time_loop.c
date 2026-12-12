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

/* Recover the color-labeled root from the principal argument and compare
   with an independent half-angle computed from the unwrapped test clock. */
static void check_sheet(const QftTimeLoop *l,int64_t tick,double unwrapped) {
    const double pi=0x1.921fb54442d18p+1;
    QftTimePoint p=qft_time_loop_sample(l,tick);
    double arg=p.im_offset==0. && p.re_offset<0. ? pi : atan2(p.im_offset,p.re_offset);
    double sign=p.root_sheet_swap?-1.:1.;
    double wanted=pi*unwrapped+.5*l->angle_rad;
    check(fabs(sign*cos(.5*arg)-cos(wanted))<4e-15 &&
          fabs(sign*sin(.5*arg)-sin(wanted))<4e-15,"continuous color across square-root cuts");
}

static void check_double_cover(void) {
    const double pi=0x1.921fb54442d18p+1;
    QftTimeLoop l;
    qft_time_loop_init(&l,1024,0);
    for (int direction=-1;direction<=1;direction+=2) for (int angle=-1;angle<=1;++angle) {
        qft_time_loop_set(&l,direction,.5,angle*pi,0);
        qft_time_loop_restart(&l,0);
        for (int tick=0;tick<=2048;++tick) check_sheet(&l,tick,direction*tick/1024.);
    }
    qft_time_loop_set(&l,1.,.5,0.,0);
    qft_time_loop_restart(&l,0);
    QftTimePoint start=qft_time_loop_sample(&l,0),one=qft_time_loop_sample(&l,1024);
    QftTimePoint two=qft_time_loop_sample(&l,2048);
    check(one.re_offset==start.re_offset && one.im_offset==start.im_offset &&
          one.root_sheet_swap!=start.root_sheet_swap && two.root_sheet_swap==start.root_sheet_swap,
          "one lap exchanges labels and two restore them");
    qft_time_loop_pause(&l,1,1280);
    check_sheet(&l,8192,1.25);
    qft_time_loop_set(&l,-1.,.75,0.,8192);
    qft_time_loop_pause(&l,0,8192);
    check_sheet(&l,8448,1.);
    qft_time_loop_visible(&l,0,8448);
    check_sheet(&l,16384,1.);
    qft_time_loop_visible(&l,1,16384);
    check_sheet(&l,17152,.25);
    qft_time_loop_restart(&l,17152);
    check_sheet(&l,17152,0.);
    qft_time_loop_set(&l,1.,0.,0.,17152);
    check(!qft_time_loop_sample(&l,32768).root_sheet_swap,"merged pair has no sheet color");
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
    check_double_cover();
    qft_time_loop_init_linear(&loop,1024,0);
    check(qft_time_loop_set(&loop,1.,0.,0.,0) && qft_time_loop_running(&loop),"linear clock runs without a circle");
    point(&loop,1024*17,17.,0.,0.);
    qft_time_loop_set(&loop,2.,0.,0.,1024*17);
    point(&loop,1024*18,19.,0.,0.);
    qft_time_loop_pause(&loop,1,1024*18);
    point(&loop,1024*64,19.,0.,0.);
    qft_time_loop_restart(&loop,1024*64);
    point(&loop,1024*65,0.,0.,0.);
    qft_time_loop_pause(&loop,0,1024*65);
    point(&loop,1024*66,2.,0.,0.);
    check(!qft_time_loop_set(&loop,-1.,0.,0.,1024*66),"linear time cannot run backward");
    puts("Time-loop closure, phase continuity, frame skipping and two-turn square-root colors passed.");
    return 0;
}
