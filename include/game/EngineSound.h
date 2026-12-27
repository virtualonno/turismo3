#ifndef INCLUDE_GAME_ENGINESOUND_H
#define INCLUDE_GAME_ENGINESOUND_H

#ifdef __cplusplus
#include "core/system/sound_instrument.h"
#include "gt3/edition.h"
#else
#include "game/GTSOUNDINSTRUMENT.h"
#endif

#ifdef __cplusplus
struct EngineSound : GTSOUNDINSTRUMENT {
    GTSOUNDINSTRUMENT *next;
    struct Samples {
        unsigned char bytes[256];
    } samples;

    EngineSound();
    virtual ~EngineSound();
    virtual void onLoaded();
    // Japan copies EngineSound via default memberwise copy; later releases define operator=.
#if GT3_ENGINE_SOUND_SAMPLE_COPY
    EngineSound &operator=(const GTSOUNDINSTRUMENT &);
    EngineSound &operator=(const EngineSound &);
#endif
    void setNext(GTSOUNDINSTRUMENT *);
};
#else
struct EngineSound {
    struct GTSOUNDINSTRUMENT instrument;
    struct GTSOUNDINSTRUMENT *next;
    unsigned char samples[256];
};
#endif

#endif
