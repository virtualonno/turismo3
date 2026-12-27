#ifndef CORE_RACE_CAMERA_SLOTS_H
#define CORE_RACE_CAMERA_SLOTS_H

struct CameraSlot {
    int flags;
};

extern CameraSlot cameraSlots[4];

CameraSlot *cameraSlot(int index);

struct CameraSlotOwner {
    CameraSlot *slot(int index);
};

struct CameraOrigin {
    unsigned char prefix[2444];
    float x, y;
};

struct CameraTrack {
    float x, y, previousX, previousY;
    float deltaX, deltaY, elapsed;

    void reset(const CameraOrigin *origin);
};

#endif
