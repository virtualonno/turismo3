#ifndef INCLUDE_GAME_BAD_EXCEPTION_H
#define INCLUDE_GAME_BAD_EXCEPTION_H

#include "common/types.h"
#include "game/fwd.h"

struct bad_exception {
    /* base exception layout unresolved */
    struct bad_exception_vtbl *vt;
};

#endif /* INCLUDE_GAME_BAD_EXCEPTION_H */
