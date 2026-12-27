#ifndef INCLUDE_GAME_RACEBGMPS2_H
#define INCLUDE_GAME_RACEBGMPS2_H

#include "common/types.h"
#include "game/fwd.h"

#if defined(__cplusplus) && defined(GT3_EMIT_RACE_PS2_BASE_RTTI)
#include "core/race/race_music.h"
#include "game/RaceBGMBase.h"
struct RaceBGMPS2 : RaceBGMBase {
    virtual ~RaceBGMPS2() {}
};

#ifdef __GNUG__
#pragma interface
#endif

struct RaceBgmVolumeField {
    unsigned char base[400];
    float volume;
    unsigned char tail[4];
};

inline void RaceMusic::setSettings(const MusicSettings &settings) {
    *reinterpret_cast<MusicSettings *>(&current) = settings;
}

inline unsigned long racePs2DepthOfFieldPtr(unsigned int param_0) {
    return (int)(param_0 + 1448);
}

inline void RaceMusic::saveSettings() {
    *reinterpret_cast<MusicSettings *>(&saved) = *reinterpret_cast<MusicSettings *>(&current);
}

inline void setRaceBgmVolume(unsigned int param_0, float param_1) {
    ((RaceBgmVolumeField *)param_0)->volume = param_1;
}
#else
struct RaceBGMPS2 {
    /* base RaceBGMBase layout unresolved */
    struct RaceBGMPS2_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACEBGMPS2_H */
