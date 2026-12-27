#ifndef INCLUDE_GAME_RACELICENSEDISPLAY_H
#define INCLUDE_GAME_RACELICENSEDISPLAY_H

#include "common/types.h"
#include "game/fwd.h"

#if defined(__cplusplus) && defined(GT3_EMIT_RACE_LICENSE_DISPLAY_RTTI)
#include "game/RaceDisplay.h"
struct RaceLicenseDisplay : RaceDisplay {
    virtual ~RaceLicenseDisplay() {}
};
#else
struct RaceLicenseDisplay {
    /* base RaceDisplay layout unresolved */
    struct RaceLicenseDisplay_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACELICENSEDISPLAY_H */
