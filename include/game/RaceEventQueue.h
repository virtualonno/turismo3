#ifndef INCLUDE_GAME_RACEEVENTQUEUE_H
#define INCLUDE_GAME_RACEEVENTQUEUE_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceEventQueue {
    struct RaceEventQueue_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACEEVENTQUEUE_H */
