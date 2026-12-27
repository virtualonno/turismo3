#ifndef CORE_RACE_ENGINE_VOICES_H
#define CORE_RACE_ENGINE_VOICES_H

#include "core/system/sound_instrument.h"

struct ShotRace;

struct EngineVoices {
    int active;
    InstrumentVoice tires[5];
    InstrumentVoice *slide;
    InstrumentVoice engine, intake, exhaust;
    float reverb;

    EngineVoices();
    ~EngineVoices();
    void start();
    void update(ShotRace *race);
    void stop();
};

#endif
