#ifndef CORE_MENU_ARCADE_LABELS_H
#define CORE_MENU_ARCADE_LABELS_H

#include "core/menu/arcade_control.h"

namespace gt2k_menu {

struct ArcadeLabels : ArcadeControl {
    const char *carKey(int player, int index);
    const char *carResource(const char *key);
    void formatCarMini(char *out, int index, int player);
    void selectByName(const char *name);
};

} // namespace gt2k_menu

#endif
