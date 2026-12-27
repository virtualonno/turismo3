#ifndef INCLUDE_GAME_RACECOURSE_H
#define INCLUDE_GAME_RACECOURSE_H

#include "common/types.h"
#include "game/fwd.h"

struct RaceCourse {
    struct RaceCourse_vtbl *vt;
};

#endif /* INCLUDE_GAME_RACECOURSE_H */
