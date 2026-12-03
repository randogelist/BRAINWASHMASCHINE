#ifndef QFT_BASE_H
#define QFT_BASE_H

enum {
    QFT_BASE_CRITICAL_DUAL=1, QFT_BASE_HALLEY=2, QFT_BASE_SEXTIC=3,
    QFT_BASE_JULIA=4, QFT_BASE_MCMULLEN=5, QFT_BASE_PHOENIX=6,
    QFT_BASE_GASKET=7, QFT_BASE_LATTES=8, QFT_BASE_CAYLEY=9,
    /* Historical slot 2 remains available to the --forced benchmark. */
    QFT_BASE_FORCED_ADMISSION=0x10002
};

#endif
