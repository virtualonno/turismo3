#ifndef CORE_REWARDS_SAVED_GAME_H
#define CORE_REWARDS_SAVED_GAME_H

#include "core/garage/game_status_view.h"
#include "core/race/saved_garage.h"

namespace gt2k_menu {

// The career that the prizes are added to.
static inline SavedGarage *savedGame() {
    return reinterpret_cast<SavedGarage *>(gt2k_game::getGameStatus());
}

static inline long long currentCredits() { return savedGame()->status.money; }

} // namespace gt2k_menu

#endif
