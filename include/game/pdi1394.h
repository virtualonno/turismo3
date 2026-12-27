#ifndef INCLUDE_GAME_PDI1394_H
#define INCLUDE_GAME_PDI1394_H

#include "common/types.h"
#include "game/fwd.h"

struct pdi1394 {
    struct pdi1394_vtbl *vt;
};

#endif /* INCLUDE_GAME_PDI1394_H */
