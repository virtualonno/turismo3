#ifndef INCLUDE_GAME_UNITARENABASE_H
#define INCLUDE_GAME_UNITARENABASE_H

#include "common/types.h"
#include "game/fwd.h"

struct _UnitArenaBase {
    struct _UnitArenaBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_UNITARENABASE_H */
