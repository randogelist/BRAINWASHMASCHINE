#ifndef QFT_LIVE_CONTROLS_H
#define QFT_LIVE_CONTROLS_H
#include <stddef.h>

enum { DEPTH, PHASE, DUAL_GAIN, LINEAR_GAIN, QUADRATIC_GAIN, HUE, EXPOSURE,
       FIELD_KNOBS, TIME_FREQUENCY=FIELD_KNOBS, TIME_RADIUS, TIME_ANGLE, SHEAR_REVERSAL, PHASE_TWIST, SEED_BEND, SQUEEZE, PULSE_STRENGTH,
       DRIVER_LAG, KICK_SEPARATION, KICK_BALANCE, BODY_COUNT, KNOBS };
typedef struct {
    int id;
    const char *name;
    double lo, hi, value;
} Knob;
typedef struct {
    int index;
    double from, to;
} Target;
typedef struct {
    char name[41];
    int count, primary;
    Target targets[KNOBS];
    double position, readback;
} Binding;
extern Knob knobs[KNOBS];
extern Binding bindings[KNOBS];
double qft_position(int index);
void qft_move(int index, double fraction);
/* Returns 1 on success. "set" validates the full batch before applying it. */
int qft_control_command(char *body, char *error, size_t capacity);
#endif
