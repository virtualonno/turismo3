#ifndef INCLUDE_GAME_RACEODOMETER_H
#define INCLUDE_GAME_RACEODOMETER_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceOdometer {
    /* base RaceDisplayObjectBase layout unresolved */
    struct RaceOdometer_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACEODOMETER_H */
