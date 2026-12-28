#ifndef CORE_CAMERA_CAMERA_DIRECTOR_H
#define CORE_CAMERA_CAMERA_DIRECTOR_H

#include "core/camera/shot_bank.h"

// The shot bank as its fades, wipes and demo playback see it.
struct CameraDirectorState {
    void *dispatch;
    float viewport[7];
    float origin[2];
    unsigned char cameraState[532];
    float fadeFrame, fadeLength, fadeScale;
    int overrideBounds;
    float wipeLength, wipeColor, wipeMode, wipeScale;
    float cutFrame, projectionLevel, cutColor, cutMode;
    float blendWeight, blendMode;
    int lastCar;
    unsigned char viewState[136];
    ShotChannel channels[4];
    int frameCounter;
    short controlled[4];
    int cueFrame;
    int demoActive;
    int demoFrame, demoCar;
    unsigned seed;
    int cue;
    float cueTime;
    signed char paused, finished, replaying, showing, enabled, hidden, active;
    float effectsLevel, musicLevel;
    int fieldRate;

    void reset();
};

#endif
