#ifndef INCLUDE_GAME_BAD_CAST_H
#define INCLUDE_GAME_BAD_CAST_H

#include "common/types.h"
#include "game/fwd.h"

struct bad_cast {
    /* base exception layout unresolved */
    struct bad_cast_vtbl *vt;
};

#endif /* INCLUDE_GAME_BAD_CAST_H */
