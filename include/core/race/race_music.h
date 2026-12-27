#ifndef CORE_RACE_RACE_MUSIC_H
#define CORE_RACE_RACE_MUSIC_H

#include "core/garage/garage_records.h"
#include "game/RaceBGMBase.h"

struct MusicSettings {
    unsigned long data[130];
};

// The playlist in use, and the copy each race start keeps of it.
struct RaceMusic : RaceBGMBase {
    int active;
    int count;
    int tracks[32];
    float levels[32];
    int states[32];
    float volume;
    int volumePad;
    BgmPlaylist current, saved;

    RaceMusic() __asm__("constructRaceBGM__FP13MessageHeader");
    virtual ~RaceMusic();
    void reset(float level);
    void pause();
    void resume();
    void saveSettings();
    void setSettings(const MusicSettings &settings);
    void copyPlaylist(const BgmPlaylist &settings) { current = settings; }
    void copySavedPlaylist() { saved = current; }
};

#endif
