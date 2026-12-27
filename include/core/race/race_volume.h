#ifndef CORE_RACE_RACE_VOLUME_H
#define CORE_RACE_RACE_VOLUME_H

#include "gt3/edition_manifest.h"

struct SoundLevels {
    float effects, music;
};

// The race volume follows the option flags, one word longer in the Japanese release.
struct RaceVolumeOptions {
    unsigned char options[GT3_RACE_VOLUME_OPTIONS_SIZE];
    SoundLevels levels;
};

#endif
