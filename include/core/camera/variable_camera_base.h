#ifndef CORE_CAMERA_VARIABLE_CAMERA_BASE_H
#define CORE_CAMERA_VARIABLE_CAMERA_BASE_H

#include "core/camera/shot_bank.h"
#include "core/system/virtual_slot.h"

struct VariableCameraBaseState {
    const VirtualSlot *dispatch;
    signed char type;
    signed char subtype;
    short flags;
    unsigned char cameraHeader[56];
    float matrix[16];
    float scale[2];
    float zoom[2];
    ShotVector position[2];
    ShotVector look[2];
    float distance[2];
    int updated;
    int active;
    unsigned frameCounter;
    float blendWeight;
    int shotMode;
    union {
        int shotCount;
        int timerOne;
    };
    int timerTwo;
    int stateFlags;
    unsigned char flagsTail[8];
    unsigned seed;
};

#endif
