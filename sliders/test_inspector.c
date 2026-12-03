#include "inspector_model.h"
#include <assert.h>
#include <stdio.h>

static void check_restore(const InspectorRail *source) {
    InspectorRail copy;
    assert(inspector_restore(&copy, source->knob, &source->regime, source->zero_band));
    assert(copy.regime.value == source->regime.value);
    assert(copy.regime.octave == source->regime.octave);
    assert(copy.regime.mode == source->regime.mode);
    assert(copy.zero_band == source->zero_band);
    assert(inspector_parameter_unit(&copy) == inspector_parameter_unit(source));
    assert(inspector_position(&copy) == inspector_position(source));
}

static void check_range(int knob) {
    InspectorRail rail;
    inspector_init(&rail, knob);
    double previous = 0.0;
    for (int i = 0; i <= 1024; ++i) {
        inspector_drag(&rail, i / 1024.0);
        double value = rail.regime.value;
        double unit = inspector_parameter_unit(&rail);
        assert(unit >= previous && unit < 1.0);
        assert(value >= knobs[knob].lo && value <= knobs[knob].hi);
        assert(knob != DEPTH || value == (double)(int)value);
        if (i == 0) assert(value == knobs[knob].lo && unit == 0.0);
        if (i == 1024) assert(value == knobs[knob].hi && unit == 0x1.fffffffffffffp-1);
        previous = unit;
        assert(inspector_set_mode(&rail, QFT_LINEAR));
        assert(rail.regime.value == value && inspector_parameter_unit(&rail) == unit);
        check_restore(&rail);
        double left, right;
        inspector_bounds(&rail, &left, &right);
        InspectorRail moved = rail;
        inspector_drag(&moved, 0.0);
        assert(moved.regime.value == left);
        check_restore(&moved);
        inspector_drag(&moved, 1.0);
        assert(moved.regime.value == right);
        check_restore(&moved);
        assert(inspector_set_mode(&rail, QFT_DYADIC));
        assert(rail.regime.value == value && inspector_parameter_unit(&rail) == unit);
        check_restore(&rail);
    }
}

static void check_zero_band(int knob) {
    InspectorRail rail;
    QftRegime zero;
    qft_regime_init(&zero, 0.0);
    assert(inspector_restore(&rail, knob, &zero, 0));
    assert(inspector_set_mode(&rail, QFT_LINEAR));
    double left, right;
    inspector_bounds(&rail, &left, &right);
    assert(left == (knobs[knob].lo < 0.0 ? -1.0 : 0.0) && right == 1.0);
    for (int i = 0; i <= 4; ++i) {
        inspector_drag(&rail, i / 4.0);
        double expected = left + (right - left) * (i / 4.0);
        if (knob == DEPTH) expected = (double)(int)(expected + 0.5);
        assert(rail.regime.value == expected);
        check_restore(&rail);
        assert(inspector_set_mode(&rail, QFT_DYADIC));
        assert(inspector_set_mode(&rail, QFT_LINEAR));
        double a, b;
        inspector_bounds(&rail, &a, &b);
        assert(a == left && b == right && rail.regime.value == expected);
    }
    assert(inspector_step(&rail, 1) && rail.regime.value == 2.0 && !rail.zero_band);
    check_restore(&rail);
}

int main(void) {
    for (int i = 0; i < KNOBS; ++i) {
        check_range(i);
        if (knobs[i].lo <= 0.0) check_zero_band(i);
    }
    InspectorRail rail;
    inspector_init(&rail, DEPTH);
    const QftRegime invalid[] = {
        {17.0, 4, QFT_DYADIC}, {1.5, 0, QFT_LINEAR}, {2.0, -900, QFT_LINEAR},
        {0.0, -1, QFT_LINEAR}, {1.0, 0, (QftRegimeMode)3}
    };
    for (size_t i = 0; i < sizeof invalid / sizeof *invalid; ++i) {
        assert(!inspector_restore(&rail, DEPTH, &invalid[i], 0));
        assert(rail.regime.value == 3.0 && rail.regime.mode == QFT_DYADIC);
    }
    puts("Seven bounded [0,1) parameter maps, zero bands and exact snapshot round trips passed.");
    return 0;
}
