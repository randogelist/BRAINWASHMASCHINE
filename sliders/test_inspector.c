#include "inspector_model.h"
#include "inspector_geometry.h"
#include <assert.h>
#include <limits.h>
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
    assert(inspector_physical_value(&copy) == inspector_physical_value(source));
}

static void check_operator_value(const InspectorRail *rail) {
    double value = inspector_physical_value(rail);
    if (rail->knob == DEPTH) {
        assert(value == (double)(int)value);
        assert(value >= 0.0 && value <= 16.0);
        double difference = value - rail->regime.value;
        assert(difference > -0.5 && difference <= 0.5);
    } else {
        assert(value == rail->regime.value);
    }
}

static void check_adjacent_ticks(int knob) {
    const int ticks = INSPECTOR_TICKS;
    for (int linear = 0; linear <= 1; ++linear) {
        InspectorRail rail;
        inspector_init(&rail, knob);
        if (linear) assert(inspector_set_mode(&rail, QFT_LINEAR));
        inspector_drag(&rail, 0.0);
        for (int i = 1; i <= ticks; ++i) {
            double previous = rail.regime.value;
            double previous_unit = inspector_parameter_unit(&rail);
            inspector_drag(&rail, (double)i / ticks);
            assert((int)(inspector_position(&rail) * ticks + 0.5) == i);
            assert(rail.regime.value > previous);
            assert(inspector_parameter_unit(&rail) > previous_unit);
            check_operator_value(&rail);
        }
    }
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
        check_operator_value(&rail);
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
    double min=knobs[knob].lo,max=knobs[knob].hi;
    assert(left == (min > -1.0 ? min : -1.0) && right == (max < 1.0 ? max : 1.0));
    for (int i = 0; i <= 4; ++i) {
        inspector_drag(&rail, i / 4.0);
        double expected = left + (right - left) * (i / 4.0);
        assert(rail.regime.value == expected);
        check_operator_value(&rail);
        check_restore(&rail);
        assert(inspector_set_mode(&rail, QFT_DYADIC));
        assert(inspector_set_mode(&rail, QFT_LINEAR));
        double a, b;
        inspector_bounds(&rail, &a, &b);
        assert(a == left && b == right && rail.regime.value == expected);
    }
    if (knobs[knob].hi >= 2.0)
        assert(inspector_step(&rail, 1) && rail.regime.value == 2.0 && !rail.zero_band);
    else
        assert(!inspector_step(&rail, 1) && rail.regime.value == knobs[knob].hi);
    check_restore(&rail);
}

static void check_docked_geometry(void) {
    static const struct { int width,height; unsigned dpi; int expected; } cases[]={
        {1920,1080,96,1080}, {3840,2160,192,1080}, {1280,720,120,720},
        {1024,1024,96,736}, {1024,1024,192,615}, {601,900,240,361},
        {1,1,384,1}, {INT_MAX,INT_MAX,UINT_MAX,1080}
    };
    for (size_t i=0;i<sizeof cases/sizeof *cases;i++) {
        int side=inspector_docked_side(cases[i].width,cases[i].height,cases[i].dpi);
        assert(side==cases[i].expected);
        assert(side>=1 && side<=cases[i].width && side<=cases[i].height && side<=1080);
        uint64_t logical_panel=(uint64_t)cases[i].dpi*3;
        uint64_t width_cap=(uint64_t)cases[i].width*2/5;
        uint64_t required_panel=logical_panel<width_cap?logical_panel:width_cap;
        assert((uint64_t)(cases[i].width-side)>=required_panel);
    }
}

int main(void) {
    check_docked_geometry();
    for (int i = 0; i < KNOBS; ++i) {
        check_range(i);
        check_adjacent_ticks(i);
        if (knobs[i].lo <= 0.0) check_zero_band(i);
    }
    InspectorRail rail;
    inspector_init(&rail, DEPTH);
    const QftRegime invalid[] = {
        {17.0, 4, QFT_DYADIC}, {1.5, 1, QFT_LINEAR}, {2.0, -900, QFT_LINEAR},
        {0.0, -1, QFT_LINEAR}, {1.0, 0, (QftRegimeMode)3}
    };
    for (size_t i = 0; i < sizeof invalid / sizeof *invalid; ++i) {
        assert(!inspector_restore(&rail, DEPTH, &invalid[i], 0));
        assert(rail.regime.value == 3.0 && rail.regime.mode == QFT_DYADIC);
    }
    const double depth_cursor[] = {0x1.fffffffffffffp-2, 0.5, 1.5, 3.0, 16.0};
    const double kick_count[] = {0.0, 1.0, 2.0, 3.0, 16.0};
    for (size_t i = 0; i < sizeof depth_cursor / sizeof *depth_cursor; ++i) {
        QftRegime snapshot;
        assert(qft_regime_init(&snapshot, depth_cursor[i]));
        assert(inspector_restore(&rail, DEPTH, &snapshot, 0));
        assert(rail.regime.value == depth_cursor[i]);
        assert(inspector_physical_value(&rail) == kick_count[i]);
        check_restore(&rail);
    }
    puts("All rails resolve adjacent ticks in both modes; depth output, zero bands and snapshot round trips passed.");
    return 0;
}
