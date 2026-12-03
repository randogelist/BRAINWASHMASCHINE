#ifndef INSPECTOR_MODEL_H
#define INSPECTOR_MODEL_H

#include "qft_live_controls.h"
#include "qft_regime.h"

enum { INSPECTOR_TICKS = 1 << 20 };

typedef struct {
    QftRegime regime;
    int knob;
    int zero_band;
} InspectorRail;

void inspector_init(InspectorRail *rail, int knob);
/* Restore a saved continuous cursor value, octave and mode after validating its domain. */
int inspector_restore(InspectorRail *rail, int knob, const QftRegime *snapshot, int zero_band);
int inspector_set_mode(InspectorRail *rail, QftRegimeMode mode);
/* Continuous cursor values at the left and right ends of the displayed rail. */
void inspector_bounds(const InspectorRail *rail, double *left, double *right);
double inspector_position(const InspectorRail *rail);
/* Full-range Dyadic coordinate in [0,1), independent of the selected edit mode. */
double inspector_parameter_unit(const InspectorRail *rail);
/* Operator input in native units. Depth rounds to the nearest whole kick, ties up. */
double inspector_physical_value(const InspectorRail *rail);
void inspector_drag(InspectorRail *rail, double unit_fraction);
/* A step doubles or halves magnitude and clips to the operator's domain. */
int inspector_step(InspectorRail *rail, int direction);

#endif
