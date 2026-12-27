#ifndef INCLUDE_GAME_LOGGERCAMERA_H
#define INCLUDE_GAME_LOGGERCAMERA_H

#include "common/types.h"
#include "game/fwd.h"

struct LoggerCamera {
    /* base VariableCameraBase layout unresolved */
    struct LoggerCamera_vtbl *vt;
};

#endif /* INCLUDE_GAME_LOGGERCAMERA_H */
