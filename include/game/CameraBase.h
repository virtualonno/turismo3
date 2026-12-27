#ifndef INCLUDE_GAME_CAMERABASE_H
#define INCLUDE_GAME_CAMERABASE_H

#include "common/types.h"
#include "game/fwd.h"

struct CameraBase {
    struct CameraBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_CAMERABASE_H */
