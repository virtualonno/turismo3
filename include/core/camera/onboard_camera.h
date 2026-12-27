#ifndef CORE_CAMERA_ONBOARD_CAMERA_H
#define CORE_CAMERA_ONBOARD_CAMERA_H

#include "core/camera/camera_motion.h"
#include "core/camera/shot_bank.h"

struct DrivingInput;

// The camera mounted on the car: one of two fixed mounts, or a shot from the car's own list.
struct OnBoardCamera : ShotView {
    enum { RearView = 0x10000, SwitchMount = 0x20000, PreviousShot = 0x40000, NextShot = 0x80000 };
    enum { OnBoardShot = 8 };

    int index;
    float fov;
    unsigned mirrored : 8, : 8, selectable : 8, showsBonnet : 8;
    CameraSpring sway, heave;
    unsigned seed;
    CameraShake pitchShake, yawShake;
    CameraSpring yawJolt, pitchJolt;
    float speedRatio;
    CameraSequence *sequence;
    int carIndex;

    virtual float weight();
    virtual int resolvedMode();
    virtual void updateView(CameraTarget *target);

    int updateMotion(ShotRace *race, DrivingInput *input, ShotState *state);
};

#endif
