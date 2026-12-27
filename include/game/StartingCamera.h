#ifndef INCLUDE_GAME_STARTINGCAMERA_H
#define INCLUDE_GAME_STARTINGCAMERA_H

#include "common/types.h"
#include "game/fwd.h"

struct StartingCamera {
    /* base PasslineCamera layout unresolved */
    struct StartingCamera_vtbl *vt;
};

#endif /* INCLUDE_GAME_STARTINGCAMERA_H */
