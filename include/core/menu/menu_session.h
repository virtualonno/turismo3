#ifndef GT3_CORE_MENU_MENU_SESSION_H
#define GT3_CORE_MENU_MENU_SESSION_H

#include "core/garage/session_profile.h"
#include "core/garage/game_status_view.h"
#include "core/race/race_entry.h"

namespace gt2k_menu {

/* A car the menus hand to a race. */
struct SessionCar {
    void *links[4];
    EntryCarSpec spec;
    EntryCarSpec *entry() { return &spec; }
};

/* Where the player left the menus, kept in the game status. */
struct MenuSession {
    SessionProfile profile;
    char raceName[0xc4 - sizeof(SessionProfile)];
    int mode;
    int raceMode;
    int arcadeMode;
    int garageCars[2];
    unsigned char carSlotStorage[0x540 - 0xd8];
    SessionCar *battleCars[2];
};

static inline MenuSession *session() {
    return reinterpret_cast<MenuSession *>(
        reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x307c8);
}

} // namespace gt2k_menu

#endif
