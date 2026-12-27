#ifndef CORE_RACE_CAR_SOUND_H
#define CORE_RACE_CAR_SOUND_H

#include "game/EngineSound.h"

extern pdispu2::Sound *copyInstrumentSound(pdispu2::Sound *dst, const pdispu2::Sound *src);

struct SoundPanner {
    signed char mirrorLeft, mirrorRight;
    float side, height, front, distance;
};

struct ChannelPlayback : pdispu2::Sound {
    ChannelPlayback();
    ChannelPlayback &operator=(const ChannelPlayback &other) {
        copyInstrumentSound(this, &other);
        return *this;
    }
};

struct SoundChannel {
    SoundPanner panner;
    ChannelPlayback playback;
    EngineSound sound;
};

struct SoundEffect {
    SoundPanner panner;
    InstrumentVoice voice;
};

// Assignment is the compiler's own: it copies each channel and effect in turn.
struct CarSound {
    SoundPanner master;
    SoundChannel channels[3];
    SoundEffect effects[32];
    int effectCount;
    unsigned baseAddress;
    char enginePath[32], exhaustPath[32];
    int playing;

    CarSound();
    ~CarSound();
    void start();
    void stop();
};

#endif
