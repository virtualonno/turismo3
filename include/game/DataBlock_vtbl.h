#ifndef INCLUDE_GAME_DATABLOCK_VTBL_H
#define INCLUDE_GAME_DATABLOCK_VTBL_H

#include "common/types.h"

struct DataBlock_vtbl {
    void *slots[1];
};

#endif /* INCLUDE_GAME_DATABLOCK_VTBL_H */
