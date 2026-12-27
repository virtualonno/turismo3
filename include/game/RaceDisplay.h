#ifndef INCLUDE_GAME_RACEDISPLAY_H
#define INCLUDE_GAME_RACEDISPLAY_H

#include "common/types.h"
#include "game/fwd.h"

#if defined(__cplusplus) && defined(GT3_EMIT_RACE_LICENSE_DISPLAY_RTTI)
#include "core/hud/race_display_base.h"
struct RaceDisplay : RaceDisplayBase {
    virtual void _rtti_key();
};
#else
struct RaceDisplay {
    /* base RaceDisplayBase layout unresolved */
    struct RaceDisplay_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACEDISPLAY_H */
