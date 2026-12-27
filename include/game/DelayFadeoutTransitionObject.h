#ifndef INCLUDE_GAME_DELAYFADEOUTTRANSITIONOBJECT_H
#define INCLUDE_GAME_DELAYFADEOUTTRANSITIONOBJECT_H

#include "common/types.h"
#include "game/fwd.h"

struct DelayFadeoutTransitionObject {
    /* base TransitionObject layout unresolved */
    struct DelayFadeoutTransitionObject_vtbl *vt;
};

#endif /* INCLUDE_GAME_DELAYFADEOUTTRANSITIONOBJECT_H */
