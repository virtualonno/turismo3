#ifndef INCLUDE_GAME_DYNAMICENVMAPCAMERA_H
#define INCLUDE_GAME_DYNAMICENVMAPCAMERA_H

#include "common/types.h"
#include "game/fwd.h"

struct DynamicEnvmapCamera {
    /* base CameraBase layout unresolved */
    struct DynamicEnvmapCamera_vtbl *vt;
};

#endif /* INCLUDE_GAME_DYNAMICENVMAPCAMERA_H */
