#ifndef INCLUDE_GAME_RACERESULTBASE_H
#define INCLUDE_GAME_RACERESULTBASE_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceResultBase {
    struct RaceResultBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACERESULTBASE_H */
