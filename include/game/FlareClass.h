#ifndef INCLUDE_GAME_FLARECLASS_H
#define INCLUDE_GAME_FLARECLASS_H

#include "common/types.h"
#include "game/fwd.h"

struct FlareClass {
    struct FlareClass_vtbl *vt;
};

#endif /* INCLUDE_GAME_FLARECLASS_H */
