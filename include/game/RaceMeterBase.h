#ifndef INCLUDE_GAME_RACEMETERBASE_H
#define INCLUDE_GAME_RACEMETERBASE_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceMeterBase {
    /* base RaceDisplayObjectBase layout unresolved */
    struct RaceMeterBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACEMETERBASE_H */
