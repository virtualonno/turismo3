#ifndef INCLUDE_GAME_BAD_TYPEID_H
#define INCLUDE_GAME_BAD_TYPEID_H

#include "common/types.h"
#include "game/fwd.h"

struct bad_typeid {
    /* base exception layout unresolved */
    struct bad_typeid_vtbl *vt;
};

#endif /* INCLUDE_GAME_BAD_TYPEID_H */
