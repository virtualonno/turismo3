#ifndef INCLUDE_GAME_CONTROL_H
#define INCLUDE_GAME_CONTROL_H

#include "common/types.h"
#include "game/fwd.h"

struct Control {
    struct Control_vtbl *vt;
};

#endif /* INCLUDE_GAME_CONTROL_H */
