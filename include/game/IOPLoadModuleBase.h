#ifndef INCLUDE_GAME_IOPLOADMODULEBASE_H
#define INCLUDE_GAME_IOPLOADMODULEBASE_H

#include "common/types.h"
#include "game/fwd.h"

struct IOPLoadModuleBase {
    struct IOPLoadModuleBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_IOPLOADMODULEBASE_H */
