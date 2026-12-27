#ifndef INCLUDE_GT2K_MENU_GT2K_MENU_OBJECT_H
#define INCLUDE_GT2K_MENU_GT2K_MENU_OBJECT_H

#include "common/types.h"
#include "gt2k_menu/fwd.h"

struct gt2k_menu__Object {
    struct gt2k_menu__Object_vtbl *vt;
};

#endif /* INCLUDE_GT2K_MENU_GT2K_MENU_OBJECT_H */
