#ifndef INCLUDE_GAME_TIREPACKET_H
#define INCLUDE_GAME_TIREPACKET_H

#include "common/types.h"
#include "game/fwd.h"

struct TirePacket {
    struct TirePacket_vtbl *vt;
};

#endif /* INCLUDE_GAME_TIREPACKET_H */
