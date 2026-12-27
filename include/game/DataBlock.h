#ifndef INCLUDE_GAME_DATABLOCK_H
#define INCLUDE_GAME_DATABLOCK_H

#include "common/types.h"
#include "game/fwd.h"

struct DataBlock {
    struct DataBlock_vtbl *vt;
};

#endif /* INCLUDE_GAME_DATABLOCK_H */
