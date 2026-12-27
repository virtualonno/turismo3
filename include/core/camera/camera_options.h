#ifndef CORE_CAMERA_CAMERA_OPTIONS_H
#define CORE_CAMERA_CAMERA_OPTIONS_H

#include "gt3/edition_manifest.h"

// The view options of the saved game, one word further on in the Japanese release.
struct CameraOptions {
    unsigned char options[GT3_CAMERA_OPTIONS_SIZE];
    int preset;
    int modes[16];
    float effects, music;
    int onboardShots[2];
};

#endif
