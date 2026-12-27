#ifndef INCLUDE_GAME_GTSOUNDINSTRUMENT_H
#define INCLUDE_GAME_GTSOUNDINSTRUMENT_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
#include "core/system/sound_instrument.h"
#else
struct GTSOUNDINSTRUMENT {
    int fixed;
    unsigned char *buffer;
    unsigned size, capacity, address, sampleSize, limit;
    struct GTSOUNDINSTRUMENT_vtbl *vt;
};
#endif
#endif
