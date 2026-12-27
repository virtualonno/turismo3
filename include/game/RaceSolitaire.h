#ifndef INCLUDE_GAME_RACESOLITAIRE_H
#define INCLUDE_GAME_RACESOLITAIRE_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
#include "game/RacePS2Base.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

// The PS2 and basic race stages between RaceBase and this class are not
// separated yet; their slots hold their places by number.
struct RaceSolitaire : RacePS2Base {
    unsigned char session[GT3_SOLITAIRE_SESSION_SIZE - sizeof(RacePS2Base)];
    float frameSeconds;

    virtual void v57(); virtual void v58();
    // Attaches the recorded input behind the header.
    virtual void loadReplayInput(void *replay);
    virtual void openReplay(int comparison, void *replay);

    // Only the European logger calls these: the first entry takes on the
    // replayed car's settings while its log is shown.
    void applyReplayedCarSettings();
    void restoreDriverCarSettings();
};

#if GT3_REPLAY_FULL_CAR_SETTINGS
#define LOGGER_RACE_BEGIN(race, organization, useReplayedCar) \
    RaceSolitaire *(race) = dynamic_cast<RaceSolitaire *>((organization)->race); \
    if (useReplayedCar) (race)->applyReplayedCarSettings()
#define LOGGER_RACE_RESOLVE(race, organization)
#define LOGGER_RACE_END(race, useReplayedCar) \
    if (useReplayedCar) (race)->restoreDriverCarSettings()
#else
#define LOGGER_RACE_BEGIN(race, organization, useReplayedCar) \
    RaceSolitaire *(race)
#define LOGGER_RACE_RESOLVE(race, organization) \
    (race) = dynamic_cast<RaceSolitaire *>((organization)->race)
#define LOGGER_RACE_END(race, useReplayedCar)
#endif

#else
struct RaceSolitaire {
    /* base RaceBasic layout unresolved */
    struct RaceSolitaire_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACESOLITAIRE_H */
