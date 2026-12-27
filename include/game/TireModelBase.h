#ifndef INCLUDE_GAME_TIREMODELBASE_H
#define INCLUDE_GAME_TIREMODELBASE_H

#include "common/types.h"
#include "game/fwd.h"

struct TireModelBase {
    struct TireModelBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_TIREMODELBASE_H */
