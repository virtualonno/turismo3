#ifndef INCLUDE_GAME_RACEDISPLAYEVENTBASE_H
#define INCLUDE_GAME_RACEDISPLAYEVENTBASE_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceDisplayEventBase {
    struct RaceDisplayEventBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACEDISPLAYEVENTBASE_H */
