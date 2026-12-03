#ifndef QFT_REVIEW_BATCH_H
#define QFT_REVIEW_BATCH_H

#include "../logic/qft_base.h"

enum { QFT_REVIEW_BATCH_SIZE=5 };
static const unsigned qft_review_batch_ids[QFT_REVIEW_BATCH_SIZE]={
    QFT_BASE_WEDGE_CLOVER,QFT_BASE_WEDGE_MIRROR,QFT_BASE_WEDGE_ECHO,
    QFT_BASE_WEDGE_FOLD,QFT_BASE_WEDGE_GATE
};

#endif
