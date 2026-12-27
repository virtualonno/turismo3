#ifndef INCLUDE_GAME_PRIZEBASE_H
#define INCLUDE_GAME_PRIZEBASE_H

#include "common/types.h"
#include "game/fwd.h"

struct PrizeBase {
    struct PrizeBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_PRIZEBASE_H */
