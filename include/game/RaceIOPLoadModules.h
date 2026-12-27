#ifndef INCLUDE_GAME_RACEIOPLOADMODULES_H
#define INCLUDE_GAME_RACEIOPLOADMODULES_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceIOPLoadModules {
    /* base IOPLoadModuleBase layout unresolved */
    struct RaceIOPLoadModules_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACEIOPLOADMODULES_H */
