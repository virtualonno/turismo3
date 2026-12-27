#ifndef INCLUDE_GAME_RACEDATABASE_H
#define INCLUDE_GAME_RACEDATABASE_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceDataBase {
    /* base CarDataBase layout unresolved */
    struct RaceDataBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACEDATABASE_H */
