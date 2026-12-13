#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <wchar.h>
#include <stdlib.h>
#include <string.h>
#include "../sliders/inspector.h"
#include "live_preview.h"
#include "model_catalogue.h"
#include "review_feedback.h"
#include "review_session.h"
#include "review_batch.h"
#include "review_desktop.h"
#include "../logic/zg_parameters.h"
#include "zg_gallery.h"
#include "../logic/qft_critical_dual.h"

typedef struct {
    ReviewSession review;
    CandidateMarks *marks;
    HANDLE closing;
} ReviewItem;
_Static_assert((int)ZG_GALLERY_COUNT<=(int)QFT_REVIEW_MAX_ITEMS,"gallery exceeds review capacity");
static QftReviewBatch gallery={.size=ZG_GALLERY_COUNT};
static ReviewItem items[QFT_REVIEW_MAX_ITEMS];
static const QftReviewBatch *batch=&qft_review_seeded;
static int ready,presented,in_batch,runner_harness;
static char batch_identity[sizeof items[0].review.id];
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
        if (!batch_identity[0]) memcpy(batch_identity,review->id,sizeof batch_identity);
        memcpy(review->batch_id,batch_identity,sizeof review->batch_id);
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
    if(qft_base_is_zeta_generator(qft_preview_base_ids[0])) place_review_window(GetParent(preview));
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

static int finish_item(ReviewItem *item) {
    if(item->closing) {
        WaitForSingleObject(item->closing,INFINITE);
        CloseHandle(item->closing);
        item->closing=NULL;
    }
    return !item->review.ready || item->review.saved || review_session_close(&item->review);
}

static void generator_knob(int index,ZgRange range) {
    Knob *k=&knobs[index];
    k->name=range.name;
    k->lo=range.lo;
    k->hi=range.hi;
    k->value=range.initial;
}

/* The inspector edits its own rails. These settings remain the reset values for this visit. */
static void generator_defaults(unsigned candidate) {
    ZgLimits limits=zg_limits(candidate);
    if(batch==&gallery) {
        ZgParameters preset=zg_gallery_parameters(slot);
        limits.phase.initial=preset.phase;
        limits.ratio.initial=preset.ratio;
        limits.shape.initial=preset.shape;
        limits.extent.initial=preset.extent;
        knobs[EXPOSURE].value=zg_gallery_exposure(slot);
    }
    generator_knob(DEPTH,(ZgRange){"Depth",1.,QFT_CRITICAL_MAX_DEPTH,batch==&gallery?QFT_CRITICAL_MAX_DEPTH:9.});
    generator_knob(PHASE,limits.phase);
    generator_knob(LINEAR_GAIN,limits.ratio);
    generator_knob(QUADRATIC_GAIN,limits.shape);
    generator_knob(DUAL_GAIN,limits.extent);
}

static int visit_item(HWND preview,unsigned next,const char *reason) {
    if(next==slot) return 1;
    unsigned candidate=batch->ids[next];
    uint64_t seed;
    if (!new_seed(candidate,&active_seed,&seed)) {
        MessageBoxW(GetParent(preview),L"Windows could not generate a seed for the next presentation.",
                    L"QFT explorer",MB_OK|MB_ICONERROR);
        return 0;
    }
    if(!finish_item(&items[next]) || !open_item(next,candidate)) {
        MessageBoxW(GetParent(preview),L"The next presentation record could not be opened. Check the review folder and try again.",
                    L"QFT explorer",MB_OK|MB_ICONERROR);
        return 0;
    }
    leave_item(preview,reason);
    slot=next;
    qft_preview_base_ids[0]=candidate;
    active_seed=seed;
    if(runner_harness) {
        if(!qft_preview_select_base(preview,candidate)) return 0;
    } else {
        if(qft_base_is_zeta_generator(candidate)) generator_defaults(candidate);
        qft_preview_reset_item(preview,candidate,0,seed);
        qft_inspector_reset_rails();
    }
    review_session_start_now(&items[next].review);
    begin_presentation(preview);
    return 1;
}

static int advance_batch(HWND preview,unsigned next) {
    if(!in_batch || next!=slot+1 || next>batch->size) return 0;
    if(next<batch->size) return visit_item(preview,next,"next");
    last_reason="finish";
    return 1;
}

static int jump_gallery(HWND preview,unsigned index) {
    if(batch!=&gallery || !in_batch || index>=gallery.size) return 0;
    /* A revisited slot must drain its old writer before it receives a new presentation ID. */
    return visit_item(preview,index,index+1==slot?"previous":"jump");
}

static int select_runner(HWND preview,unsigned id) {
    for(unsigned i=0;i<batch->size;++i) if(batch->ids[i]==id) return visit_item(preview,i,"dial");
    return 0;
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
        .shear_reversal=values[SHEAR_REVERSAL],
        .phase_twist=values[PHASE_TWIST],
        .seed_bend=values[SEED_BEND],
        .squeeze=values[SQUEEZE],
        .pulse_strength=values[PULSE_STRENGTH],
        .driver_lag=values[DRIVER_LAG],
        .kick_separation=values[KICK_SEPARATION],
        .kick_balance=values[KICK_BALANCE],
        .body_count=(unsigned)values[BODY_COUNT]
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
    int start_fullscreen=1,perturbed=0,asymmetric=0,squeezed=0,gravity_view=QFT_N_BODY_ORBITS;
    unsigned archive=0,body_count=QFT_N_BODY_DEFAULT_COUNT;
    while(command && *command) {
        command+=wcsspn(command,L" \t");
        size_t token=wcscspn(command,L" \t"),length=token;
        const wchar_t *arg=command;
        if(length>=2 && arg[0]==L'"' && arg[length-1]==L'"') {++arg;length-=2;}
        if(length==wcslen(L"--quantum") && !wcsncmp(arg,L"--quantum",length)) batch=&qft_review_quantum;
        if(length==wcslen(L"--archive-fractals") && !wcsncmp(arg,L"--archive-fractals",length)) batch=&qft_review_archive;
        if(length==wcslen(L"--zeta") && !wcsncmp(arg,L"--zeta",length)) batch=&qft_review_zeta;
        if(length==wcslen(L"--zeta-gallery") && !wcsncmp(arg,L"--zeta-gallery",length)) batch=&gallery;
        if(length==wcslen(L"--zeta-generators") && !wcsncmp(arg,L"--zeta-generators",length))
            batch=&qft_review_zeta_generators;
        if(length==wcslen(L"--zeta-generators-2") && !wcsncmp(arg,L"--zeta-generators-2",length))
            batch=&qft_review_zeta_generators_2;
        if(length==wcslen(L"--zeta-generators-3") && !wcsncmp(arg,L"--zeta-generators-3",length))
            batch=&qft_review_zeta_generators_3;
        if(length==wcslen(L"--quantum-pulses") && !wcsncmp(arg,L"--quantum-pulses",length)) batch=&qft_review_quantum_pulses;
        if(length==wcslen(L"--quantum-squeeze") && !wcsncmp(arg,L"--quantum-squeeze",length)) {
            batch=&qft_review_quantum;
            squeezed=1;
        }
        if(length==wcslen(L"--quantum-asymmetric") && !wcsncmp(arg,L"--quantum-asymmetric",length)) {
            batch=&qft_review_quantum;
            asymmetric=1;
        }
        if(length==wcslen(L"--quantum-perturbed") && !wcsncmp(arg,L"--quantum-perturbed",length)) {
            batch=&qft_review_quantum;
            perturbed=1;
        }
        if(length==wcslen(L"--map-runner-05") && !wcsncmp(arg,L"--map-runner-05",length)) {
            batch=&qft_review_runner_maps_05;
            runner_harness=1;
        }
        if(length==wcslen(L"--map-runner-04") && !wcsncmp(arg,L"--map-runner-04",length)) {
            batch=&qft_review_runner_maps_04;
            runner_harness=1;
        }
        if(length==wcslen(L"--map-runner-03") && !wcsncmp(arg,L"--map-runner-03",length)) {
            batch=&qft_review_runner_maps_03;
            runner_harness=1;
        }
        if(length==wcslen(L"--map-runner-02") && !wcsncmp(arg,L"--map-runner-02",length)) {
            batch=&qft_review_runner_maps_02;
            runner_harness=1;
        }
        if(length==wcslen(L"--map-runner") && !wcsncmp(arg,L"--map-runner",length)) {
            batch=&qft_review_runner_maps;
            runner_harness=1;
        }
        if(length==wcslen(L"--orbit-runner") && !wcsncmp(arg,L"--orbit-runner",length)) {
            batch=&qft_review_orbit_fields;
            runner_harness=1;
        }
        if(length==wcslen(L"--field-orbits") && !wcsncmp(arg,L"--field-orbits",length)) batch=&qft_review_orbit_fields;
        if(length==wcslen(L"--layered-fields") && !wcsncmp(arg,L"--layered-fields",length)) batch=&qft_review_layered_fields;
        if(length==wcslen(L"--moving-fields") && !wcsncmp(arg,L"--moving-fields",length)) batch=&qft_review_moving_fields;
        if(length==wcslen(L"--density-cloud") && !wcsncmp(arg,L"--density-cloud",length)) batch=&qft_review_density_cloud;
        if(length==wcslen(L"--density-cloud-loop") && !wcsncmp(arg,L"--density-cloud-loop",length))
            batch=&qft_review_density_cloud_loop;
        if(length==wcslen(L"--n-body") && !wcsncmp(arg,L"--n-body",length)) batch=&qft_review_n_body;
        const wchar_t body_prefix[]=L"--n-body=";
        const size_t body_prefix_length=(sizeof body_prefix/sizeof *body_prefix)-1;
        if(length>=body_prefix_length && !wcsncmp(arg,body_prefix,body_prefix_length)) {
            const wchar_t *value=arg+body_prefix_length;
            wchar_t *end;
            unsigned long count=wcstoul(value,&end,10);
            if(value==arg+length || *value<L'0' || *value>L'9' || end!=arg+length || !count || count>QFT_N_BODY_MAX_COUNT) {
                wchar_t message[96];
                swprintf(message,sizeof message/sizeof *message,L"Body count must be an integer from 1 to %u.",QFT_N_BODY_MAX_COUNT);
                MessageBoxW(NULL,message,L"N-Body Gravity",MB_OK|MB_ICONERROR);
                return 1;
            }
            batch=&qft_review_n_body;
            body_count=(unsigned)count;
        }
        if(length==wcslen(L"--potential") && !wcsncmp(arg,L"--potential",length)) gravity_view=QFT_N_BODY_POTENTIAL;
        if(length==wcslen(L"--herglotz") && !wcsncmp(arg,L"--herglotz",length)) gravity_view=QFT_N_BODY_HERGLOTZ;
        if(length==wcslen(L"--five-body") && !wcsncmp(arg,L"--five-body",length)) batch=&qft_review_five_body;
        if(length==wcslen(L"--rho") && !wcsncmp(arg,L"--rho",length)) batch=&qft_review_rho;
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
    if(in_batch && batch==&gallery) {
        for(unsigned i=0;i<gallery.size;++i) {
            unsigned id=zg_gallery_id(i);
            if(!qft_base_is_zeta_generator(id) || !zg_valid(id,zg_gallery_parameters(i))) return 1;
            gallery.ids[i]=id;
        }
    }
    runner_harness=runner_harness && in_batch && qft_base_has_runner_controls(batch->ids[0]);
    qft_preview_base_ids[0]=in_batch?batch->ids[0]:archive;
    if (!new_seed(qft_preview_base_ids[0],NULL,&active_seed)) {
        MessageBoxW(NULL,L"Windows could not generate the presentation seed.",L"QFT explorer",MB_OK|MB_ICONERROR);
        return 1;
    }
    knobs[DEPTH].value=in_batch?16.:8.;
    if(batch==&qft_review_zeta) knobs[DEPTH].value=10.;
    if(qft_base_is_zeta_generator(qft_preview_base_ids[0])) generator_defaults(qft_preview_base_ids[0]);
    if(batch==&qft_review_archive || batch==&qft_review_zeta) {
        knobs[PHASE].name="Rotation (rad)";
        knobs[LINEAR_GAIN].name="Field of view";
        knobs[QUADRATIC_GAIN].name="Map coupling";
        knobs[DUAL_GAIN].name="Ink strength";
    }
    if(perturbed && batch==&qft_review_quantum) knobs[PHASE_TWIST].value=QFT_QG_PHASE_TWIST_DEFAULT;
    if(asymmetric && batch==&qft_review_quantum) knobs[SEED_BEND].value=QFT_QG_SEED_BEND_DEFAULT;
    if(squeezed && batch==&qft_review_quantum) knobs[SQUEEZE].value=QFT_QG_SQUEEZE_DEFAULT;
    if(in_batch || qft_preview_base_ids[0]==QFT_BASE_TALBOT || qft_preview_base_ids[0]==QFT_BASE_GGH_TORUS ||
       qft_preview_base_ids[0]==QFT_BASE_QQRH_WEDGE) {
        knobs[TIME_RADIUS].value=batch==&gallery?.38:.5;
        knobs[TIME_FREQUENCY].value=.0625;
    }
    if(qft_base_is_five_body(qft_preview_base_ids[0])) {
        knobs[DEPTH].name=qft_preview_base_ids[0]==QFT_BASE_FIVE_BODY?"Trail length":"Density stretch";
        knobs[PHASE].name="Camera rotation (rad)";
        knobs[DUAL_GAIN].name="Illumination";
        knobs[LINEAR_GAIN].name="Camera extent";
        knobs[QUADRATIC_GAIN].name="Contour contrast";
    }
    if(qft_preview_base_ids[0]==QFT_BASE_N_BODY) {
        starting_view=(unsigned)gravity_view;
        knobs[BODY_COUNT].value=body_count;
        knobs[DEPTH].name="Trail length";
        knobs[DEPTH].value=8.;
        knobs[PHASE].name="Camera rotation (rad)";
        knobs[DUAL_GAIN].name="Illumination";
        knobs[LINEAR_GAIN].name="Camera extent";
        knobs[QUADRATIC_GAIN].name="Trail light / 3D level";
    }
    if(qft_base_is_moving_field(qft_preview_base_ids[0]) || qft_base_is_layered_field(qft_preview_base_ids[0])) {
        knobs[DEPTH].name="Field detail";
        knobs[PHASE].name="Camera rotation (rad)";
        knobs[LINEAR_GAIN].name="Camera extent";
        knobs[QUADRATIC_GAIN].name=qft_base_is_layered_field(qft_preview_base_ids[0])?"Coupling":"Field shape";
        knobs[DUAL_GAIN].name="Contrast";
    }
    if(qft_base_has_runner_controls(qft_preview_base_ids[0])) {
        knobs[DEPTH].name="Iterations";
        knobs[DEPTH].hi=QFT_ORBIT_FIELD_MAX_ITERATIONS;
        knobs[DEPTH].value=QFT_ORBIT_FIELD_DEFAULT_ITERATIONS;
        knobs[QUADRATIC_GAIN].name="Coupling";
    }
    if(qft_base_has_linear_time(qft_preview_base_ids[0])) {
        knobs[TIME_FREQUENCY].name="Playback speed";
        knobs[TIME_FREQUENCY].lo=0.;
        knobs[TIME_FREQUENCY].value=1.;
        knobs[TIME_RADIUS].value=0.;
    }
    if(qft_preview_base_ids[0]==QFT_BASE_RHO_DYADIC) {
        starting_view=1;
        knobs[DEPTH].lo=1.;
        knobs[DEPTH].value=8.;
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
        .base_ids=qft_preview_base_ids,.base_count=qft_preview_base_count,
        .select_base=runner_harness?select_runner:qft_preview_select_base,
        .dial_ids=runner_harness?batch->ids:NULL,.dial_count=runner_harness?batch->size:0,
        .ready=preview_ready,.closing=preview_closing,
        .batch_size=in_batch?batch->size:0,.advance=in_batch?advance_batch:NULL,
        .reseed=qft_base_is_seeded(qft_preview_base_ids[0])?reseed:NULL,
        .jump=in_batch && batch==&gallery?jump_gallery:NULL,
        .item_name=in_batch && batch==&gallery?qft_candidate_name:NULL
    };
    int status=qft_inspector_run_marking(instance,show,qft_model_info(qft_preview_base_ids[0])->views[starting_view].title,&canvas,
                                         start_fullscreen,qft_preview_fullscreen,qft_preview_mark);
    for(unsigned i=0;i<batch->size;++i) if(!finish_item(&items[i])) status=1;
    ReviewSession *last=&items[slot].review;
    if(last->saved && !status)
        qft_review_feedback(instance,in_batch?L"this batch":qft_candidate_name(qft_preview_base_ids[0]),last->path);
    return status;
}
