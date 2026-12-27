#ifndef INCLUDE_GAME_CAMERAMANAGER_H
#define INCLUDE_GAME_CAMERAMANAGER_H

#include "common/types.h"
#include "game/fwd.h"

struct CameraManager {
    /* base RaceCameraBase layout unresolved */
    struct CameraManager_vtbl *vt;
};

#endif /* INCLUDE_GAME_CAMERAMANAGER_H */
