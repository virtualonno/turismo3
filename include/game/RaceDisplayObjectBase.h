#ifndef INCLUDE_GAME_RACEDISPLAYOBJECTBASE_H
#define INCLUDE_GAME_RACEDISPLAYOBJECTBASE_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceDisplayObjectBase {
    struct RaceDisplayObjectBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACEDISPLAYOBJECTBASE_H */
