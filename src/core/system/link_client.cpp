#include "core/system/link_client.h"
#include "core/system/port_packets.h"
#include <eekernel.h>
#include <string.h>

struct LinkServer {
    int reserved;
    void *buffer;
    int state;
    sceSifQueueData queue;
    sceSifServeData server;
};

void runLinkServer(LinkServer *link);
void *dispatchLinkRequest(unsigned, void *, int);

extern int _gp;

namespace ilink {
void resetQueues();
void pushPacket(int, Packet *);
int findPacket(int, Packet *, int);
int takePacket(int, Packet *, int);
int lastPacket(int, Packet *);
void clearQueue(int);
void filterQueue(int, PacketFilter, void *);
int timeoutHandler(int);
void wakeWaiter();

extern const SemaParam mutexParam = { 0, 1, 1 };
/* An object without an initialiser is emitted at the end of the file, in the order of first
   declaration, and the header already declares link. The initialisers keep the order below. */
unsigned char serverStack[4096] __attribute__((aligned(64), section(".bss"))) = { 0 };
Packet outputPackets[8] __attribute__((aligned(64), section(".bss"))) = { 0 };
unsigned char packetBuffer[256] __attribute__((aligned(64), section(".bss"))) = { 0 };
// Mode 3 resends the last outgoing and incoming frames independently.
PortFrame sendBuffer __attribute__((aligned(64), section(".bss"))) = { 0 };
PortFrame receiveBuffer __attribute__((aligned(64), section(".bss"))) = { 0 };
LinkClientState link __attribute__((section(".bss")));
} // namespace ilink

void initPeripheralDriver(int priority) {
    using namespace ilink;
    ThreadParam thread;
    LinkClientState *state = &link;
    resetQueues();
    state->signature = 0xac1dcafe;
    state->guard = 0xdeadbeaf;
    state->output = outputPackets;
    state->buffer = packetBuffer;
    state->send = &sendBuffer;
    state->receive = &receiveBuffer;
    state->mutex = CreateSema(const_cast<SemaParam *>(&mutexParam));
    state->waitingThread = -1;
    thread.entry = (void (*)(void *))runLinkServer;
    thread.stack = serverStack;
    thread.stackSize = sizeof(serverStack);
    thread.initPriority = priority;
    thread.gpReg = &_gp;
    thread.option = 0;
    StartThread(CreateThread(&thread), state);
}

void runLinkServer(LinkServer *link) {
    sceSifSetRpcQueue(&link->queue, GetThreadId());
    sceSifRegisterRpc(&link->server, 0x45574650, dispatchLinkRequest, link->buffer, 0, 0, &link->queue);
    sceSifRpcLoop(&link->queue);
}

namespace ilink {
void bindClients() {
    LinkClientState *state = &link;
    do {
        sceSifBindRpc(&state->master, 0x4d494650, 0);
        VSync();
    } while (!state->master.serve);
    do {
        sceSifBindRpc(&state->slave, 0x53494650, 0);
        VSync();
    } while (!state->master.serve);
}
} // namespace ilink

struct __attribute__((packed)) LinkMessage {
    int node;
    ilink::Packet packet;
};

void *dispatchLinkRequest(unsigned command, void *data, int size) {
    ilink::LinkClientState *state = &ilink::link;
    WaitSema(state->mutex);
    switch (command) {
    case 0xfffffffe:
    case 0xfffffffd:
        break;
    case 0xffffffff:
        memcpy(&state->snapshot, data, size);
        break;
    case 0xfffffffc: {
        LinkMessage *message = (LinkMessage *)data;
        ilink::pushPacket(message->node, &message->packet);
        ilink::wakeWaiter();
        SignalSema(state->mutex);
        return 0;
    }
    }
    SignalSema(state->mutex);
    ilink::wakeWaiter();
    if (state->callback) state->callback(state->context, command);
    return 0;
}

namespace ilink {
void peek(int node, Packet *out, int tag) {
    WaitSema(link.mutex);
    findPacket(node, out, tag);
    SignalSema(link.mutex);
}

void take(int node, Packet *out, int tag) {
    WaitSema(link.mutex);
    takePacket(node, out, tag);
    SignalSema(link.mutex);
}

void peekLast(int node, Packet *out) {
    WaitSema(link.mutex);
    lastPacket(node, out);
    SignalSema(link.mutex);
}

void clear(int node) {
    WaitSema(link.mutex);
    clearQueue(node);
    SignalSema(link.mutex);
}

void filter(int node, PacketFilter test, void *context) {
    WaitSema(link.mutex);
    filterQueue(node, test, context);
    SignalSema(link.mutex);
}

int sendPacket(Packet *packet) {
    LinkClientState *state = &link;
    if (sceSifCheckStatRpc(&state->master.rpcd)) return 1;
    *state->output = *packet;
    int result = sceSifCallRpc(&state->master, 0, 0, state->output, 8, 0, 0, 0, 0);
    WaitSema(state->mutex);
    pushPacket(0, packet);
    SignalSema(state->mutex);
    return result;
}
} // namespace ilink

/* The IOP packs an operation and a sequence number into one RPC number. */
#define SET_COMMAND_MODE(command, mode) ((command) = ((command) & ~(7 << 27)) | (mode) << 27)
#define SET_COMMAND_SEQUENCE(command, sequence) \
    ((command) = ((command) & ~0x7ffffff) | ((sequence) & 0x7ffffff))

int exchangePortFrames(PortFrame *output, PortReceiveBuffer *input, int size, int mode, int sequence) {
    ilink::LinkClientState *state = &ilink::link;
    void *data;
    sceSifClientData *client = &state->slave;
    if (sceSifCheckStatRpc(&client->rpcd)) return 1;
    int asynchronous = 0;
    if (mode == 2) {
        mode = 1;
        asynchronous = 1;
    }
    if (mode == 3) {
        data = state->receive;
        --sequence;
    } else {
        data = output;
    }
    unsigned command = 0x80000000;
    SET_COMMAND_MODE(command, mode);
    SET_COMMAND_SEQUENCE(command, sequence);
    int result = sceSifCallRpc(client, command, asynchronous, data, size, input, 992, 0, 0);
    if (mode == 3) {
        SET_COMMAND_MODE(command, 1);
        ++sequence;
        SET_COMMAND_SEQUENCE(command, sequence);
        sceSifCallRpc(client, command, asynchronous, data, size, input, 992, 0, 0);
        if (input->status == 0xac1dcafe) {
            data = state->send;
            SET_COMMAND_MODE(command, 3);
            sceSifCallRpc(client, command, asynchronous, data, size, input, 992, 0, 0);
            ++sequence;
            SET_COMMAND_MODE(command, 1);
            SET_COMMAND_SEQUENCE(command, sequence);
            result = sceSifCallRpc(client, command, asynchronous, data, size, input, 992, 0, 0);
        } else {
            result = 2;
        }
    }
    if (input->status == 0xdeadbeaf) {
        result = 3;
    } else {
        memcpy(state->send, output, size);
        memcpy(state->receive, input, size);
    }
    return result;
}

namespace ilink {
int requestPoll() {
    WaitSema(link.mutex);
    if (sceSifCheckStatRpc(&link.master.rpcd)) {
        SignalSema(link.mutex);
        return 1;
    }
    int result = sceSifCallRpc(&link.master, 0x40000000, 1, 0, 0, 0, 0, 0, 0);
    SignalSema(link.mutex);
    return result;
}

void disconnect(int node) {
    LinkClientState *state = &link;
    sceSifClientData *client = &state->master;
    WaitSema(state->mutex);
    while (sceSifCheckStatRpc(&client->rpcd)) VSync();
    sceSifCallRpc(client, 0xc0000000 | node << 27, 0, 0, 0, 0, 0, 0, 0);
    SignalSema(state->mutex);
}

Callback setCallback(Callback callback, void *context) {
    WaitSema(link.mutex);
    link.callback = reinterpret_cast<void (*)(void *, unsigned)>(callback);
    link.context = context;
    SignalSema(link.mutex);
    return callback;
}

void clearCallback() {
    WaitSema(link.mutex);
    link.callback = 0;
    link.context = 0;
    SignalSema(link.mutex);
}

void wakeWaiter() {
    if (link.waitingThread != -1) {
        WakeupThread(link.waitingThread);
        link.waitingThread = -1;
    }
}

int waitPacket() {
    int thread = GetThreadId();
    LinkClientState *state = &link;
    if (state->waitingThread != -1) return 1;
    state->waitingThread = thread;
    state->timeout = 0;
    int handler;
    while ((handler = AddIntcHandler(2, timeoutHandler, 0)) == -1) {}
    SleepThread();
    while (RemoveIntcHandler(2, handler) == -1) {}
    return state->timeout;
}
} // namespace ilink

void readLinkSnapshot(LinkSnapshot *out) {
    ilink::LinkClientState *state = &ilink::link;
    WaitSema(state->mutex);
    *out = state->snapshot;
    SignalSema(state->mutex);
}
