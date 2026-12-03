#include "inspector_model.h"

static double clip(double value, double minimum, double maximum) {
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

static double physical_value(int knob, double value) {
    const Knob *control = &knobs[knob];
    value = clip(value, control->lo, control->hi);
    if (knob == DEPTH) value = (double)(int)(value + 0.5);
    return value;
}

void inspector_init(InspectorRail *rail, int knob) {
    rail->knob = knob;
    qft_regime_init(&rail->regime, physical_value(knob, knobs[knob].value));
}

void inspector_bounds(const InspectorRail *rail, double *left, double *right) {
    const Knob *control = &knobs[rail->knob];
    *left = control->lo;
    *right = control->hi;
    if (rail->regime.mode == QFT_LINEAR) {
        QftRegime edge = rail->regime;
        qft_regime_edit(&edge, 0.0);
        *left = clip(edge.value, control->lo, control->hi);
        qft_regime_edit(&edge, 1.0);
        *right = clip(edge.value, control->lo, control->hi);
    }
}

/* At an exact outer power of two, select the last octave with an interior. */
static void select_editable_band(InspectorRail *rail) {
    InspectorRail linear = *rail;
    double left, right;
    if (rail->regime.value == 0.0) return;
    linear.regime.mode = QFT_LINEAR;
    inspector_bounds(&linear, &left, &right);
    if (left == right) {
        const Knob *control = &knobs[rail->knob];
        if (left == control->hi || (left == control->lo && left < 0.0))
            --rail->regime.octave;
        else
            ++rail->regime.octave;
    }
}

int inspector_set_mode(InspectorRail *rail, QftRegimeMode mode) {
    if (mode == QFT_LINEAR && rail->regime.value == 0.0) return 0;
    if (!qft_regime_mode(&rail->regime, mode)) return 0;
    if (mode == QFT_LINEAR) select_editable_band(rail);
    return 1;
}

static double project(double value, int signed_axis) {
    QftRegime point;
    qft_regime_init(&point, value);
    return qft_regime_project(&point, signed_axis).u;
}

double inspector_position(const InspectorRail *rail) {
    double left, right, value = rail->regime.value;
    inspector_bounds(rail, &left, &right);
    if (rail->regime.mode == QFT_DYADIC) {
        int signed_axis = left < 0.0;
        left = project(left, signed_axis);
        right = project(right, signed_axis);
        value = project(value, signed_axis);
    }
    return clip((value - left) / (right - left), 0.0, 1.0);
}

void inspector_drag(InspectorRail *rail, double unit_fraction) {
    double left, right, value;
    if (unit_fraction != unit_fraction) return;
    unit_fraction = clip(unit_fraction, 0.0, 1.0);
    if (unit_fraction == inspector_position(rail)) return;
    inspector_bounds(rail, &left, &right);
    if (unit_fraction == 0.0) value = left;
    else if (unit_fraction == 1.0) value = right;
    else if (rail->regime.mode == QFT_LINEAR)
        value = left + unit_fraction * (right - left);
    else {
        int signed_axis = left < 0.0;
        double low = project(left, signed_axis);
        double high = project(right, signed_axis);
        QftRegime point = rail->regime;
        if (!qft_regime_seek(&point, low + unit_fraction * (high - low), signed_axis, 0))
            return;
        value = point.value;
    }
    value = physical_value(rail->knob, value);
    if (rail->regime.mode == QFT_LINEAR)
        rail->regime.value = value;
    else
        qft_regime_init(&rail->regime, value);
}

int inspector_step(InspectorRail *rail, int direction) {
    InspectorRail next = *rail;
    if (!qft_regime_step(&next.regime, direction)) return 0;
    double value = physical_value(rail->knob, next.regime.value);
    if (value == rail->regime.value) return 0;
    if (value != next.regime.value) {
        qft_regime_init(&next.regime, value);
        next.regime.mode = rail->regime.mode;
    }
    if (next.regime.mode == QFT_LINEAR) select_editable_band(&next);
    *rail = next;
    return 1;
}
