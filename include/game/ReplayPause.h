#ifndef INCLUDE_GAME_REPLAYPAUSE_H
#define INCLUDE_GAME_REPLAYPAUSE_H

#include "common/types.h"
#include "game/fwd.h"

struct ReplayPause {
    /* base PauseBase layout unresolved */
    struct ReplayPause_vtbl *vt;
};

#endif /* INCLUDE_GAME_REPLAYPAUSE_H */
