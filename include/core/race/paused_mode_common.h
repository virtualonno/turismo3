#ifndef GT3_CORE_RACE_PAUSED_MODE_COMMON_H
#define GT3_CORE_RACE_PAUSED_MODE_COMMON_H

#include "core/system/virtual_slot.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

#define MT_MODE_OFF(us, jp, eu) GT3_SELECT_EDITION(us, jp, eu)

struct PauseMenuView {
    int elapsed, timeout;
    const VirtualSlot *vtable;
};

struct MachineTestResult {
    void shortenDelay() __asm__("shortenDelay__17ResultMachineTest");
};

struct MachineTestCarView {
    unsigned char physicsState[0x1464];
    unsigned char onTrack;
    unsigned char poseAndSteer[0x16ac - 0x1465];
    float speed;
};

struct MachineTestEntry {
    unsigned char entryHeader[24];
    MachineTestCarView *car;
};

struct MachineTestEntries {
    unsigned char listHeader[8];
    MachineTestEntry **entries;
};

struct MachineTestQueue {
    void post(int type, int value, int lifetime) __asm__("post__14RaceEventQueueiii");
};

struct MachineTestOrg {
    unsigned char orgHeader[24];
    MachineTestEntries *entry;
    unsigned char orgState[132 - 28];
    MachineTestQueue queue;
};

struct MachineTestDisplay {
    unsigned char hudState[0xa478];
    unsigned char overlayByte;
    void clearOverlay() { overlayByte = 0; }
};

struct PausedModeDispatch {
    const VirtualSlot *vtable;
    void *view() {
        const VirtualSlot &slot = vtable[26];
        return reinterpret_cast<void *(*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    void change(int state) {
        const VirtualSlot &slot = vtable[35];
        reinterpret_cast<void (*)(void *, int)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, state);
    }
    void resume() {
        const VirtualSlot &slot = vtable[37];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct PausedMode : PausedModeDispatch {
    MachineTestOrg *org;
    unsigned char raceState[0x9784 - 8];
    int finished;
    unsigned char replayState[0xc880 - 0x9788];
    PauseMenuView *menu;
    unsigned char menuState[MT_MODE_OFF(0x21800, 0x1b800, 0x21c00) - 0xc884];
    int subMode;                       // US 0x21800, JP 0x1b800, EU 0x21c00
    unsigned char subModeState[MT_MODE_OFF(0x2f9e0, 0x2c9e0, 0x2fde0) - MT_MODE_OFF(0x21804, 0x1b804, 0x21c04)];
    MachineTestResult result;          // US 0x2f9e0, JP 0x2c9e0, EU 0x2fde0
    unsigned char resultState[MT_MODE_OFF(0x30218, 0x2d218, 0x30618) - MT_MODE_OFF(0x2f9e1, 0x2c9e1, 0x2fde1)];
    MachineTestDisplay display;        // US 0x30218, EU 0x30618 (+ 0xa478)
    unsigned char displayTail[MT_MODE_OFF(0x48a40, 0x3fa2c, 0x48e40) - MT_MODE_OFF(0x3a691, 0x37691, 0x3aa91)];
    int stopped;                       // US 0x48a40, JP 0x3fa2c, EU 0x48e40
};

#endif
