#ifndef INCLUDE_GAME_RESULTFREERUN_H
#define INCLUDE_GAME_RESULTFREERUN_H

#include "common/types.h"
#include "game/fwd.h"

struct ResultFreeRun {
    /* base ResultImplementRecords layout unresolved */
    struct ResultFreeRun_vtbl *vt;
};

#endif /* INCLUDE_GAME_RESULTFREERUN_H */
