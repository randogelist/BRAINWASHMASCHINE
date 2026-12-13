#ifndef ZG_GALLERY_H
#define ZG_GALLERY_H
#include "../logic/zg_parameters.h"
enum { ZG_GALLERY_COUNT=100 };
typedef struct { unsigned id; ZgParameters p; } ZgEntry;
/* One-based numbers are stable. Presets use the physical controls in zg_limits. */
static const ZgEntry zg_presets[]={
    {QFT_BASE_ZG_SPIRAL,{.20,.69,1.53,.46}}, /* 1 */
    {QFT_BASE_ZG_WREATH,{.74,.64,.78,1.87}}, /* 2 */
    {QFT_BASE_ZG_GRADED,{-1.6,.69,1.50,.76}}, /* 3 */
    {QFT_BASE_ZG_CONCENTRIC,{.125,.67,1.20,.795}}, /* 4 */
    {QFT_BASE_ZG_BERNOULLI,{1.06,.638,.78,.75}}, /* 5 */
    {QFT_BASE_ZG_CRYSTAL,{.31,.66,1.9,1.29}}, /* 6 */
    {QFT_BASE_ZG_HANKEL,{.67,.68,.79,.49}}, /* 7 */
    {QFT_BASE_ZG_PRIME,{-.77,.72,1.79,.38}}, /* 8 */
    {QFT_BASE_ZG_RESONANCE,{1.4,.72,1.30,.89}}, /* 9 */
    {QFT_BASE_ZG_EULER,{-.14,.67,1.58,.71}}, /* 10 */
    {QFT_BASE_ZG_TREE,{.61,.73,1.20,.61}}, /* 11 */
    {QFT_BASE_ZG_CONCENTRIC,{-.13,.664,.628,.876}}, /* 12 */
    {QFT_BASE_ZG_SPIRAL,{.45,.745,.82,.45}}, /* 13 */
    {QFT_BASE_ZG_WREATH,{-1.47,.75,.83,1.3}}, /* 14 */
    {QFT_BASE_ZG_PRIME,{2.67,.682,1.39,.71}}, /* 15 */
    {QFT_BASE_ZG_GRADED,{.91,.73,.82,.62}}, /* 16 */
    {QFT_BASE_ZG_BERNOULLI,{.54,.70,1.32,.09}}, /* 17 */
    {QFT_BASE_ZG_HANKEL,{1.04,.735,.52,.9}}, /* 18 */
    {QFT_BASE_ZG_EULER,{.25,.716,1.44,.31}}, /* 19 */
    {QFT_BASE_ZG_CRYSTAL,{-.10,.65,.48,.805}}, /* 20 */
    {QFT_BASE_ZG_RESONANCE,{-2.35,.646,1.73,.56}}, /* 21 */
    {QFT_BASE_ZG_SPIRAL,{-.225,.74,1.87,.77}}, /* 22 */
    {QFT_BASE_ZG_WREATH,{-.156,.82,.53,2.04}}, /* 23 */
    {QFT_BASE_ZG_TREE,{.83,.755,.18,1.11}}, /* 24 */
    {QFT_BASE_ZG_CONCENTRIC,{.545,.736,1.47,.724}}, /* 25 */
    {QFT_BASE_ZG_GRADED,{2.55,.653,1.78,1.01}}, /* 26 */
    {QFT_BASE_ZG_HANKEL,{.32,.70,.26,.88}}, /* 27 */
    {QFT_BASE_ZG_BERNOULLI,{1.57,.57,1.18,.98}}, /* 28 */
    {QFT_BASE_ZG_MOBIUS,{.453,.692,1.15,1.76}}, /* 29 */
    {QFT_BASE_ZG_PRIME,{.28,.693,.742,.43}}, /* 30 */
    {QFT_BASE_ZG_CRYSTAL,{.66,.691,1.38,1.37}}, /* 31 */
    {QFT_BASE_ZG_RESONANCE,{.7,.77,1.84,.97}}, /* 32 */
    {QFT_BASE_ZG_WREATH,{-.49,.709,1.14,.32}}, /* 33 */
    {QFT_BASE_ZG_SPIRAL,{.722,.72,1.92,.35}}, /* 34 */
    {QFT_BASE_ZG_CONCENTRIC,{.219,.68,1.912,.94}}, /* 35 */
    {QFT_BASE_ZG_EULER,{.77,.723,.65,.86}}, /* 36 */
    {QFT_BASE_ZG_PRIME,{-2.22,.676,.901,.36}}, /* 37 */
    {QFT_BASE_ZG_COMMUTATOR,{.94,.91,1.993,.68}}, /* 38 */
    {QFT_BASE_ZG_GRADED,{-.45,.682,1.14,.32}}, /* 39 */
    {QFT_BASE_ZG_HANKEL,{-.777,.72,1.38,1.311}}, /* 40 */
    {QFT_BASE_ZG_BERNOULLI,{-.91,.664,.21,.97}}, /* 41 */
    {QFT_BASE_ZG_WREATH,{-1.29,.49,1.385,1.15}}, /* 42 */
    {QFT_BASE_ZG_TREE,{-.905,.692,1.5,.64}}, /* 43 */
    {QFT_BASE_ZG_PRIME,{-1.41,.749,1.478,.81}}, /* 44 */
    {QFT_BASE_ZG_SPIRAL,{.945,.759,.57,.72}}, /* 45 */
    {QFT_BASE_ZG_GRADED,{1.55,.719,1.954,.77}}, /* 46 */
    {QFT_BASE_ZG_CONCENTRIC,{.881,.747,.323,.85}}, /* 47 */
    {QFT_BASE_ZG_CRYSTAL,{.04,.57,.96,1.63}}, /* 48 */
    {QFT_BASE_ZG_RESONANCE,{-1.25,.68,.97,.98}}, /* 49 */
    {QFT_BASE_ZG_EULER,{.482,.724,1.98,.76}}, /* 50 */
    {QFT_BASE_ZG_HANKEL,{1.196,.761,.927,.69}}, /* 51 */
    {QFT_BASE_ZG_SPIRAL,{-.97,.666,1.305,.98}}, /* 52 */
    {QFT_BASE_ZG_BERNOULLI,{1.293,.72,1.45,.64}}, /* 53 */
    {QFT_BASE_ZG_GRADED,{-2.805,.681,.676,.71}}, /* 54 */
    {QFT_BASE_ZG_WREATH,{-.94,.78,.746,1.90}}, /* 55 */
    {QFT_BASE_ZG_CRYSTAL,{.965,.748,1.72,.72}}, /* 56 */
    {QFT_BASE_ZG_TREE,{.326,.702,.025,.12}}, /* 57 */
    {QFT_BASE_ZG_CONCENTRIC,{-.993,.692,1.14,.632}}, /* 58 */
    {QFT_BASE_ZG_PRIME,{1.17,.724,1.893,.94}}, /* 59 */
    {QFT_BASE_ZG_RESONANCE,{2.22,.751,1.14,.21}}, /* 60 */
    {QFT_BASE_ZG_WREATH,{.511,.616,.62,2.09}}, /* 61 */
    {QFT_BASE_ZG_GRADED,{2.97,.68,1.26,.55}}, /* 62 */
    {QFT_BASE_ZG_SPIRAL,{-.622,.687,1.652,1.56}}, /* 63 */
    {QFT_BASE_ZG_HANKEL,{-.541,.785,1.60,.74}}, /* 64 */
    {QFT_BASE_ZG_EULER,{-.71,.709,1.871,.36}}, /* 65 */
    {QFT_BASE_ZG_BERNOULLI,{.21,.73,1.84,.46}}, /* 66 */
    {QFT_BASE_ZG_PRIME,{1.66,.697,1.52,.47}}, /* 67 */
    {QFT_BASE_ZG_TREE,{1.173,.731,.82,1.53}}, /* 68 */
    {QFT_BASE_ZG_CONCENTRIC,{.392,.714,.842,.856}}, /* 69 */
    {QFT_BASE_ZG_CRYSTAL,{-.83,.679,1.89,.825}}, /* 70 */
    {QFT_BASE_ZG_MOBIUS,{-.7,.706,1.11,.86}}, /* 71 */
    {QFT_BASE_ZG_WREATH,{1.475,.81,1.06,.47}}, /* 72 */
    {QFT_BASE_ZG_RESONANCE,{-2.78,.622,1.563,1.233}}, /* 73 */
    {QFT_BASE_ZG_SPIRAL,{.043,.639,.71,.98}}, /* 74 */
    {QFT_BASE_ZG_HANKEL,{.18,.696,.72,1.46}}, /* 75 */
    {QFT_BASE_ZG_CONCENTRIC,{.712,.77,1.94,.903}}, /* 76 */
    {QFT_BASE_ZG_GRADED,{.049,.71,1.68,.71}}, /* 77 */
    {QFT_BASE_ZG_EULER,{1.025,.744,1.12,1.071}}, /* 78 */
    {QFT_BASE_ZG_BERNOULLI,{-1.35,.75,1.7,.49}}, /* 79 */
    {QFT_BASE_ZG_PRIME,{-2.77,.679,1.921,1.02}}, /* 80 */
    {QFT_BASE_ZG_SPIRAL,{-1.19,.68,1.829,.85}}, /* 81 */
    {QFT_BASE_ZG_TREE,{.133,.56,1.775,1.72}}, /* 82 */
    {QFT_BASE_ZG_WREATH,{.864,.787,.91,.77}}, /* 83 */
    {QFT_BASE_ZG_EULER,{-.035,.746,1.93,.265}}, /* 84 */
    {QFT_BASE_ZG_RESONANCE,{-.33,.735,.46,.522}}, /* 85 */
    {QFT_BASE_ZG_HANKEL,{.869,.764,.195,.671}}, /* 86 */
    {QFT_BASE_ZG_CRYSTAL,{.492,.681,.184,.691}}, /* 87 */
    {QFT_BASE_ZG_GRADED,{-1.025,.711,1.317,.488}}, /* 88 */
    {QFT_BASE_ZG_CONCENTRIC,{1.168,.782,.526,.726}}, /* 89 */
    {QFT_BASE_ZG_PRIME,{2.19,.643,1.12,1.21}}, /* 90 */
    {QFT_BASE_ZG_BERNOULLI,{-.365,.663,1.065,.92}}, /* 91 */
    {QFT_BASE_ZG_CONCENTRIC,{-.698,.628,1.812,.794}}, /* 92 */
    {QFT_BASE_ZG_GRADED,{.629,.674,1.65,1.12}}, /* 93 */
    {QFT_BASE_ZG_WREATH,{-.84,.676,.671,1.935}}, /* 94 */
    {QFT_BASE_ZG_SPIRAL,{.283,.769,.42,.073}}, /* 95 */
    {QFT_BASE_ZG_RESONANCE,{3.121,.68,1.987,.39}}, /* 96 */
    {QFT_BASE_ZG_PRIME,{.871,.698,1.621,.86}}, /* 97 */
    {QFT_BASE_ZG_CRYSTAL,{.012,.603,1.14,1.455}}, /* 98 */
    {QFT_BASE_ZG_HANKEL,{-.981,.795,.813,1.16}}, /* 99 */
    {QFT_BASE_ZG_CONCENTRIC,{.054,.694,1.00,.832}}, /* 100 */
};
_Static_assert(sizeof zg_presets/sizeof *zg_presets==ZG_GALLERY_COUNT,"gallery count");
static inline unsigned zg_gallery_id(unsigned i) {
    return i<ZG_GALLERY_COUNT?zg_presets[i].id:0;
}
static inline ZgParameters zg_gallery_parameters(unsigned i) {
    return i<ZG_GALLERY_COUNT?zg_presets[i].p:(ZgParameters){0};
}
static inline double zg_gallery_exposure(unsigned i){
    switch(zg_gallery_id(i)){
    case QFT_BASE_ZG_WREATH: return 1.65;
    case QFT_BASE_ZG_HANKEL: return 1.72;
    case QFT_BASE_ZG_BERNOULLI: return 1.24;
    default: return 1.;
    }
}
#endif
