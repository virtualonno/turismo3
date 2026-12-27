#ifndef INCLUDE_GT2K_MENU_GT2K_MENU_MEMORYCARDOPERATIONMENU_H
#define INCLUDE_GT2K_MENU_GT2K_MENU_MEMORYCARDOPERATIONMENU_H

#include "common/types.h"
#include "gt2k_menu/fwd.h"

struct gt2k_menu__MemorycardOperationMenu {
    /* base gt2k_menu__MemorycardLayerMenu layout unresolved */
    struct gt2k_menu__MemorycardOperationMenu_vtbl *vt;
    unsigned char _pad_4[8];
    struct gt2k_menu__MemorycardOperationMenu_vtbl_0xc *vt_off_0xc;
};

#endif /* INCLUDE_GT2K_MENU_GT2K_MENU_MEMORYCARDOPERATIONMENU_H */
