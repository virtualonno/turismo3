#ifndef INCLUDE_GAME_LINEOUTTRANSITIONOBJECT_H
#define INCLUDE_GAME_LINEOUTTRANSITIONOBJECT_H

#include "common/types.h"
#include "game/fwd.h"

struct LineoutTransitionObject {
    /* base TransitionObject layout unresolved */
    struct LineoutTransitionObject_vtbl *vt;
};

#endif /* INCLUDE_GAME_LINEOUTTRANSITIONOBJECT_H */
