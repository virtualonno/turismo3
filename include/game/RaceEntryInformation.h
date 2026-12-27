#ifndef INCLUDE_GAME_RACEENTRYINFORMATION_H
#define INCLUDE_GAME_RACEENTRYINFORMATION_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceEntryInformation {
    /* base CarEquipments layout unresolved */
    unsigned char _base_CarEquipments[464];
    struct RaceEntryInformation_vtbl_0x1d0 *vt_off_0x1d0;
};

#endif /* INCLUDE_GAME_RACEENTRYINFORMATION_H */
