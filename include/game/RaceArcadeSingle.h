#ifndef INCLUDE_GAME_RACEARCADESINGLE_H
#define INCLUDE_GAME_RACEARCADESINGLE_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
#include "game/RaceBase.h"

struct RaceArcadeSingle : RaceBase {
    virtual ~RaceArcadeSingle();
};
#else
struct RaceArcadeSingle {
    /* base RaceArcade layout unresolved */
    struct RaceArcadeSingle_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACEARCADESINGLE_H */
