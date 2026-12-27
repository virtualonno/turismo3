#ifndef INCLUDE_GAME_RACEGTMODEINFORMATION_H
#define INCLUDE_GAME_RACEGTMODEINFORMATION_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
#include "core/race/race_entry.h"
#include "game/RaceInformation.h"

class RaceGTmodeInformation : public RaceInformation {
    int options[2];
    EntryCarSpec car;

public:
    virtual ~RaceGTmodeInformation();
    void selectCar(unsigned long id);
};
#else
struct RaceGTmodeInformation {
    /* base RaceInformation layout unresolved */
    struct RaceGTmodeInformation_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACEGTMODEINFORMATION_H */
