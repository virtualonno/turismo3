#ifndef INCLUDE_GAME_IEEE1394PORT_VTBL_H
#define INCLUDE_GAME_IEEE1394PORT_VTBL_H

#include "common/types.h"

struct IEEE1394Port_vtbl {
    void *slots[6];
};

#endif /* INCLUDE_GAME_IEEE1394PORT_VTBL_H */
