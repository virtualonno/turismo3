#ifndef INCLUDE_GAME_MINIPRIZE_H
#define INCLUDE_GAME_MINIPRIZE_H

#include "common/types.h"
#include "game/fwd.h"

struct MiniPrize {
    /* base PrizeBase layout unresolved */
    struct MiniPrize_vtbl *vt;
};

#endif /* INCLUDE_GAME_MINIPRIZE_H */
