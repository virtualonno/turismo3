#ifndef CORE_CAMERA_SHOT_CAR_H
#define CORE_CAMERA_SHOT_CAR_H

// Car geometry used to position a course camera relative to the axles.
struct MapCar {
    char carHeader[16];
    float frontExtent, rearExtent, width;
    char bodyState[72];
    float centerOffset;
    char simulationState[5048 - 104];
    short lap;

    float positionX(float) const;
    float positionY(float) const;
    float positionZ(float) const;
    float currentX() const;
    float currentY() const;
    float currentZ() const;
    float pitch(float) const;
    float heading(float) const;
    float roll(float) const;
    float progress(float) const;
};

struct ShotLink {
    char header[12];
    ShotLink *previous, *next;
    int index;
    MapCar *car;
};

struct ShotList {
    int count;
    char listStorage[16];
    ShotLink *first, *last;
};

struct CameraTarget : ShotLink {};

struct ShotBank;
extern "C" int shotCarHasStatus3(ShotBank *, ShotLink *);

#endif
