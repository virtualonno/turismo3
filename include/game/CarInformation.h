#ifndef INCLUDE_GAME_CARINFORMATION_H
#define INCLUDE_GAME_CARINFORMATION_H

#include "common/types.h"
#include "game/fwd.h"

struct CarInformation {
    /* base CarEquipments layout unresolved */
    /* base CarSaveInformation layout unresolved */
    unsigned char _pad_0[464];
    struct CarInformation_vtbl_0x1d0 *vt_off_0x1d0;
};

#endif /* INCLUDE_GAME_CARINFORMATION_H */
