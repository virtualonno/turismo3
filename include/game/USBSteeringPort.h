#ifndef INCLUDE_GAME_USBSTEERINGPORT_H
#define INCLUDE_GAME_USBSTEERINGPORT_H

#include "common/types.h"
#include "game/fwd.h"

struct USBSteeringPort {
    /* base PortBase layout unresolved */
    struct USBSteeringPort_vtbl *vt;
};

#endif /* INCLUDE_GAME_USBSTEERINGPORT_H */
