#ifndef INCLUDE_GAME_RACEARCADEINFORMATION_H
#define INCLUDE_GAME_RACEARCADEINFORMATION_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceArcadeInformation {
    /* base RaceSinglePlayerInformation layout unresolved */
    struct RaceArcadeInformation_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACEARCADEINFORMATION_H */
