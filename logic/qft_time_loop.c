#include "qft_time_loop.h"

static const double tau=0x1.921fb54442d18p+2;
static double wrap(double x) {
    if (x>=0x1p52 || x<=-0x1p52) return 0.;
    double f=x-(int64_t)x;
    if (f<0.) f+=1.;
    return f<1. ? f : 0.;
}

int qft_time_loop_running(const QftTimeLoop *l) {
    return l->visible && !l->paused && (l->linear || l->radius!=0.) && l->frequency_hz!=0.;
}

/* Count whole turns modulo two using the same fractional rounding as wrap. */
static unsigned lap_parity(double x,double wrapped) {
    if (x>=0x1p53 || x<=-0x1p53) return 0;
    int64_t n=(int64_t)x;
    if (x<(double)n && wrapped!=0.) --n;
    return (unsigned)((uint64_t)n & 1u);
}

static double turn_at(const QftTimeLoop *l,int64_t now,unsigned *parity) {
    *parity=l->anchor_lap_parity;
    if (!qft_time_loop_running(l) || now<=l->anchor_tick) return l->anchor_turn;
    int64_t elapsed=now-l->anchor_tick;
    double whole=(double)(elapsed/l->ticks_per_second)*l->frequency_hz;
    double fraction=(double)(elapsed%l->ticks_per_second)/(double)l->ticks_per_second;
    if (l->linear) return l->anchor_turn+whole+fraction*l->frequency_hz;
    double remainder=wrap(whole);
    double partial=l->anchor_turn+remainder+fraction*l->frequency_hz;
    double turn=wrap(partial);
    *parity^=lap_parity(whole,remainder)^lap_parity(partial,turn);
    return turn;
}

/* Preserve the current phase only at a change of clock law, independently
   of the number of frames presented between two settings changes. */
static void anchor(QftTimeLoop *l,int64_t now) {
    l->anchor_turn=turn_at(l,now,&l->anchor_lap_parity);
    l->anchor_tick=now;
}

void qft_time_loop_init(QftTimeLoop *l,int64_t hz,int64_t now) {
    *l=(QftTimeLoop){.ticks_per_second=hz,.anchor_tick=now,.frequency_hz=.125,.visible=1};
}

void qft_time_loop_init_linear(QftTimeLoop *l,int64_t hz,int64_t now) {
    qft_time_loop_init(l,hz,now);
    l->linear=1;
    l->frequency_hz=0.;
}

int qft_time_loop_set(QftTimeLoop *l,double hz,double radius,double angle,int64_t now) {
    if (!(hz>=(l->linear?0.:-2.) && hz<=2. && radius>=0. && radius<=1. && angle>=-tau*.5 && angle<=tau*.5))
        return 0;
    if (hz!=l->frequency_hz || (radius==0.)!=(l->radius==0.)) anchor(l,now);
    l->frequency_hz=hz;l->radius=radius;l->angle_rad=angle;
    return 1;
}

void qft_time_loop_pause(QftTimeLoop *l,int pause,int64_t now) {
    if (l->paused!=!!pause) { anchor(l,now);l->paused=!!pause; }
}

void qft_time_loop_visible(QftTimeLoop *l,int visible,int64_t now) {
    if (l->visible!=!!visible) { anchor(l,now);l->visible=!!visible; }
}

void qft_time_loop_restart(QftTimeLoop *l,int64_t now) {
    l->anchor_tick=now;l->anchor_turn=0.;l->anchor_lap_parity=0;
}

QftTimePoint qft_time_loop_sample(const QftTimeLoop *l,int64_t now) {
    unsigned parity;
    QftTimePoint p={.turn=turn_at(l,now,&parity)};
    if (l->linear || l->radius==0.) return p;
    double phase=p.turn+l->angle_rad/tau;
    double t=wrap(phase);
    /* The principal square root takes +i on the negative real ray. */
    p.root_sheet_swap=parity^lap_parity(phase,t)^(t>.5);
    unsigned quadrant=(unsigned)(4.*t+.5);
    double x=(t-.25*quadrant)*tau, xx=x*x;
    /* On [-pi/4,pi/4], the next sine and cosine terms are below 9e-20.
       At x=0 both cardinal coordinates are exactly representable. */
    double s=1./355687428096000.,c=-1./6402373705728000.;
    s=-1./1307674368000.+xx*s; c=1./20922789888000.+xx*c;
    s=1./6227020800.+xx*s; c=-1./87178291200.+xx*c;
    s=-1./39916800.+xx*s; c=1./479001600.+xx*c;
    s=1./362880.+xx*s; c=-1./3628800.+xx*c;
    s=-1./5040.+xx*s; c=1./40320.+xx*c;
    s=1./120.+xx*s; c=-1./720.+xx*c;
    s=x*(1.+xx*(-1./6.+xx*s)); c=1.+xx*(-.5+xx*(1./24.+xx*c));
    switch (quadrant%4) {
    case 0:p.re_offset=l->radius*c; p.im_offset=l->radius*s; break;
    case 1:p.re_offset=-l->radius*s;p.im_offset=l->radius*c; break;
    case 2:p.re_offset=-l->radius*c;p.im_offset=-l->radius*s;break;
    default:p.re_offset=l->radius*s;p.im_offset=-l->radius*c;break;
    }
    return p;
}
