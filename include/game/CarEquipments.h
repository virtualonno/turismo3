#ifndef INCLUDE_GAME_CAREQUIPMENTS_H
#define INCLUDE_GAME_CAREQUIPMENTS_H

#include "common/types.h"
#include "game/fwd.h"

struct CarEquipments {
    /* base CarDataBase layout unresolved */
    /* base CarSaveEquipments layout unresolved */
    unsigned char _pad_0[464];
    struct CarEquipments_vtbl_0x1d0 *vt_off_0x1d0;
};

#endif /* INCLUDE_GAME_CAREQUIPMENTS_H */
