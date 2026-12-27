#ifndef CORE_CAMERA_DESIGNER_CAMERA_STATE_H
#define CORE_CAMERA_DESIGNER_CAMERA_STATE_H

#include "core/system/virtual_slot.h"

struct DesignerCameraState {
    const VirtualSlot *dispatch;
    signed char mode;
    signed char previousMode;
    unsigned char pad06[240 - 6];
    int holdFrames;
    unsigned char padf4[266 - 244];
    unsigned char mirrored;
    unsigned char pad10b[2680 - 267];
    int shotMode;
    unsigned shotFlags;
    unsigned char pada80[10];
    unsigned char resetPending;

    void setPreviousMode(int value) { previousMode = value; }
};

#endif
