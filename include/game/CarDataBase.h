#ifndef INCLUDE_GAME_CARDATABASE_H
#define INCLUDE_GAME_CARDATABASE_H

#include "common/types.h"
#include "game/fwd.h"

struct CarDataBase {
    struct CarDataBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_CARDATABASE_H */
