#ifndef CORE_RACE_RACE_MODE_DISPATCH_H
#define CORE_RACE_RACE_MODE_DISPATCH_H

#include "core/camera/shot_bank.h"
#include "core/system/control.h"
#include "core/system/virtual_slot.h"

struct RaceModeControllerView {
    const VirtualSlot *vtable;
    ShotBank *camera() {
        const VirtualSlot &slot = vtable[7];
        return reinterpret_cast<ShotBank *(*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    int driverIndex() {
        ShotBank *shots = camera();
        return shots->channels[shots->current].selection.first;
    }
    Control *input() {
        const VirtualSlot &slot = vtable[26];
        return reinterpret_cast<Control *(*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct RaceShotModeView {
    const VirtualSlot *vtable;
    int mode() {
        const VirtualSlot &slot = vtable[14];
        return reinterpret_cast<int (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

#endif
