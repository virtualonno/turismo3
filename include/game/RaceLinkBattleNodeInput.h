#ifndef INCLUDE_GAME_RACELINKBATTLENODEINPUT_H
#define INCLUDE_GAME_RACELINKBATTLENODEINPUT_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
#include "core/race/race_input.h"

struct LinkSettings;
struct LinkNodeRecord;

#ifdef GT3_EMIT_RACE_LINK_BATTLE_RTTI
#ifdef __GNUG__
#pragma interface
#endif
struct RaceLinkBattleNodeInput : RaceInput {
    union {
        LinkSettings *node;
        LinkNodeRecord *record;
    };
    virtual void destroySlot(int flags) __asm__("release__23RaceLinkBattleNodeInputi");
    void setNode(LinkNodeRecord *rec) { record = rec; }
    virtual unsigned char *nodeInputBlock() __asm__("inputBlock__23RaceLinkBattleNodeInput");
};
#else
struct RaceLinkBattleNodeInput : RaceInputHeader {
    union {
        LinkSettings *node;
        LinkNodeRecord *record;
    };
    virtual ~RaceLinkBattleNodeInput();
    void release(int flags);
    void setNode(LinkNodeRecord *rec);
    unsigned char *inputBlock();
};
#endif
#else
struct RaceLinkBattleNodeInput {
    /* base RaceInput layout unresolved */
    struct RaceLinkBattleNodeInput_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACELINKBATTLENODEINPUT_H */
