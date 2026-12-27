#ifndef INCLUDE_GAME_RACEENTRYPS2_H
#define INCLUDE_GAME_RACEENTRYPS2_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
#include "core/race/race_entry.h"

class RaceEntryPS2 : public RaceEntryBase {
    RaceEntryCar *slots[7];
public:
    RaceEntryPS2();
#ifdef GT3_EMIT_RACE_PS2_BASE_RTTI
    virtual void destroySlot(int flags) __asm__("destroyRaceEntryPs2");
#else
    virtual ~RaceEntryPS2();
#endif
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
};
#else
struct RaceEntryPS2 {
    /* base RaceEntryBase layout unresolved */
    struct RaceEntryPS2_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACEENTRYPS2_H */
