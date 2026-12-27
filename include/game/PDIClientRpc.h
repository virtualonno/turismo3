#ifndef INCLUDE_GAME_PDICLIENTRPC_H
#define INCLUDE_GAME_PDICLIENTRPC_H

#include "common/types.h"
#include "game/fwd.h"

struct PDIClientRpc {
    struct PDIClientRpc_vtbl *vt;
};

#endif /* INCLUDE_GAME_PDICLIENTRPC_H */
