#ifndef CORE_SYSTEM_SLOT_POOL_H
#define CORE_SYSTEM_SLOT_POOL_H

#include "core/system/queue.h"

namespace wheel { struct DriverClient; }

namespace pdistd {
struct SlotPool;
struct SlotEvent {
    int port;
    unsigned long id;
};
enum SlotEventKind { SLOT_ATTACH = 1, SLOT_DETACH, SLOT_ERROR };
typedef int (*SlotCallback)(SlotPool *, int, const SlotEvent *);

struct Slot {
    int active;
    SlotEvent data;
    TAILQ_ENTRY(Slot) link;
};

struct SlotPool {
    unsigned int state;
    int values[4];
    int pending[4];
    TAILQ_HEAD(SlotQueue, Slot) queue;
    Slot slots[4];

    wheel::DriverClient *client;
    SlotCallback callback;
    int active;
    int semaphore;

    Slot *acquire();
    int consume(int index);
};

void releaseSlot(SlotPool *pool, Slot *slot);

} // namespace pdistd

#endif
