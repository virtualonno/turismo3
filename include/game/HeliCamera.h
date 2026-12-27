#ifndef INCLUDE_GAME_HELICAMERA_H
#define INCLUDE_GAME_HELICAMERA_H

#include "common/types.h"
#include "game/fwd.h"

struct HeliCamera {
    /* base AutomountCamera layout unresolved */
    struct HeliCamera_vtbl *vt;
};

#endif /* INCLUDE_GAME_HELICAMERA_H */
