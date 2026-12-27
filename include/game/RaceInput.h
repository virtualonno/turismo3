#ifndef INCLUDE_GAME_RACEINPUT_H
#define INCLUDE_GAME_RACEINPUT_H

#include "common/types.h"
#include "game/fwd.h"

#if defined(__cplusplus) && defined(GT3_EMIT_RACE_INPUT_RTTI)
#include "core/system/control.h"
struct RaceInput : Control {
    virtual ~RaceInput() {}
};
#else
struct RaceInput {
    /* base Control layout unresolved */
    struct RaceInput_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACEINPUT_H */
