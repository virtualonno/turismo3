#ifndef INCLUDE_GT2K_MENU_GT2K_MENU_GARAGEBUTTON_H
#define INCLUDE_GT2K_MENU_GT2K_MENU_GARAGEBUTTON_H

#include "common/types.h"
#include "gt2k_menu/fwd.h"

struct gt2k_menu__GarageButton {
    /* base gt2k_menu__Button layout unresolved */
    struct gt2k_menu__GarageButton_vtbl *vt;
    unsigned char _pad_4[252];
    struct gt2k_menu__GarageButton_vtbl_0x100 *vt_off_0x100;
};

#endif /* INCLUDE_GT2K_MENU_GT2K_MENU_GARAGEBUTTON_H */
