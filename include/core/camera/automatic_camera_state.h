#ifndef CORE_CAMERA_AUTOMATIC_CAMERA_STATE_H
#define CORE_CAMERA_AUTOMATIC_CAMERA_STATE_H

#include "core/system/virtual_slot.h"

struct AutomaticCameraState {
    const VirtualSlot *dispatch;
    signed char mode, previousMode;
    unsigned char cameraBody[250];
    int index;
    unsigned seed;
};

#endif
