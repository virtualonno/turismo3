#ifndef INCLUDE_GAME_PASSLINECAMERA_H
#define INCLUDE_GAME_PASSLINECAMERA_H

#include "common/types.h"
#include "game/fwd.h"

struct PasslineCamera {
    /* base VariableCameraBase layout unresolved */
    struct PasslineCamera_vtbl *vt;
};

#endif /* INCLUDE_GAME_PASSLINECAMERA_H */
