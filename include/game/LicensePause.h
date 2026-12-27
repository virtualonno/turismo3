#ifndef INCLUDE_GAME_LICENSEPAUSE_H
#define INCLUDE_GAME_LICENSEPAUSE_H

#include "common/types.h"
#include "game/fwd.h"

struct LicensePause {
    /* base RacePauseWithRetry layout unresolved */
    struct LicensePause_vtbl *vt;
};

#endif /* INCLUDE_GAME_LICENSEPAUSE_H */
