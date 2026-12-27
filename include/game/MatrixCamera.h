#ifndef INCLUDE_GAME_MATRIXCAMERA_H
#define INCLUDE_GAME_MATRIXCAMERA_H

#include "common/types.h"
#include "game/fwd.h"

struct MatrixCamera {
    /* base VariableCameraBase layout unresolved */
    struct MatrixCamera_vtbl *vt;
};

#endif /* INCLUDE_GAME_MATRIXCAMERA_H */
