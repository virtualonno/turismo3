#ifndef INCLUDE_GAME_EXCEPTION_H
#define INCLUDE_GAME_EXCEPTION_H

#include "common/types.h"
#include "game/fwd.h"

struct exception {
    struct exception_vtbl *vt;
};

#endif /* INCLUDE_GAME_EXCEPTION_H */
