#ifndef INCLUDE_GAME_PORTBASE_H
#define INCLUDE_GAME_PORTBASE_H

#include "common/types.h"
#include "game/fwd.h"

struct PortBase {
    struct PortBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_PORTBASE_H */
