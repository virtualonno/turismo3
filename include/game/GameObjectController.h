#ifndef INCLUDE_GAME_GAMEOBJECTCONTROLLER_H
#define INCLUDE_GAME_GAMEOBJECTCONTROLLER_H

#include "common/types.h"
#include "game/fwd.h"

struct GameObjectController {
    /* base GameObjectList layout unresolved */
    struct GameObjectController_vtbl *vt;
};

#endif /* INCLUDE_GAME_GAMEOBJECTCONTROLLER_H */
