#ifndef CORE_RACE_BATTLE_MODE_COMMON_H
#define CORE_RACE_BATTLE_MODE_COMMON_H

#include "core/system/virtual_slot.h"
#include "race_modes.h"

struct BattleReplayFile {
    unsigned char header[0x1918];
    int players;
    unsigned char payload[1];
};

struct BattleReplayHost {
    const VirtualSlot *vtable;
    void singleView(void *view) {
        const VirtualSlot &slot = vtable[14];
        reinterpret_cast<void (*)(void *, void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, view);
    }
    void beginView(void *view) {
        const VirtualSlot &slot = vtable[20];
        reinterpret_cast<void (*)(void *, void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, view);
    }
    void endView(void *view) {
        const VirtualSlot &slot = vtable[21];
        reinterpret_cast<void (*)(void *, void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, view);
    }
    void refreshReplay() {
        const VirtualSlot &slot = vtable[24];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    unsigned char *player(int id) {
        const VirtualSlot &slot = vtable[27];
        return reinterpret_cast<unsigned char *(*)(void *, int)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, id);
    }
};

struct BattleControl {
    unsigned char state[192];
    virtual void release(int flags);
};

struct BattleResults {
    int state, timer;
    const int *dispatch;
    unsigned char window[0x914];
    void close() {
        _$_12ResultWindow(window, 2);
        dispatch = RaceResultBaseDispatch;
    }
};

#endif
