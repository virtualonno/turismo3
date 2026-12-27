#include "ee_hw.h"
#include "core/system/link_client.h"
#include "core/system/queue.h"
#include <string.h>

namespace ilink {

struct Entry {
    Packet packet;
    TAILQ_ENTRY(Entry) link;
};
TAILQ_HEAD(EntryQueue, Entry);
struct PacketPool {
    EntryQueue free, nodes[8];
    int counts[8];
};
static PacketPool packetPool;
static Entry entries[32];

static int waitTicks;

int dropPacket(int node, Packet *out);

/* VBlank handler: gives up on a packet after three seconds. */
int timeoutHandler(int) {
    LinkClientState *state = &link;
    if (++waitTicks > 180) {
        if (state->waitingThread != -1) {
            state->timeout = 1;
            iWakeupThread(state->waitingThread);
            state->waitingThread = -1;
            waitTicks = 0;
        }
    }
    ee_sync_l();
    ee_ei();
    return 0;
}

void resetQueues() {
    PacketPool *pool = &packetPool;
    int i;
    memset(entries, 0, sizeof(entries));
    TAILQ_INIT(&pool->free);
    for (i = 0; i < 32; ++i) TAILQ_INSERT_TAIL(&pool->free, &entries[i], link);
    for (i = 0; i < 8; ++i) {
        pool->counts[i] = 0;
        TAILQ_INIT(&pool->nodes[i]);
    }
}

void pushPacket(int node, Packet *packet) {
    PacketPool *pool = &packetPool;
    int offset = node * sizeof(EntryQueue);
    if (pool->counts[node] >= 4) {
        dropPacket(node, 0);
    }
    ++pool->counts[node];
    Entry *entry = pool->free.tqh_first;
    entry->packet = *packet;
    TAILQ_REMOVE(&pool->free, entry, link);
    TAILQ_INSERT_TAIL((EntryQueue *)((char *)pool->nodes + offset), entry, link);
}

int findPacket(int node, Packet *out, int tag) {
    PacketPool *pool = &packetPool;
    if (out) memset(out, 0, sizeof(Packet));
    for (Entry *p = (node + pool->nodes)->tqh_first; p; p = p->link.tqe_next) {
        if (p->packet.bytes[0] == tag && out) {
            *out = p->packet;
            return 0;
        }
    }
    return 1;
}

int lastPacket(int node, Packet *out) {
    PacketPool *pool = &packetPool;
    Entry *p = TAILQ_LAST(node + pool->nodes, EntryQueue);
    if (!p) return 1;
    if (out) *out = p->packet;
    return 0;
}

/* Copies out the first packet with a tag and returns its entry to the free list. */
int takePacket(int node, Packet *out, int tag) {
    PacketPool *pool = &packetPool;
    if (out) memset(out, 0, sizeof(Packet));
    Entry *entry = (node + pool->nodes)->tqh_first;
    while (entry) {
        if (entry->packet.bytes[0] == tag && out) {
            *out = entry->packet;
            goto found;
        }
        entry = entry->link.tqe_next;
    }
    return 1;
found:
    *out = entry->packet;
    --pool->counts[node];
    TAILQ_REMOVE(node + pool->nodes, entry, link);
    TAILQ_INSERT_TAIL(&pool->free, entry, link);
    return 0;
}

/* Returns the oldest packet of a node to the free list. */
int dropPacket(int node, Packet *out) {
    PacketPool *pool = &packetPool;
    Entry *entry = (node + pool->nodes)->tqh_first;
    if (!entry) return 1;
    if (out) *out = entry->packet;
    --pool->counts[node];
    TAILQ_REMOVE(node + pool->nodes, entry, link);
    TAILQ_INSERT_TAIL(&pool->free, entry, link);
    return 0;
}

void clearQueue(int node) {
    PacketPool *pool = &packetPool;
    Entry *entry;
    while ((entry = (node + pool->nodes)->tqh_first) != 0) {
        TAILQ_REMOVE(node + pool->nodes, entry, link);
        TAILQ_INSERT_TAIL(&pool->free, entry, link);
    }
    pool->counts[node] = 0;
}

void filterQueue(int node, PacketFilter filter, void *context) {
    PacketPool *pool = &packetPool;
    EntryQueue *queue = &pool->nodes[node];
    Entry *entry = queue->tqh_first;
    while (entry) {
        if (!filter(context, &entry->packet)) {
            entry = entry->link.tqe_next;
        } else {
            Entry *next = entry->link.tqe_next;
            TAILQ_REMOVE(queue, entry, link);
            TAILQ_INSERT_TAIL(&pool->free, entry, link);
            entry = next;
        }
    }
}

} // namespace ilink

extern "C" void linkEmptyHook(void) {
}
