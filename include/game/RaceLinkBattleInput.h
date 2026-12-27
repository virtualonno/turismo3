#ifndef INCLUDE_GAME_RACELINKBATTLEINPUT_H
#define INCLUDE_GAME_RACELINKBATTLEINPUT_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
#ifdef GT3_EMIT_RACE_LINK_BATTLE_RTTI
#include "core/system/control.h"
#endif

struct LinkNodeRecord {
    unsigned char header[0x638];
    unsigned char input[1];
};

#ifdef GT3_EMIT_RACE_LINK_BATTLE_RTTI
struct RaceInput : Control {
    unsigned char inputState[0x148 - 0xc4];
    virtual void destroySlot(int flags);
    virtual void finishFrame() __asm__("mapButtons__18MappedDrivingInput");
    virtual unsigned char *nodeInputBlock() __asm__("raceInputStatus__Fv");
};

#ifdef __GNUG__
#pragma interface
#endif

class RaceLinkBattleInput : public RaceInput {
    LinkNodeRecord *node;

public:
    virtual void destroySlot(int flags) __asm__("release__19RaceLinkBattleInputi");
    virtual void sample() __asm__("linkBattleInputSample");
    void setNode(LinkNodeRecord *record);
    void releaseNode(int flags) __asm__("release__23RaceLinkBattleNodeInputi");
    virtual unsigned char *nodeInputBlock() __asm__("inputBlock__19RaceLinkBattleInput");
};

inline void RaceLinkBattleInput::setNode(LinkNodeRecord *record) {
    node = record;
}

extern "C" void destroyRaceInputHeaderRaw(void *, int) __asm__("_$_15RaceInputHeader");
inline void RaceLinkBattleInput::releaseNode(int flags) {
    destroyRaceInputHeaderRaw(this, flags);
}
#else
struct LinkInputHeaderRaw {
    unsigned char state[0xc0];
    const void *dispatch;
    unsigned char inputState[0x148 - 0xc4];
};

class RaceLinkBattleInput : public LinkInputHeaderRaw {
    LinkNodeRecord *node;

public:
    RaceLinkBattleInput();
    void release(int flags);
    void setNode(LinkNodeRecord *record);
    unsigned char *inputBlock();
};
#endif
#else
struct RaceLinkBattleInput {
    /* base RaceInput layout unresolved */
    struct RaceLinkBattleInput_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACELINKBATTLEINPUT_H */
