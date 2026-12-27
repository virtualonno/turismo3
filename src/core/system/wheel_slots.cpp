#include "core/system/wheel_rpc.h"
#include "core/system/slot_pool.h"
#include <eekernel.h>
#include <string.h>

int wheelSlotIndex(int unused, int i);

namespace wheel {
extern const SemaParam poolMutexParam = { 0, 1, 1 };
pdistd::SlotPool slotPools[3] __attribute__((section(".bss")));

WheelRpc *initController();
void setPool(pdistd::SlotPool *pool);
void updatePool(pdistd::SlotPool *pool);

#define TAILQ_EMPTY(head) ((head)->tqh_first == 0)
#define TAILQ_FOREACH(var, head, field) \
    for ((var) = (head)->tqh_first; (var); (var) = (var)->field.tqe_next)

/* Keeps attached devices sorted by their connection id. */
int handleSlotEvent(pdistd::SlotPool *pool, int event, const pdistd::SlotEvent *data) {
    pdistd::Slot *slot, *other;
    pdistd::SlotPool::SlotQueue *queue = &pool->queue;
    int port = data->port;
    unsigned long id = data->id;
    WaitSema(pool->semaphore);
    switch ((unsigned)event) {
    case pdistd::SLOT_ATTACH:
        slot = pool->acquire();
        slot->data = *data;
        if (TAILQ_EMPTY(queue)) {
            TAILQ_INSERT_HEAD(queue, slot, link);
        } else {
            TAILQ_FOREACH(other, queue, link) {
                if (id < other->data.id) {
                    TAILQ_INSERT_BEFORE(other, slot, link);
                    goto done;
                }
            }
            TAILQ_INSERT_TAIL(queue, slot, link);
        }
        break;
    case pdistd::SLOT_DETACH:
    case pdistd::SLOT_ERROR:
        TAILQ_FOREACH(other, &pool->queue, link) {
            if (other->data.port == port) {
                TAILQ_REMOVE(queue, other, link);
                releaseSlot(pool, other);
                break;
            }
        }
        break;
    }
done:
    updatePool(pool);
    SignalSema(pool->semaphore);
    return 0;
}

} // namespace wheel

int wheelSlotIndex(int unused, int i) { return i; }

namespace wheel {

/* The two top connections a device can hang from, held in its connection id. */
#define CONNECTION_MASK 0x0300000000000000UL
#define CONNECTION_FIRST 0x0200000000000000UL
#define CONNECTION_SECOND 0x0100000000000000UL

/* Rebuilds the table of attached devices: state 0 lists each device under its own
   port number, state 1 under the connection it hangs from. */
void updatePool(pdistd::SlotPool *pool) {
    pdistd::Slot *slot;
    pdistd::Slot *first = pool->queue.tqh_first;
    unsigned int state = pool->state;
    int *values = pool->values;
    int *pending = pool->pending;
    int count = 0; /* counted, but never read */
    int i;
    for (i = 0; i < 4; ++i) values[i] = -1;
    for (slot = first; slot; slot = slot->link.tqe_next) ++count;
    switch (state) {
    case 0:
        for (slot = first; slot; slot = slot->link.tqe_next) {
            i = slot->data.port;
            values[i] = i;
        }
        break;
    case 1:
        for (slot = first; slot; slot = slot->link.tqe_next) {
            unsigned long connection = slot->data.id & CONNECTION_MASK;
            if (connection == CONNECTION_FIRST) values[wheelSlotIndex((int)values, 0)] = slot->data.port;
            if (connection == CONNECTION_SECOND) values[wheelSlotIndex((int)values, 1)] = slot->data.port;
        }
        break;
    }
    for (i = 0; i < 4; ++i) pending[i] = 1;
}

pdistd::SlotPool *createPool(int type) {
    if ((unsigned)type >= 3) return 0;
    pdistd::SlotPool *pool = &slotPools[type];
    if (pool->active) return pool;
    if (type == 2) {
        pool->client = initController();
        setPool(pool);
        pool->callback = registerClient(pool->client, handleSlotEvent, pool);
    }
    TAILQ_INIT(&pool->queue);
    pool->active = 1;
    pool->semaphore = CreateSema(const_cast<SemaParam *>(&poolMutexParam));
    return pool;
}

void destroyPool(int type) {
    pdistd::SlotPool *pool = &slotPools[type];
    if (!pool->active) return;
    if (pool->callback) unregisterClient(pool->callback);
    DeleteSema(pool->semaphore);
    memset(pool, 0, sizeof(*pool));
}

void setPoolState(pdistd::SlotPool *pool, int state) {
    WaitSema(pool->semaphore);
    pool->state = state;
    updatePool(pool);
    SignalSema(pool->semaphore);
}

} // namespace wheel
