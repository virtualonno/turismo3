#ifndef INCLUDE_GAME_EXCEPTION_VTBL_H
#define INCLUDE_GAME_EXCEPTION_VTBL_H

#include "common/types.h"

struct exception_vtbl {
    void *slots[2];
};

#endif /* INCLUDE_GAME_EXCEPTION_VTBL_H */
