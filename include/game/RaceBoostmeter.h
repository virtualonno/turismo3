#ifndef INCLUDE_GAME_RACEBOOSTMETER_H
#define INCLUDE_GAME_RACEBOOSTMETER_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceBoostmeter {
    /* base RaceRoundMeterBase layout unresolved */
    struct RaceBoostmeter_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACEBOOSTMETER_H */
