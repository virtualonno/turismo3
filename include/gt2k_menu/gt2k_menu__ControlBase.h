#ifndef INCLUDE_GT2K_MENU_GT2K_MENU_CONTROLBASE_H
#define INCLUDE_GT2K_MENU_GT2K_MENU_CONTROLBASE_H

#include "common/types.h"
#include "gt2k_menu/fwd.h"

struct gt2k_menu__ControlBase {
    struct gt2k_menu__ControlBase_vtbl *vt;
};

#endif /* INCLUDE_GT2K_MENU_GT2K_MENU_CONTROLBASE_H */
