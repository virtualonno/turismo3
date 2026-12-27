#ifndef INCLUDE_GAME_BAD_ALLOC_H
#define INCLUDE_GAME_BAD_ALLOC_H

#include "common/types.h"
#include "game/fwd.h"

struct bad_alloc {
    /* base exception layout unresolved */
    struct bad_alloc_vtbl *vt;
};

#endif /* INCLUDE_GAME_BAD_ALLOC_H */
