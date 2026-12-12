#include "inspector_model.h"

static double clip(double value, double minimum, double maximum) {
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

static double bounded_value(int knob, double value) {
    const Knob *control = &knobs[knob];
    return clip(value, control->lo, control->hi);
}

double inspector_physical_value(const InspectorRail *rail) {
    double value = rail->regime.value;
    if (rail->knob != DEPTH && rail->knob != BODY_COUNT) return value;
    int whole = (int)value;
    return whole + (value - whole >= 0.5);
}

void inspector_init(InspectorRail *rail, int knob) {
    rail->knob = knob;
    rail->zero_band = 0;
    qft_regime_init(&rail->regime, bounded_value(knob, knobs[knob].value));
}

void inspector_bounds(const InspectorRail *rail, double *left, double *right) {
    const Knob *control = &knobs[rail->knob];
    *left = control->lo;
    *right = control->hi;
    if (rail->regime.mode == QFT_LINEAR && rail->zero_band) {
        *left = clip(-1.0, control->lo, control->hi);
        *right = clip(1.0, control->lo, control->hi);
    } else if (rail->regime.mode == QFT_LINEAR) {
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
    if (rail->zero_band) return;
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
    if (!qft_regime_mode(&rail->regime, mode)) return 0;
    if (mode == QFT_LINEAR) {
        if (rail->regime.value == 0.0) rail->zero_band = 1;
        select_editable_band(rail);
    }
    return 1;
}

int inspector_restore(InspectorRail *rail, int knob, const QftRegime *snapshot, int zero_band) {
    if (!rail || !snapshot || knob < 0 || knob >= KNOBS || (zero_band != 0 && zero_band != 1))
        return 0;
    const Knob *control = &knobs[knob];
    double value = snapshot->value;
    if (!(value >= control->lo && value <= control->hi)) return 0;
    QftRegime canonical;
    qft_regime_init(&canonical, value);
    if (snapshot->octave != canonical.octave) {
        /* A drag can land exactly on the inclusive upper edge of its octave. */
        canonical.mode = QFT_LINEAR;
        if (value == 0.0 || canonical.octave == -1074 ||
            snapshot->octave != canonical.octave - 1 || qft_regime_local(&canonical) != 0.0)
            return 0;
    }
    if (zero_band && (control->lo > 0.0 || value < -1.0 || value > 1.0)) return 0;
    InspectorRail next = { *snapshot, knob, zero_band };
    if (!inspector_set_mode(&next, snapshot->mode)) return 0;
    *rail = next;
    return 1;
}

static double project(double value, int signed_axis) {
    QftRegime point;
    qft_regime_init(&point, value);
    return qft_regime_project(&point, signed_axis).u;
}

static double overview_position(const InspectorRail *rail) {
    const Knob *control = &knobs[rail->knob];
    int signed_axis = control->lo < 0.0;
    double left = project(control->lo, signed_axis);
    double right = project(control->hi, signed_axis);
    return clip((project(rail->regime.value, signed_axis) - left) / (right - left), 0.0, 1.0);
}

double inspector_parameter_unit(const InspectorRail *rail) {
    double u = overview_position(rail);
    return u < 1.0 ? u : 0x1.fffffffffffffp-1;
}

double inspector_position(const InspectorRail *rail) {
    if (rail->regime.mode == QFT_DYADIC) return overview_position(rail);
    double left, right;
    inspector_bounds(rail, &left, &right);
    return clip((rail->regime.value - left) / (right - left), 0.0, 1.0);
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
    value = bounded_value(rail->knob, value);
    if (rail->regime.mode == QFT_LINEAR && !rail->zero_band)
        rail->regime.value = value;
    else {
        QftRegimeMode mode = rail->regime.mode;
        qft_regime_init(&rail->regime, value);
        rail->regime.mode = mode;
        if (mode == QFT_DYADIC) rail->zero_band = 0;
    }
}

int inspector_step(InspectorRail *rail, int direction) {
    InspectorRail next = *rail;
    if (!qft_regime_step(&next.regime, direction)) return 0;
    double value = bounded_value(rail->knob, next.regime.value);
    if (value == rail->regime.value) return 0;
    next.zero_band = 0;
    if (value != next.regime.value) {
        qft_regime_init(&next.regime, value);
        next.regime.mode = rail->regime.mode;
    }
    if (next.regime.mode == QFT_LINEAR) select_editable_band(&next);
    *rail = next;
    return 1;
}
