#ifndef QFT_STRUCTURE_MAP_H
#define QFT_STRUCTURE_MAP_H

#include "qft_base.h"
#include "qft_packing.h"
#include "qft_golay.h"
#include "qft_baker.h"
#include "qft_sponge.h"
#include "qft_admission_orbit.h"
#include "qft_admission_shell.h"

/* Passed by value through the HIP kernel-argument buffer. */
typedef struct {
    unsigned candidate;
    union {
        QftPackingMap packing;
        QftGolayMap golay;
        QftBakerMap baker;
        QftSpongeMap sponge;
        QftAdmissionOrbitMap admission_orbit;
        QftAdmissionShellMap admission_shell;
    } model;
} QftStructureMap;

#endif
