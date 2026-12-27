#ifndef INCLUDE_GAME_TRANSITIONOBJECT_H
#define INCLUDE_GAME_TRANSITIONOBJECT_H

#include "common/types.h"
#include "game/fwd.h"

struct TransitionObject {
    /* base GameObject layout unresolved */
    struct TransitionObject_vtbl *vt;
};

#endif /* INCLUDE_GAME_TRANSITIONOBJECT_H */
