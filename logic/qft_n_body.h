#ifndef QFT_N_BODY_H
#define QFT_N_BODY_H
#include "qft_five_body.h"
#include "qft_base.h"

enum { QFT_N_BODY_DENSE_SAMPLES_PER_SECOND=512, QFT_N_BODY_HISTORY=2*QFT_N_BODY_DENSE_SAMPLES_PER_SECOND };

typedef struct { QftFiveBodyPoint position; double mass; } QftNBodySource;

#ifdef __HIP_DEVICE_COMPILE__
static __attribute__((device)) inline
#else
static inline
#endif
double qft_n_body_field_potential(const QftNBodySource *sources,unsigned count,double x,double y,double softening2) {
    double potential=0.;
    for (unsigned i=0;i<count;++i) {
        double dx=x-sources[i].position.x,dy=y-sources[i].position.y;
        potential-=sources[i].mass/__builtin_sqrt(dx*dx+dy*dy+softening2);
    }
    return potential;
}

#ifdef __HIP_DEVICE_COMPILE__
static __attribute__((device)) inline
#else
static inline
#endif
double qft_n_body_herglotz(const QftNBodySource *sources,unsigned count,double x,double y,double z,double softening) {
    double offset=softening+z;
    return qft_n_body_field_potential(sources,count,x,y,offset*offset);
}

#ifndef __HIP_DEVICE_COMPILE__
typedef struct {
    uint64_t seed,index;
    unsigned count;
    double mass[QFT_N_BODY_MAX_COUNT];
    QftFiveBodyState state[QFT_N_BODY_MAX_COUNT];
    QftFiveBodyPoint acceleration[QFT_N_BODY_MAX_COUNT];
    QftFiveBodyState history[QFT_N_BODY_HISTORY][QFT_N_BODY_MAX_COUNT];
} QftNBodyOrbit;

static inline unsigned qft_n_body_sample_rate(unsigned count) {
    return count>64?QFT_N_BODY_DENSE_SAMPLES_PER_SECOND:QFT_FIVE_BODY_SAMPLES_PER_SECOND;
}

static inline unsigned qft_n_body_history_slot(unsigned count,uint64_t sample) {
    return (unsigned)(sample&(2*qft_n_body_sample_rate(count)-1));
}

static inline void qft_n_body_record(QftNBodyOrbit *orbit) {
    QftFiveBodyState *sample=orbit->history[qft_n_body_history_slot(orbit->count,orbit->index)];
    for (unsigned i=0;i<orbit->count;++i) sample[i]=orbit->state[i];
}

/* Retain two model seconds of history. Large systems record equally spaced
   samples more often to spread the same fixed integration steps across frames. */
static inline int qft_n_body_seek(QftNBodyOrbit *orbit,uint64_t seed,unsigned count,double time,double trail_time) {
    unsigned rate=qft_n_body_sample_rate(count),history=2*rate;
    double sample=time*rate;
    if (!count || count>QFT_N_BODY_MAX_COUNT || !(sample>=0. && sample<0x1p63) ||
        !(trail_time>=0. && trail_time*rate<history-2)) return 0;
    uint64_t upper=(uint64_t)sample+1;
    uint64_t earliest=(uint64_t)(fmax(0.,time-trail_time)*rate);
    if (orbit->seed!=seed || orbit->count!=count ||
        (orbit->index>=history && earliest<=orbit->index-history)) {
        orbit->index=0;
        orbit->seed=seed;
        orbit->count=count;
        qft_n_body_seed(count,seed,orbit->mass,orbit->state);
        qft_n_body_acceleration(count,orbit->mass,orbit->state,orbit->acceleration);
        qft_n_body_record(orbit);
    }

    const unsigned steps=(unsigned)(1./(QFT_FIVE_BODY_STEP*rate));
    while (orbit->index<upper) {
        for (unsigned i=0;i<steps;++i)
            qft_n_body_step(count,orbit->mass,orbit->state,orbit->acceleration,QFT_FIVE_BODY_STEP);
        ++orbit->index;
        qft_n_body_record(orbit);
    }
    return 1;
}

/* Read within the retained trail after seeking through its upper sample. */
static inline QftFiveBodyPoint qft_n_body_position(const QftNBodyOrbit *orbit,unsigned body,double time) {
    double sample=fmax(0.,time)*qft_n_body_sample_rate(orbit->count);
    uint64_t lower=(uint64_t)sample;
    double fraction=sample-(double)lower;
    QftFiveBodyPoint a=orbit->history[qft_n_body_history_slot(orbit->count,lower)][body].position;
    QftFiveBodyPoint b=orbit->history[qft_n_body_history_slot(orbit->count,lower+1)][body].position;
    return (QftFiveBodyPoint){a.x+fraction*(b.x-a.x),a.y+fraction*(b.y-a.y)};
}

static inline QftFiveBodyPoint qft_n_body_velocity(const QftNBodyOrbit *orbit,unsigned body,double time) {
    double sample=time*qft_n_body_sample_rate(orbit->count);
    uint64_t lower=(uint64_t)sample;
    double fraction=sample-(double)lower;
    QftFiveBodyPoint a=orbit->history[qft_n_body_history_slot(orbit->count,lower)][body].velocity;
    QftFiveBodyPoint b=orbit->history[qft_n_body_history_slot(orbit->count,lower+1)][body].velocity;
    return (QftFiveBodyPoint){a.x+fraction*(b.x-a.x),a.y+fraction*(b.y-a.y)};
}
#endif
#endif
