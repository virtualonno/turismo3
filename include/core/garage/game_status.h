#ifndef CORE_GARAGE_GAME_STATUS_H
#define CORE_GARAGE_GAME_STATUS_H

#include "core/garage/status_slots.h"
#include "core/race/saved_garage.h"

namespace gt2k_game {

/* The game status as GameStatusObj lays it out: what a save file holds, then the session. */
struct GameStatusData : SavedGarage {
    int reserved[2];
    StatusSlots session;
};

} // namespace gt2k_game

#endif
