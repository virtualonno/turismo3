#ifndef INCLUDE_GAME_RACEONBOARDSPEEDMETER_H
#define INCLUDE_GAME_RACEONBOARDSPEEDMETER_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceOnboardSpeedmeter {
    /* base RaceRoundMeter layout unresolved */
    struct RaceOnboardSpeedmeter_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACEONBOARDSPEEDMETER_H */
