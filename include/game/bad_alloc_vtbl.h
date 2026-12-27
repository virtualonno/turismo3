#ifndef INCLUDE_GAME_BAD_ALLOC_VTBL_H
#define INCLUDE_GAME_BAD_ALLOC_VTBL_H

#include "common/types.h"

struct bad_alloc_vtbl {
    void *slots[2];
};

#endif /* INCLUDE_GAME_BAD_ALLOC_VTBL_H */
