#ifndef QFT_LIVE_PREVIEW_H
#define QFT_LIVE_PREVIEW_H

#include <windows.h>
#include "bench_hip.h"
#include "review_session.h"
#include "candidate_marks.h"
#include "../sliders/inspector.h"

enum { QFT_PREVIEW_ID = 2000, QFT_PREVIEW_SIZE = 512 };
typedef struct {
    uint64_t frames, deadline_misses, painted_frames;
    double last_gpu_ms, last_input_to_paint_ms;
    uint64_t clock_ticks,clock_frames,clock_painted_frames,clock_deadline_misses,clock_frames_skipped;
} QftPreviewMetrics;
typedef InspectorEdit QftPreviewEdit;

/* Call on the window thread. The preview owns its base and view selections. */
/* Configured by the launcher before it creates the single-candidate window. */
extern unsigned qft_preview_base_ids[];
extern const unsigned qft_preview_base_count;
HWND qft_preview_create(HWND parent);
void qft_preview_begin_review(HWND preview,ReviewSession *review);
void qft_preview_capture_review(HWND preview);
/* Detach on the UI thread, then drain the returned writer before closing its review. */
CandidateMarks *qft_preview_detach_review(HWND preview);
void qft_preview_reset_item(HWND preview,unsigned id,unsigned view,uint64_t seed);
int qft_preview_reseed(HWND preview,uint64_t seed);
int qft_preview_select_base(HWND preview,unsigned id);
void qft_preview_update(HWND preview, const QftVisualSettings *settings);
void qft_preview_edit(HWND preview, const QftVisualSettings *settings, const QftPreviewEdit *edit);
void qft_preview_select_view(HWND preview, unsigned view);
void qft_preview_controls(HWND preview,const QftVisualSettings *settings,double frequency_hz,
                          double radius,double angle_radians,const QftPreviewEdit *edit);
/* Space toggles transport; Home restarts its phase while retaining the pause state. */
void qft_preview_transport(HWND preview,int restart);
void qft_preview_visible(HWND preview,int visible);
/* Fullscreen renders in the child canvas's physical client pixels. */
void qft_preview_fullscreen(HWND preview,int enabled);
int qft_preview_metrics(HWND preview, QftPreviewMetrics *metrics);
int64_t qft_preview_mark(HWND preview,const InspectorMark *controls);

#endif
