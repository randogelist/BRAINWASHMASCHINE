#ifndef QFT_REVIEW_SESSION_H
#define QFT_REVIEW_SESSION_H

#include <windows.h>
#include <stdint.h>
#include "bench_hip.h"
#include "../sliders/inspector.h"

typedef struct {
    QftVisualSettings visual;
    double frequency_hz,radius,angle_rad,turn;
    unsigned width,height;
    int fullscreen,paused,running;
    InspectorMarkRail rails[KNOBS];
    int has_rails;
} ReviewState;

/* Access from the explorer UI thread. The published path is absolute and
   remains available after close so a later response can refer to this run. */
typedef struct {
    char id[96],batch_id[96];
    unsigned batch_index,batch_size;
    const char *close_reason;
    wchar_t path[32768];
    wchar_t tier_path[32768];
    unsigned candidate_id;
    uint64_t input_count,opened_utc,closed_utc;
    LARGE_INTEGER frequency,origin,first_input,last_input;
    ReviewState initial,current;
    SRWLOCK state_lock,writer_lock;
    char (*marks)[96];
    size_t mark_count,mark_capacity;
    struct ReviewSeedEvent { uint64_t seed; LARGE_INTEGER entered; } *reseeds;
    size_t reseed_count,reseed_capacity;
    int ready,presented,tier_written,saved;
} ReviewSession;

int review_session_open(ReviewSession *s,unsigned candidate_id);
/* Set the UTC/QPC origin after preflighting a batch item's output directory,
   before presenting it or making its observer visible to another thread. */
void review_session_start_now(ReviewSession *s);
/* Call present at the first displayed state, then update as the visible setup
   changes. Updates have no I/O. Only committed snapshot IDs go to mark. */
int review_session_present(ReviewSession *s,const ReviewState *state);
void review_session_update(ReviewSession *s,const ReviewState *state);
int review_session_reseed(ReviewSession *s,const ReviewState *state,LARGE_INTEGER entered);
int review_session_mark(ReviewSession *s,const char *mark_id);
void review_session_input(ReviewSession *s,LARGE_INTEGER entered);
double review_session_span_ms(const ReviewSession *s);
/* Capture closure before teardown or a feedback dialog. Close also calls end
   when needed. A retry preserves the observed close time. */
void review_session_end(ReviewSession *s);
/* reason is a string literal, latched with the first close timestamp. */
void review_session_end_as(ReviewSession *s,const char *reason);
int review_session_close(ReviewSession *s);

#endif
