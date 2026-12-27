#ifndef INCLUDE_GAME_STEERINGPSPORT_H
#define INCLUDE_GAME_STEERINGPSPORT_H

#include "common/types.h"
#include "game/fwd.h"

struct SteeringPSPort {
    /* base PortBase layout unresolved */
    struct SteeringPSPort_vtbl *vt;
};

#endif /* INCLUDE_GAME_STEERINGPSPORT_H */
