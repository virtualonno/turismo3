#ifndef INCLUDE_GAME_TYPE_INFO_VTBL_H
#define INCLUDE_GAME_TYPE_INFO_VTBL_H

#include "common/types.h"

struct type_info_vtbl {
    void *slots[1];
};

#endif /* INCLUDE_GAME_TYPE_INFO_VTBL_H */
