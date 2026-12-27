#ifndef INCLUDE_GAME_FADEOUTTRANSITIONOBJECT_H
#define INCLUDE_GAME_FADEOUTTRANSITIONOBJECT_H

#include "common/types.h"
#include "game/fwd.h"

struct FadeoutTransitionObject {
    /* base TransitionObject layout unresolved */
    struct FadeoutTransitionObject_vtbl *vt;
};

#endif /* INCLUDE_GAME_FADEOUTTRANSITIONOBJECT_H */
