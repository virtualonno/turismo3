#ifndef INCLUDE_GAME_RACELINKBATTLE_H
#define INCLUDE_GAME_RACELINKBATTLE_H

#include "game/fwd.h"

#ifdef __cplusplus
#include "game/RaceBasic.h"
#include "gt3/edition_manifest.h"

// A race between linked consoles. A pause has to be agreed over the link in both directions.
class RaceLinkBattle : public RaceBasic {
public:
    enum LinkState { Running, Pausing, Resuming, Disconnected };

    unsigned char battleState[GT3_LINK_BATTLE_STATE_END - 0xc8c0];
    int linkState;
    int pauseReason;
    unsigned char reservedLink[4];
    int pauseRequested;

    virtual ~RaceLinkBattle();
    void drawLinkWarning() __asm__("drawLinkWarning__Fv");
};
#else
struct RaceLinkBattle {
    /* base RaceBattleT_8 layout unresolved */
    struct RaceLinkBattle_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACELINKBATTLE_H */
