#ifndef INCLUDE_GT2K_MENU_GT2K_MENU_ITEM_H
#define INCLUDE_GT2K_MENU_GT2K_MENU_ITEM_H

#include "common/types.h"
#include "gt2k_menu/fwd.h"

struct gt2k_menu__Item {
    /* base gt2k_menu__Image layout unresolved */
    struct gt2k_menu__Item_vtbl *vt;
};

#endif /* INCLUDE_GT2K_MENU_GT2K_MENU_ITEM_H */
