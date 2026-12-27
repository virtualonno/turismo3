#ifndef INCLUDE_GAME_RACEVALUEDISPLAYBASE_H
#define INCLUDE_GAME_RACEVALUEDISPLAYBASE_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceValueDisplayBase {
    /* base RaceDisplayObjectBase layout unresolved */
    struct RaceValueDisplayBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACEVALUEDISPLAYBASE_H */
