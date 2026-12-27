#ifndef INCLUDE_GAME_RACESINGLEPLAYER_H
#define INCLUDE_GAME_RACESINGLEPLAYER_H

#include "game/fwd.h"

#ifdef __cplusplus
#include "core/race/race_mode_layout.h"
#include "game/RaceBasic.h"

// A race for one player, whose driving is recorded and can be replayed.
class RaceSinglePlayer : public RaceBasic {
public:
    unsigned char displayState[displayedModeSize - 0xc8c0];
    RaceInputHeader driving;
};
#else
struct RaceSinglePlayer {
    /* base RaceBasicWithRaceDisplay layout unresolved */
    struct RaceSinglePlayer_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACESINGLEPLAYER_H */
