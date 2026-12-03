#ifndef QFT_REVIEW_FEEDBACK_H
#define QFT_REVIEW_FEEDBACK_H

#include <windows.h>

/* Call after the visible runner has exited. Pass the committed session JSON path
   or NULL when recording failed. QFT_REVIEW_PROMPT=0 skips the UI. */
void qft_review_feedback(HINSTANCE instance,const wchar_t *candidate_name,const wchar_t *review_json_path);

#endif
