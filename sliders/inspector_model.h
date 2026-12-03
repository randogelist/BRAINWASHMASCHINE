#ifndef INSPECTOR_MODEL_H
#define INSPECTOR_MODEL_H

#include "qft_live_controls.h"
#include "qft_regime.h"

typedef struct {
    QftRegime regime;
    int knob;
} InspectorRail;

void inspector_init(InspectorRail *rail, int knob);
int inspector_set_mode(InspectorRail *rail, QftRegimeMode mode);
/* Physical values at the left and right ends of the displayed rail. */
void inspector_bounds(const InspectorRail *rail, double *left, double *right);
double inspector_position(const InspectorRail *rail);
void inspector_drag(InspectorRail *rail, double unit_fraction);
/* A step doubles or halves magnitude and clips to the operator's domain. */
int inspector_step(InspectorRail *rail, int direction);

#endif
