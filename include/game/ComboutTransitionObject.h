#ifndef INCLUDE_GAME_COMBOUTTRANSITIONOBJECT_H
#define INCLUDE_GAME_COMBOUTTRANSITIONOBJECT_H

#include "common/types.h"
#include "game/fwd.h"

struct ComboutTransitionObject {
    /* base TransitionObject layout unresolved */
    struct ComboutTransitionObject_vtbl *vt;
};

#endif /* INCLUDE_GAME_COMBOUTTRANSITIONOBJECT_H */
