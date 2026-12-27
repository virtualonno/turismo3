#ifndef INCLUDE_GT2K_MENU_GT2K_MENU_GARAGEBUTTONLIST_H
#define INCLUDE_GT2K_MENU_GT2K_MENU_GARAGEBUTTONLIST_H

#include "common/types.h"
#include "gt2k_menu/fwd.h"

struct gt2k_menu__GarageButtonList {
    /* base gt2k_menu__ButtonList layout unresolved */
    struct gt2k_menu__GarageButtonList_vtbl *vt;
    unsigned char _pad_4[172];
    struct gt2k_menu__GarageButtonList_vtbl_0xb0 *vt_off_0xb0;
};

#endif /* INCLUDE_GT2K_MENU_GT2K_MENU_GARAGEBUTTONLIST_H */
