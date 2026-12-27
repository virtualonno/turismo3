#ifndef INCLUDE_GAME_PSPORT_H
#define INCLUDE_GAME_PSPORT_H

#include "common/types.h"
#include "game/fwd.h"

struct PSPort {
    /* base PortBase layout unresolved */
    struct PSPort_vtbl *vt;
};

#endif /* INCLUDE_GAME_PSPORT_H */
