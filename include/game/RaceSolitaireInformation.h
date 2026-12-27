#ifndef INCLUDE_GAME_RACESOLITAIREINFORMATION_H
#define INCLUDE_GAME_RACESOLITAIREINFORMATION_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
#include "core/race/race_entry.h"
#include "game/RaceInformation.h"

class RaceSolitaireInformation : public RaceInformation {
    unsigned long carId;
    int colorIndex;
    int options[3];
    EntryCarSpec car;

public:
    virtual ~RaceSolitaireInformation();
    int selectCar(unsigned long id);
    void selectColor(int index);
    void setFirstOption(int value);
    void setSecondOption(int value);
    void setThirdOption(int value);
};
#else
struct RaceSolitaireInformation {
    /* base RaceInformation layout unresolved */
    struct RaceSolitaireInformation_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACESOLITAIREINFORMATION_H */
