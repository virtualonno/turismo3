#ifndef GT3_CORE_MENU_MEMORYCARD_ACTION_STATE_H
#define GT3_CORE_MENU_MEMORYCARD_ACTION_STATE_H

#include "core/menu/object_layouts.h"
#include "core/system/virtual_slot.h"

struct MenuChild {
    void *links[2];
    const VirtualSlot *vtable;
    void destroy() {
        const VirtualSlot &slot = vtable[1];
        reinterpret_cast<void (*)(void *, int)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, 3);
    }
};

struct ActionItemState : ActionItemLayout {
    int enabled;
    int port;
};

#endif
