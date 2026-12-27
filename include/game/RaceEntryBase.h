#ifndef INCLUDE_GAME_RACEENTRYBASE_H
#define INCLUDE_GAME_RACEENTRYBASE_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceEntryBase {
    struct RaceEntryBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACEENTRYBASE_H */
