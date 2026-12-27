#ifndef INCLUDE_GAME_RACEROUNDMETERBASE_H
#define INCLUDE_GAME_RACEROUNDMETERBASE_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceRoundMeterBase {
    /* base RaceMeterBase layout unresolved */
    struct RaceRoundMeterBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACEROUNDMETERBASE_H */
