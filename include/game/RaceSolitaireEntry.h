#ifndef INCLUDE_GAME_RACESOLITAIREENTRY_H
#define INCLUDE_GAME_RACESOLITAIREENTRY_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
extern "C" {
void constructRaceEntryPs2(void *) __asm__("__12RaceEntryPS2");
void destroyRaceEntryPs2(void *, int);
}

struct SolitaireEntryLifetime {
    unsigned char head[28];
    const void *vtable;
    unsigned char tail[28];
    SolitaireEntryLifetime() { constructRaceEntryPs2(this); }
    ~SolitaireEntryLifetime() { destroyRaceEntryPs2(this, 0); }
};

class RaceSolitaireEntry : public SolitaireEntryLifetime {
    unsigned char solitaireData[28];
    int state;
    int count;
public:
    RaceSolitaireEntry();
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
};
#else
struct RaceSolitaireEntry {
    /* base RaceEntryPS2 layout unresolved */
    struct RaceSolitaireEntry_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACESOLITAIREENTRY_H */
