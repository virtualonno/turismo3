#ifndef CORE_CAMERA_SHOT_TRANSITION_H
#define CORE_CAMERA_SHOT_TRANSITION_H

struct ShotTransition {
    unsigned char header[8];
    short parameters[7];
    short mode;
    unsigned char pad18[40];
    float x, y, z;
    unsigned char pad4c[40];
    int savedParameters[7];
    short savedMode, saved;
    float savedX, savedY, savedZ;
    unsigned char pada0[48];
    short remaining, duration;

    void save();
    float progress();
    int targetIndex();
    int savedPosition(float *outX, float *outY, float *outZ);
};

extern "C" void resetShotTime(ShotTransition *state);
extern "C" void refreshShot(ShotTransition *state);

#endif
