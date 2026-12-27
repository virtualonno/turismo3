#ifndef CORE_CAMERA_CAMERA_DIRECTOR_H
#define CORE_CAMERA_CAMERA_DIRECTOR_H

// The shot bank as its fades, wipes and demo playback see it.
struct CameraDirectorState {
    unsigned char pad000[572];
    float fadeFrame, fadeLength, fadeScale;
    int wipeFrame;
    float wipeLength, wipeColor, wipeMode, wipeScale;
    float cutFrame, cutLength, cutColor, cutMode;
    float blendWeight, blendMode;
    int lastCar;
    unsigned char pad278[0x960c - 632];
    int cueFrame;
    int pad9610;
    int demoFrame, demoCar;
    unsigned char pad961c[0x9628 - 0x961c];
    signed char paused, finished, replaying, showing, enabled, hidden, active, pad962f;
    float effectsLevel, musicLevel;
    int fieldRate;

    void reset();
};

#endif
