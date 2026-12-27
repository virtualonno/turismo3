#ifndef INCLUDE_GAME_GAMEOBJECTLIST_H
#define INCLUDE_GAME_GAMEOBJECTLIST_H

#include "common/types.h"
#include "game/fwd.h"

struct GameObjectList {
    /* base GameObject layout unresolved */
    struct GameObjectList_vtbl *vt;
};

#endif /* INCLUDE_GAME_GAMEOBJECTLIST_H */
