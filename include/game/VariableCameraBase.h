#ifndef INCLUDE_GAME_VARIABLECAMERABASE_H
#define INCLUDE_GAME_VARIABLECAMERABASE_H

#include "common/types.h"
#include "game/fwd.h"

struct VariableCameraBase {
    /* base CameraBase layout unresolved */
    struct VariableCameraBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_VARIABLECAMERABASE_H */
