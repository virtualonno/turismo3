#ifndef INCLUDE_GAME_SIMPLECAMERABASE_H
#define INCLUDE_GAME_SIMPLECAMERABASE_H

#include "common/types.h"
#include "game/fwd.h"

struct SimpleCameraBase {
    /* base CameraBase layout unresolved */
    struct SimpleCameraBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_SIMPLECAMERABASE_H */
