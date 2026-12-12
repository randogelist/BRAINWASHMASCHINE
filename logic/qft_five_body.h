#ifndef QFT_FIVE_BODY_H
#define QFT_FIVE_BODY_H

enum { QFT_FIVE_BODY_COUNT=5, QFT_FIVE_BODY_SECONDS=16, QFT_FIVE_BODY_SAMPLES_PER_SECOND=128,
       QFT_FIVE_BODY_SAMPLES=QFT_FIVE_BODY_SECONDS*QFT_FIVE_BODY_SAMPLES_PER_SECOND+1 };
#define QFT_FIVE_BODY_SOFTENING 0.125
#define QFT_FIVE_BODY_STEP 0x1p-11

typedef struct { double x,y; } QftFiveBodyPoint;
typedef struct { QftFiveBodyPoint position,velocity; } QftFiveBodyState;

#ifdef __HIP_DEVICE_COMPILE__
static __attribute__((device)) inline
#else
static inline
#endif
double qft_five_body_surface_density(double mass,double radius2) {
    // Line-of-sight projection of the spherical Plummer density.
    const double eps2=QFT_FIVE_BODY_SOFTENING*QFT_FIVE_BODY_SOFTENING;
    const double pi=0x1.921fb54442d18p+1;
    double d=radius2+eps2;
    return (mass*(eps2/pi))/(d*d);
}

#ifndef __HIP_DEVICE_COMPILE__
#include <math.h>
#include "qft_seed.h"

typedef struct {
    double mass[QFT_FIVE_BODY_COUNT];
    QftFiveBodyState sample[QFT_FIVE_BODY_SAMPLES][QFT_FIVE_BODY_COUNT];
} QftFiveBodyOrbit;

static inline double qft_n_body_potential(unsigned count,const double *mass,const QftFiveBodyState *state) {
    double energy=0.;
    const double eps2=QFT_FIVE_BODY_SOFTENING*QFT_FIVE_BODY_SOFTENING;
    for (unsigned i=0;i<count;++i) for (unsigned j=i+1;j<count;++j) {
        double x=state[j].position.x-state[i].position.x;
        double y=state[j].position.y-state[i].position.y;
        energy-=mass[i]*mass[j]/sqrt(x*x+y*y+eps2);
    }
    return energy;
}

static inline double qft_n_body_kinetic(unsigned count,const double *mass,const QftFiveBodyState *state) {
    double energy=0.;
    for (unsigned i=0;i<count;++i) {
        QftFiveBodyPoint v=state[i].velocity;
        energy+=.5*mass[i]*(v.x*v.x+v.y*v.y);
    }
    return energy;
}

static inline void qft_n_body_seed(unsigned count,uint64_t seed,double *mass,QftFiveBodyState *state) {
    const double full_turn=0x1.921fb54442d18p+2;
    const double mass_scale=(double)QFT_FIVE_BODY_COUNT/count;
    double total=0.;
    QftFiveBodyPoint center={0.,0.},momentum={0.,0.};
    for (unsigned i=0;i<count;++i) {
        mass[i]=(.65+.70*qft_seed_unit(&seed))*mass_scale;
        double angle=full_turn*(i+.1+.8*qft_seed_unit(&seed))/count;
        double c=cos(angle),s=sin(angle);
        double radius=.85+1.15*qft_seed_unit(&seed);
        double tangent=.40+.95*qft_seed_unit(&seed),radial=.36*qft_seed_signed(&seed);
        state[i]=(QftFiveBodyState){{radius*c,radius*s},{radial*c-tangent*s,radial*s+tangent*c}};
        total+=mass[i];
        center.x+=mass[i]*state[i].position.x;
        center.y+=mass[i]*state[i].position.y;
        momentum.x+=mass[i]*state[i].velocity.x;
        momentum.y+=mass[i]*state[i].velocity.y;
    }
    if (count==1) {
        state[0]=(QftFiveBodyState){0};
        return;
    }
    center.x/=total;center.y/=total;
    momentum.x/=total;momentum.y/=total;
    for (unsigned i=0;i<count;++i) {
        state[i].position.x-=center.x;state[i].position.y-=center.y;
        state[i].velocity.x-=momentum.x;state[i].velocity.y-=momentum.y;
    }
    /* Use the same softened energy as the solver. Start slightly below
       the virial ratio, with zero total momentum. */
    double scale=sqrt(-.44*qft_n_body_potential(count,mass,state)/qft_n_body_kinetic(count,mass,state));
    for (unsigned i=0;i<count;++i) {
        state[i].velocity.x*=scale;state[i].velocity.y*=scale;
    }
}

static inline void qft_n_body_acceleration(unsigned count,const double *mass,const QftFiveBodyState *state,QftFiveBodyPoint *acc) {
    const double eps2=QFT_FIVE_BODY_SOFTENING*QFT_FIVE_BODY_SOFTENING;
    for (unsigned i=0;i<count;++i) acc[i]=(QftFiveBodyPoint){0.,0.};
    for (unsigned i=0;i<count;++i) for (unsigned j=i+1;j<count;++j) {
        double dx=state[j].position.x-state[i].position.x;
        double dy=state[j].position.y-state[i].position.y;
        double r2=dx*dx+dy*dy+eps2,scale=1./(r2*sqrt(r2));
        double ax=dx*scale,ay=dy*scale;
        acc[i].x+=mass[j]*ax;acc[i].y+=mass[j]*ay;
        acc[j].x-=mass[i]*ax;acc[j].y-=mass[i]*ay;
    }
}

/* Velocity Verlet with one new pair-force evaluation per time step. */
static inline void qft_n_body_step(unsigned count,const double *mass,QftFiveBodyState *state,QftFiveBodyPoint *acc,double dt) {
    double half_dt=.5*dt;
    for (unsigned i=0;i<count;++i) {
        state[i].velocity.x+=half_dt*acc[i].x;state[i].velocity.y+=half_dt*acc[i].y;
        state[i].position.x+=dt*state[i].velocity.x;state[i].position.y+=dt*state[i].velocity.y;
    }
    qft_n_body_acceleration(count,mass,state,acc);
    for (unsigned i=0;i<count;++i) {
        state[i].velocity.x+=half_dt*acc[i].x;state[i].velocity.y+=half_dt*acc[i].y;
    }
}

static inline double qft_five_body_potential(const double *mass,const QftFiveBodyState *state) {
    return qft_n_body_potential(QFT_FIVE_BODY_COUNT,mass,state);
}

static inline double qft_five_body_kinetic(const double *mass,const QftFiveBodyState *state) {
    return qft_n_body_kinetic(QFT_FIVE_BODY_COUNT,mass,state);
}

static inline void qft_five_body_seed(uint64_t seed,double *mass,QftFiveBodyState *state) {
    qft_n_body_seed(QFT_FIVE_BODY_COUNT,seed,mass,state);
}

static inline void qft_five_body_acceleration(const double *mass,const QftFiveBodyState *state,QftFiveBodyPoint *acc) {
    qft_n_body_acceleration(QFT_FIVE_BODY_COUNT,mass,state,acc);
}

static inline void qft_five_body_step(const double *mass,QftFiveBodyState *state,QftFiveBodyPoint *acc,double dt) {
    qft_n_body_step(QFT_FIVE_BODY_COUNT,mass,state,acc,dt);
}

static inline void qft_five_body_simulate(uint64_t seed,QftFiveBodyOrbit *orbit) {
    QftFiveBodyState state[QFT_FIVE_BODY_COUNT];
    QftFiveBodyPoint acc[QFT_FIVE_BODY_COUNT];
    const unsigned steps_per_sample=(unsigned)(1./(QFT_FIVE_BODY_STEP*QFT_FIVE_BODY_SAMPLES_PER_SECOND));
    qft_five_body_seed(seed,orbit->mass,state);
    qft_five_body_acceleration(orbit->mass,state,acc);
    for (unsigned k=0;k<QFT_FIVE_BODY_SAMPLES;++k) {
        if (k) for (unsigned substep=0;substep<steps_per_sample;++substep)
            qft_five_body_step(orbit->mass,state,acc,QFT_FIVE_BODY_STEP);
        for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) orbit->sample[k][i]=state[i];
    }
}


/* Two adjacent samples support continuous playback with fixed memory.
   Skipped frames do not skip integration steps. Resetting a cursor replays
   the same fixed-step arithmetic from the exact initial seed. */
typedef struct {
    uint64_t seed,index;
    int initialized;
    double mass[QFT_FIVE_BODY_COUNT];
    QftFiveBodyState lower[QFT_FIVE_BODY_COUNT],upper[QFT_FIVE_BODY_COUNT];
    QftFiveBodyPoint acceleration[QFT_FIVE_BODY_COUNT];
} QftFiveBodyCursor;

static inline void qft_five_body_next_sample(QftFiveBodyCursor *cursor) {
    const unsigned steps=(unsigned)(1./(QFT_FIVE_BODY_STEP*QFT_FIVE_BODY_SAMPLES_PER_SECOND));
    for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) cursor->lower[i]=cursor->upper[i];
    for (unsigned i=0;i<steps;++i)
        qft_five_body_step(cursor->mass,cursor->upper,cursor->acceleration,QFT_FIVE_BODY_STEP);
}

static inline int qft_five_body_sample(QftFiveBodyCursor *cursor,uint64_t seed,double time,QftFiveBodyPoint *points) {
    double sample=time*QFT_FIVE_BODY_SAMPLES_PER_SECOND;
    if (!(sample>=0. && sample<0x1p64)) return 0;
    uint64_t index=(uint64_t)sample;
    if (!cursor->initialized || seed!=cursor->seed || index<cursor->index) {
        cursor->seed=seed;
        cursor->index=0;
        cursor->initialized=1;
        qft_five_body_seed(seed,cursor->mass,cursor->upper);
        qft_five_body_acceleration(cursor->mass,cursor->upper,cursor->acceleration);
        qft_five_body_next_sample(cursor);
    }
    while (cursor->index<index) {
        qft_five_body_next_sample(cursor);
        ++cursor->index;
    }
    double fraction=sample-(double)index;
    for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) {
        QftFiveBodyPoint a=cursor->lower[i].position,b=cursor->upper[i].position;
        points[i]=(QftFiveBodyPoint){a.x+fraction*(b.x-a.x),a.y+fraction*(b.y-a.y)};
    }
    return 1;
}

/* Interpolate the displayed position between adjacent stored states.
   This does not feed back into the fixed-step simulation. */
static inline QftFiveBodyPoint qft_five_body_position(const QftFiveBodyOrbit *orbit,unsigned body,double time) {
    if (!(time>0.)) return orbit->sample[0][body].position;
    if (time>=QFT_FIVE_BODY_SECONDS) return orbit->sample[QFT_FIVE_BODY_SAMPLES-1][body].position;
    double position=time*QFT_FIVE_BODY_SAMPLES_PER_SECOND;
    unsigned k=(unsigned)position;
    double t=position-k;
    QftFiveBodyPoint a=orbit->sample[k][body].position,b=orbit->sample[k+1][body].position;
    return (QftFiveBodyPoint){a.x+t*(b.x-a.x),a.y+t*(b.y-a.y)};
}
#endif
#endif
