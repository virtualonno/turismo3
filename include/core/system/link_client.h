#ifndef CORE_SYSTEM_LINK_CLIENT_H
#define CORE_SYSTEM_LINK_CLIENT_H

#include <eekernel.h>
#include <sifrpc.h>

struct __attribute__((packed)) LinkSnapshot {
    unsigned char data[64];
    int nodeCount, reserved, ready;
};

namespace ilink {
typedef void (*Callback)(void *);
Callback setCallback(Callback callback, void *context);
struct Packet { unsigned char bytes[8]; };
typedef int (*PacketFilter)(void *, Packet *);
struct LinkClientState {
    unsigned signature;
    void *buffer;
    Packet *output;
    int reserved[23];
    sceSifClientData master, slave;
    LinkSnapshot snapshot;
    void *send, *receive;
    void (*callback)(void *, unsigned);
    void *context;
    int waitingThread, timeout, mutex;
    unsigned guard;
};
extern LinkClientState link;
} // namespace ilink

void readLinkSnapshot(LinkSnapshot *);

#endif
