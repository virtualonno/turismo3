#ifndef GT3_CORE_RACE_RACE_ENTRY_HELPERS_H
#define GT3_CORE_RACE_RACE_ENTRY_HELPERS_H

#ifdef __GNUG__
#pragma interface
#endif

struct EngineSoundBank {
    unsigned char voices[2000];
    unsigned baseAddress;
    void reserveSamples();
};

extern "C" inline void *identityCarModelPtr(void *player) {
    return player;
}

#endif
