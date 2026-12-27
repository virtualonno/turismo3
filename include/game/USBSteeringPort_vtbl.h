#ifndef INCLUDE_GAME_USBSTEERINGPORT_VTBL_H
#define INCLUDE_GAME_USBSTEERINGPORT_VTBL_H

#include "common/types.h"

struct USBSteeringPort_vtbl {
    void *slots[6];
};

#endif /* INCLUDE_GAME_USBSTEERINGPORT_VTBL_H */
