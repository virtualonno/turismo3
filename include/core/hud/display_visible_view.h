#ifndef CORE_HUD_DISPLAY_VISIBLE_VIEW_H
#define CORE_HUD_DISPLAY_VISIBLE_VIEW_H

#include "core/system/virtual_slot.h"

struct DisplayVisibleView {
    const VirtualSlot *vtable;
    int visible() {
        const VirtualSlot &slot = vtable[6];
        return reinterpret_cast<int (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

#endif
