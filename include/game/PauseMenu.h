#ifndef INCLUDE_GAME_PAUSEMENU_H
#define INCLUDE_GAME_PAUSEMENU_H

#include "common/types.h"
#include "game/fwd.h"

struct PauseMenu {
    /* base RaceMenuSelectWindow layout unresolved */
    struct PauseMenu_vtbl *vt;
};

#endif /* INCLUDE_GAME_PAUSEMENU_H */
