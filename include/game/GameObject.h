#ifndef INCLUDE_GAME_GAMEOBJECT_H
#define INCLUDE_GAME_GAMEOBJECT_H

#include "common/types.h"
#include "game/fwd.h"

struct GameObject {
    struct GameObject_vtbl *vt;
};

#endif /* INCLUDE_GAME_GAMEOBJECT_H */
