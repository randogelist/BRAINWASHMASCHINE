#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <wchar.h>
#include <string.h>
#include "../sliders/inspector.h"
#include "live_preview.h"
#include "model_catalogue.h"
#include "review_feedback.h"
#include "review_session.h"
#include "review_batch.h"

typedef struct {
    ReviewSession review;
    CandidateMarks *marks;
    HANDLE closing;
} ReviewItem;
static ReviewItem items[QFT_REVIEW_MAX_ITEMS];
static const QftReviewBatch *batch=&qft_review_seeded;
static int ready,presented,in_batch;
static unsigned starting_view,slot;
static const char *last_reason="closed";
static uint64_t active_seed;

static int new_seed(unsigned candidate,const uint64_t *previous,uint64_t *value) {
    *value=0;
    if (!qft_base_is_seeded(candidate)) return 1;
    do {
        if (BCryptGenRandom(NULL,(PUCHAR)value,sizeof *value,BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0) return 0;
    } while (previous && *value==*previous);
    return 1;
}

static HWND create_preview(HWND parent) {
    HWND preview=qft_preview_create(parent);
    if (preview) qft_preview_reset_item(preview,qft_preview_base_ids[0],0,active_seed);
    return preview;
}

static void reseed(HWND preview) {
    uint64_t value;
    if (new_seed(qft_preview_base_ids[0],&active_seed,&value) && qft_preview_reseed(preview,value))
        active_seed=value;
    else MessageBoxW(GetParent(preview),L"The new seed could not be generated or saved.",
                     L"Reseed",MB_OK|MB_ICONERROR);
}

static int open_item(unsigned index,unsigned candidate) {
    ReviewSession *review=&items[index].review;
    if(!review_session_open(review,candidate)) return 0;
    if(in_batch) {
        memmove(review->batch_id,items[0].review.id,sizeof review->batch_id);
        review->batch_index=index+1;
        review->batch_size=batch->size;
    }
    return 1;
}

static void begin_presentation(HWND preview) {
    if(!ready || presented) return;
    ReviewSession *review=&items[slot].review;
    if(!review->ready && !open_item(slot,qft_preview_base_ids[0])) return;
    presented=1;
    qft_preview_begin_review(preview,review);
}

static void preview_ready(HWND preview) {
    if(starting_view) qft_preview_select_view(preview,starting_view);
    ready=1;
    if(IsWindowVisible(GetParent(preview)) && !IsIconic(GetParent(preview))) begin_presentation(preview);
}

static void preview_visible(HWND preview,int visible) {
    qft_preview_visible(preview,visible);
    if(visible) begin_presentation(preview);
}

static DWORD WINAPI save_item(void *context) {
    ReviewItem *item=context;
    candidate_marks_close(item->marks);
    item->marks=NULL;
    return review_session_close(&item->review)?0:1;
}

static void leave_item(HWND preview,const char *reason) {
    if(!presented) return;
    ReviewItem *item=&items[slot];
    qft_preview_capture_review(preview);
    review_session_end_as(&item->review,reason);
    item->marks=qft_preview_detach_review(preview);
    presented=0;
    /* A queued PNG can still be rendering. Its observer and session stay
       alive until that writer has drained, even after the next image opens. */
    item->closing=CreateThread(NULL,0,save_item,item,0,NULL);
    if(!item->closing) save_item(item);
}

static void preview_closing(HWND preview) {
    leave_item(preview,last_reason);
}

static int advance_batch(HWND preview,unsigned next) {
    if(!in_batch || next!=slot+1 || next>batch->size) return 0;
    if(next==batch->size) {
        last_reason="finish";
        return 1;
    }
    unsigned candidate=batch->ids[next];
    uint64_t seed;
    if (!new_seed(candidate,&active_seed,&seed)) {
        MessageBoxW(GetParent(preview),L"Windows could not generate a seed for the next presentation.",
                    L"QFT explorer",MB_OK|MB_ICONERROR);
        return 0;
    }
    if(!open_item(next,candidate)) {
        MessageBoxW(GetParent(preview),L"The next presentation record could not be opened. Check the review folder and try again.",
                    L"QFT explorer",MB_OK|MB_ICONERROR);
        return 0;
    }
    leave_item(preview,"next");
    slot=next;
    qft_preview_base_ids[0]=candidate;
    active_seed=seed;
    qft_preview_reset_item(preview,candidate,0,seed);
    qft_inspector_reset_rails();
    review_session_start_now(&items[next].review);
    begin_presentation(preview);
    return 1;
}

static void apply_controls(HWND preview,const double values[KNOBS],const InspectorEdit *edit) {
    if(edit && presented) review_session_input(&items[slot].review,edit->entered);
    QftVisualSettings state={
        .depth=(unsigned)values[DEPTH],
        .phase=values[PHASE],
        .linear_gain=values[LINEAR_GAIN],
        .quadratic_gain=values[QUADRATIC_GAIN],
        .dual_gain=values[DUAL_GAIN],
        .hue=values[HUE],
        .exposure=values[EXPOSURE],
        .shear_reversal=values[SHEAR_REVERSAL]
    };
    qft_preview_controls(preview,&state,values[TIME_FREQUENCY],values[TIME_RADIUS],values[TIME_ANGLE],edit);
}

/* The HIP compiler reads the device source and the shared orbit headers from
   the checkout. Explorer shortcuts and direct launches can have any cwd. */
static int enter_project_directory(void) {
    wchar_t path[32768];
    DWORD count=GetModuleFileNameW(NULL,path,32768);
    if(!count || count>=32768) return 0;
    wchar_t *filename=wcsrchr(path,L'\\');
    if(!filename) return 0;
    *filename=0;
    wchar_t *build_directory=wcsrchr(path,L'\\');
    if(!build_directory) return 0;
    build_directory[1]=0;
    return SetCurrentDirectoryW(path) && GetFileAttributesW(L"visual\\bench_qft.hip")!=INVALID_FILE_ATTRIBUTES;
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE previous,PWSTR command,int show) {
    (void)previous;
    int start_fullscreen=1;
    unsigned archive=0;
    while(command && *command) {
        command+=wcsspn(command,L" \t");
        size_t token=wcscspn(command,L" \t"),length=token;
        const wchar_t *arg=command;
        if(length>=2 && arg[0]==L'"' && arg[length-1]==L'"') {++arg;length-=2;}
        if(length==wcslen(L"--batch-04") && !wcsncmp(arg,L"--batch-04",length)) batch=&qft_review_dynamics;
        if(length==wcslen(L"--batch-03") && !wcsncmp(arg,L"--batch-03",length)) batch=&qft_review_admission;
        if(length==wcslen(L"--batch-02") && !wcsncmp(arg,L"--batch-02",length)) batch=&qft_review_structures;
        if(length==wcslen(L"--batch-01") && !wcsncmp(arg,L"--batch-01",length)) batch=&qft_review_wedges;
        if(length==6 && !wcsncmp(arg,L"--loop",length)) knobs[TIME_RADIUS].value=.5;
        if(length==wcslen(L"--return-islands") && !wcsncmp(arg,L"--return-islands",length))
            archive=QFT_BASE_LINKED_TWIST;
        if(length==wcslen(L"--pascal-carry") && !wcsncmp(arg,L"--pascal-carry",length))
            archive=QFT_BASE_PASCAL_CARRY;
        if(length==wcslen(L"--forced-logistic") && !wcsncmp(arg,L"--forced-logistic",length))
            archive=QFT_BASE_FORCED_LOGISTIC;
        if(length==wcslen(L"--talbot-diffraction") && !wcsncmp(arg,L"--talbot-diffraction",length))
            archive=QFT_BASE_TALBOT;
        if(length==wcslen(L"--ggh-torus") && !wcsncmp(arg,L"--ggh-torus",length))
            archive=QFT_BASE_GGH_TORUS;
        if(length==wcslen(L"--qqrh-wedge") && !wcsncmp(arg,L"--qqrh-wedge",length))
            archive=QFT_BASE_QQRH_WEDGE;
        if(length==12 && !wcsncmp(arg,L"--fullscreen",length)) start_fullscreen=1;
        if(length==10 && !wcsncmp(arg,L"--windowed",length)) start_fullscreen=0;
        command+=token;
    }
    if(!enter_project_directory()) {
        MessageBoxW(NULL,L"Open the explorer from the project's build folder so it can load the GPU source.",
                    L"QFT explorer",MB_OK|MB_ICONERROR);
        return 1;
    }
    in_batch=!archive;
    qft_preview_base_ids[0]=in_batch?batch->ids[0]:archive;
    if (!new_seed(qft_preview_base_ids[0],NULL,&active_seed)) {
        MessageBoxW(NULL,L"Windows could not generate the presentation seed.",L"QFT explorer",MB_OK|MB_ICONERROR);
        return 1;
    }
    knobs[DEPTH].value=in_batch?16.:8.;
    if(in_batch || qft_preview_base_ids[0]==QFT_BASE_TALBOT || qft_preview_base_ids[0]==QFT_BASE_GGH_TORUS ||
       qft_preview_base_ids[0]==QFT_BASE_QQRH_WEDGE) {
        knobs[TIME_RADIUS].value=.5;
        knobs[TIME_FREQUENCY].value=.0625;
    }
    if(qft_preview_base_ids[0]==QFT_BASE_QQRH_WEDGE) starting_view=1;
    if(qft_preview_base_ids[0]==QFT_BASE_LINKED_TWIST) {
        starting_view=2;
        knobs[DEPTH].value=16.;
        knobs[SHEAR_REVERSAL].value=.75;
    }
    const InspectorCanvas canvas={
        .create=create_preview,.update=apply_controls,
        .transport=qft_preview_transport,.visible=preview_visible,
        .base_ids=qft_preview_base_ids,.base_count=qft_preview_base_count,.select_base=qft_preview_select_base,
        .ready=preview_ready,.closing=preview_closing,
        .batch_size=in_batch?batch->size:0,.advance=in_batch?advance_batch:NULL,
        .reseed=qft_base_is_seeded(qft_preview_base_ids[0])?reseed:NULL
    };
    int status=qft_inspector_run_marking(instance,show,qft_model_info(qft_preview_base_ids[0])->views[starting_view].title,&canvas,
                                         start_fullscreen,qft_preview_fullscreen,qft_preview_mark);
    for(unsigned i=0;i<=slot;++i) {
        ReviewItem *item=&items[i];
        if(item->closing) {
            WaitForSingleObject(item->closing,INFINITE);
            CloseHandle(item->closing);
        }
        if(item->review.ready && !item->review.saved && !review_session_close(&item->review)) status=1;
    }
    ReviewSession *last=&items[slot].review;
    if(last->saved && !status)
        qft_review_feedback(instance,in_batch?L"this batch":qft_candidate_name(qft_preview_base_ids[0]),last->path);
    return status;
}
