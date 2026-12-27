#ifndef INCLUDE_GAME_GARAGECAR_H
#define INCLUDE_GAME_GARAGECAR_H

#include "common/types.h"
#include "game/fwd.h"

struct GarageCar {
    /* base CarInformation layout unresolved */
    /* base gt2k_menu__Cell_GarageCar layout unresolved */
    struct GarageCar_vtbl *vt;
    unsigned char _pad_4[12];
    struct GarageCar_vtbl_0x10 *vt_off_0x10;
};

#endif /* INCLUDE_GAME_GARAGECAR_H */
