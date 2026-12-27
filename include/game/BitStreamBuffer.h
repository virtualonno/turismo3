#ifndef INCLUDE_GAME_BITSTREAMBUFFER_H
#define INCLUDE_GAME_BITSTREAMBUFFER_H

#include "common/types.h"
#include "game/fwd.h"

struct BitStreamBuffer {
    struct BitStreamBuffer_vtbl *vt;
};

#endif /* INCLUDE_GAME_BITSTREAMBUFFER_H */
