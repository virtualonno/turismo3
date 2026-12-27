#ifndef INCLUDE_GAME_RIGIDBODYMANAGER_H
#define INCLUDE_GAME_RIGIDBODYMANAGER_H

#include "common/types.h"
#include "game/fwd.h"

struct RigidBodyManager {
    struct RigidBodyManager_vtbl *vt;
};

#endif /* INCLUDE_GAME_RIGIDBODYMANAGER_H */
