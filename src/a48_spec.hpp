#pragma once
// Per-mode metadata; all 48 additions are synthetic numerical portraits.
namespace a48_common {
// WORKFLOW[WF02] Read workflow/worker_entry.hpp before extending candidate metadata.
// Treat this legacy layout as one auxiliary slot plus fixed plane/parameter flags.
// Specify storage, domain, rounding, defaults, plane meaning and preset behavior first;
// reconcile amp::defaults/scene/presetImpl/writeView/readView in src/amp_core.hpp
// and slider/audio/circle bindings in src/amp_native.cpp. A general descriptor is
// a future target; preserve the meaning and aggregate order of existing fields.
struct Spec {
  const char* label;
  const char* formula;
  double center_real, center_imag, vertical_span, lambda;
  int iterations;
  bool dual, uses_c, uses_lambda, uses_aux, aux_integer;
  const char* aux_name;
  double aux_lo, aux_hi, aux_default;
  double c_real, c_imag;
  int default_plane;
};
}
