#ifndef GT3_CORE_MENU_ARCADE_PROGRESS_H
#define GT3_CORE_MENU_ARCADE_PROGRESS_H

#include "core/menu/records_menu_arg.h"

namespace gt2k_menu {

/* How far the player has opened the arcade courses. */
struct ArcadeProgress {
    unsigned char pad_0x00[68];
    int courseLevel;
};

static inline ArcadeProgress *arcadeProgress() {
    return reinterpret_cast<ArcadeProgress *>(gt2k_game::getGameStatus());
}

} // namespace gt2k_menu

#endif
