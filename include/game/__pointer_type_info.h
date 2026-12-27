#ifndef INCLUDE_GAME_POINTER_TYPE_INFO_H
#define INCLUDE_GAME_POINTER_TYPE_INFO_H

#include "common/types.h"
#include "game/fwd.h"

struct __pointer_type_info {
    /* base type_info layout unresolved */
    struct __pointer_type_info_vtbl *vt;
};

#endif /* INCLUDE_GAME_POINTER_TYPE_INFO_H */
