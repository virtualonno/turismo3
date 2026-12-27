#ifndef INCLUDE_GAME_IEEE1394PORT_H
#define INCLUDE_GAME_IEEE1394PORT_H

#include "common/types.h"
#include "game/fwd.h"

struct IEEE1394Port {
    /* base PortBase layout unresolved */
    struct IEEE1394Port_vtbl *vt;
};

#endif /* INCLUDE_GAME_IEEE1394PORT_H */
