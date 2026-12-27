#ifndef INCLUDE_GAME_RACEROUNDTACHOMETERBASE_H
#define INCLUDE_GAME_RACEROUNDTACHOMETERBASE_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceRoundTachometerBase {
    /* base RaceMeterBase layout unresolved */
    struct RaceRoundTachometerBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACEROUNDTACHOMETERBASE_H */
