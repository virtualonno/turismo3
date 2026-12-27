#ifndef INCLUDE_GAME_TYPE_INFO_H
#define INCLUDE_GAME_TYPE_INFO_H

#include "common/types.h"
#include "game/fwd.h"

struct type_info {
    struct type_info_vtbl *vt;
};

#endif /* INCLUDE_GAME_TYPE_INFO_H */
