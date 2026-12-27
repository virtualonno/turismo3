#ifndef INCLUDE_GAME_RACEPAUSE_H
#define INCLUDE_GAME_RACEPAUSE_H

#include "common/types.h"
#include "game/fwd.h"

struct RacePause {
    /* base PauseBase layout unresolved */
    struct RacePause_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACEPAUSE_H */
