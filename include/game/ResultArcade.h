#ifndef INCLUDE_GAME_RESULTARCADE_H
#define INCLUDE_GAME_RESULTARCADE_H

#include "common/types.h"
#include "game/fwd.h"

struct ResultArcade {
    /* base RaceResultBase layout unresolved */
    struct ResultArcade_vtbl *vt;
};

#endif /* INCLUDE_GAME_RESULTARCADE_H */
