#ifndef QFT_MODEL_CATALOGUE_H
#define QFT_MODEL_CATALOGUE_H
#include <stddef.h>
#include "../logic/qft_base.h"

typedef struct { const char *tag; const wchar_t *title; } QftViewInfo;
typedef struct { const char *operator_tag; QftViewInfo views[3]; } QftModelInfo;

static inline const char *qft_candidate_revision(unsigned candidate_id) {
    static const char *const revisions[]={
        [QFT_BASE_MCMULLEN]="mcmullen-pole-v1",
        [QFT_BASE_LINKED_TWIST]="linked-twist-v2",
        [QFT_BASE_PASCAL_CARRY]="pascal-carry-v1"
    };
    return candidate_id<sizeof revisions/sizeof revisions[0]?revisions[candidate_id]:NULL;
}

#define QFT_VIEW(tag,caption) {tag,L"QFT explorer \u00b7 " L##caption}
static inline const QftModelInfo *qft_model_info(unsigned id) {
    static const QftModelInfo models[]={
        [QFT_BASE_CRITICAL_DUAL]={"critical_dual",{
            QFT_VIEW("drift","Drift"),
            QFT_VIEW("phase_response","Phase response"),
            QFT_VIEW("contours","Contours") }},
        [QFT_BASE_HALLEY]={"cubic_halley",{
            QFT_VIEW("root_basins","Root basins"),
            QFT_VIEW("halley_correction","Halley correction"),
            QFT_VIEW("capture_time","Capture time") }},
        [QFT_BASE_SEXTIC]={"lifted_sextic",{
            QFT_VIEW("six_root_basins","Six-root basins"),
            QFT_VIEW("cubic_root_pairs","Cubic root pairs"),
            QFT_VIEW("sextic_capture_time","Sextic capture time") }},
        [QFT_BASE_JULIA]={"quadratic_julia",{
            QFT_VIEW("julia_escape","Julia escape"),
            QFT_VIEW("julia_exit_sectors","Julia exit sectors"),
            QFT_VIEW("julia_orbit_trap","Julia orbit trap") }},
        [QFT_BASE_MCMULLEN]={"mcmullen",{
            QFT_VIEW("mcmullen_escape","McMullen escape"),
            QFT_VIEW("mcmullen_exit_sectors","McMullen exit sectors"),
            QFT_VIEW("mcmullen_orbit_trap","McMullen orbit trap") }},
        [QFT_BASE_PHOENIX]={"phoenix",{
            QFT_VIEW("phoenix_escape","Phoenix escape"),
            QFT_VIEW("phoenix_exit_sectors","Phoenix exit sectors"),
            QFT_VIEW("phoenix_orbit_trap","Phoenix orbit trap") }},
        [QFT_BASE_GASKET]={"triangular_ifs",{
            QFT_VIEW("triangle_gasket","Triangle gasket"),
            QFT_VIEW("corner_itinerary","Corner itinerary"),
            QFT_VIEW("triangle_clearance","Triangle clearance") }},
        [QFT_BASE_LATTES]={"elliptic_doubling",{
            QFT_VIEW("elliptic_branch_portrait","Elliptic branch portrait"),
            QFT_VIEW("branch_proximity","Branch proximity"),
            QFT_VIEW("orbit_returns","Orbit returns") }},
        [QFT_BASE_CAYLEY]={"cayley_tree",{
            QFT_VIEW("cayley_tree","Cayley tree"),
            QFT_VIEW("cayley_words","Reduced words"),
            QFT_VIEW("cayley_mirrors","Inversion circles") }},
        [QFT_BASE_LINKED_TWIST]={"linked_twist",{
            QFT_VIEW("twist_winding","Linked twist winding"),
            QFT_VIEW("twist_stretch","Linked twist stretching"),
            QFT_VIEW("twist_return","Linked twist returns") }},
        [QFT_BASE_PASCAL_CARRY]={"pascal_carry",{
            QFT_VIEW("carry_lace","Pascal carry lace"),
            QFT_VIEW("carry_chains","Pascal carry chains"),
            QFT_VIEW("carry_scales","Pascal carry scales") }},
    };
    static const QftModelInfo archived={"forced_admission",{
        QFT_VIEW("forcing_demand","Forcing demand"),QFT_VIEW("forcing_phase_response","Forcing phase response"),
        QFT_VIEW("forcing_contours","Forcing contours") }};
    if (id==QFT_BASE_FORCED_ADMISSION) return &archived;
    return &models[(id && id<sizeof models/sizeof models[0])?id:QFT_BASE_CRITICAL_DUAL];
}
#undef QFT_VIEW
#endif
