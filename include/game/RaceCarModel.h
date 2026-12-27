#ifndef INCLUDE_GAME_RACECARMODEL_H
#define INCLUDE_GAME_RACECARMODEL_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceCarModel {
    struct RaceCarModel_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACECARMODEL_H */
