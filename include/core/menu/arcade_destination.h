#ifndef GT3_CORE_MENU_ARCADE_DESTINATION_H
#define GT3_CORE_MENU_ARCADE_DESTINATION_H

#include "core/garage/game_status_view.h"

namespace gt2k_menu {

// The part of the saved menu selection that says which arcade page to open next.
struct ArcadeDestination {
    char settings[196];
    int page;
};

static inline ArcadeDestination *destination() {
    return reinterpret_cast<ArcadeDestination *>(reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x307c8);
}

} // namespace gt2k_menu

#endif
