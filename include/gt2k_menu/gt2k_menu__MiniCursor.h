#ifndef INCLUDE_GT2K_MENU_GT2K_MENU_MINICURSOR_H
#define INCLUDE_GT2K_MENU_GT2K_MENU_MINICURSOR_H

#include "common/types.h"
#include "gt2k_menu/fwd.h"

struct gt2k_menu__MiniCursor {
    /* base gt2k_menu__Item layout unresolved */
    struct gt2k_menu__MiniCursor_vtbl *vt;
};

#endif /* INCLUDE_GT2K_MENU_GT2K_MENU_MINICURSOR_H */
