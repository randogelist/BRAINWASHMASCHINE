#ifndef QFT_CANDIDATE_MARKS_H
#define QFT_CANDIDATE_MARKS_H

#include "bench_hip.h"
#include "../sliders/inspector.h"

typedef struct CandidateMarks CandidateMarks;
typedef struct {
    InspectorMark controls;
    QftVisualSettings settings;
    SYSTEMTIME captured;
    unsigned width,height;
    int fullscreen,paused,running,from_paint;
    double frequency,radius,angle,turn;
} CandidateMark;

CandidateMarks *candidate_marks_open(HWND notify,unsigned candidate_id);
int64_t candidate_marks_count(const CandidateMarks *store);
int candidate_marks_enqueue(CandidateMarks *store,const CandidateMark *mark);
void candidate_marks_close(CandidateMarks *store);

#endif
