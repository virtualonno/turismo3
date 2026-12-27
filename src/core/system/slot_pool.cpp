#include "core/system/slot_pool.h"
#include <eekernel.h>
#include <string.h>

namespace pdistd {

int SlotPool::consume(int index) {
    WaitSema(semaphore);
    if (pending[index])
        pending[index] = 0;
    int value = values[index];
    SignalSema(semaphore);
    return value;
}

Slot *SlotPool::acquire() {
    Slot *slot = slots;
    for (int i = 0; i < 4; ++i, ++slot) {
        if (!slot->active) {
            slot->active = 1;
            return slot;
        }
    }
    return 0;
}

void releaseSlot(SlotPool *pool, Slot *slot) {
    Slot *p = pool->slots;
    for (int i = 0; i < 4; ++i, ++p) {
        if (p == slot) {
            memset(p, 0, sizeof(*p));
            return;
        }
    }
}

} // namespace pdistd
