#ifndef CORE_RACE_PAUSE_WINDOW_COPIES_H
#define CORE_RACE_PAUSE_WINDOW_COPIES_H

#include "game/RaceMenuWindow.h"

// Every pause unit carries its own copies of the inline window destructor and
// the type accessors of the window classes it instantiates.
struct RaceMenuWindowStorage {
    void *layer;
    int root[9], enabled;
    const int *dispatch;
};

extern "C" {
extern const int windowDispatch[] __asm__("_vt$14RaceMenuWindow");
extern int selectWindowType[4] __asm__("__ti20RaceMenuSelectWindow");
extern int windowType[4] __asm__("__ti14RaceMenuWindow");
extern int layerType[2] __asm__("__ti13RaceMenuLayer");
void destroyRaceMenuLayer(RaceMenuLayer *layer, int flags) __asm__("_$_13RaceMenuLayer");
void *raceMenuWindowType() __asm__("__tf14RaceMenuWindow");
void *raceMenuLayerType() __asm__("__tf13RaceMenuLayer");
void __rtti_si(void *type, const char *name, void *base);
}

#endif
