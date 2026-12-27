#include "gt3/compiler.h"
#include "gt3/edition_manifest.h"
#include "core/garage/garage_records.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/system/control_registry.h"
#include "core/system/link_client.h"
#include "core/system/link_protocol.h"
#include "core/system/pdistd_heap.h"
#include "core/system/pdistd_random.h"
#include "core/system/port_packets.h"
#include <eekernel.h>
#include <string.h>

unsigned long beginLinkPacket(unsigned, unsigned);
namespace pdistd {
int startThread(void (*entry)(void *), void *arg, int priority, void *stack, int size);
}

namespace gt2k_game {
struct GameStatusLinkView {
    char progress[0x2ff38];
    GarageRecordBlock options;
    char session[0x30dc8 - 0x2ff38 - sizeof(GarageRecordBlock)];
    GarageRecordBlock peerOptions[8];
};
GameStatusLinkView *getGameStatus();
}

struct LinkSeed {
    unsigned value;
    LinkSeed() : value(0x87654321u) {}
};

int linkRequestSema = -1;
int linkReplySema = -1;
LinkSeed linkSeed;
volatile int linkWorkerFinished = 0;

namespace gt2k_menu {
int activePortMode = 0;
} // namespace gt2k_menu

int portStatus = 0;
int portReadyCount = 0;
int portConnectionState = 0;
pdi1394 *activePortMap = 0;
int linkNodeCount = 0;
int portSequence = 0;
unsigned int portCommandState = 0;
int pendingPortCommand = 0;
int portResyncReady = 0;
int portResync = 0;
int portFirstTransfer = 0;
int portPollingEnabled = 0;
bool portPendingCount = false;

Control linkControl;
PortFlags portFlags[8] = { 0 };
PortPacketBank portPacketBank = { 0 };
PortFrame outgoingPortFrame = { 0 };

PortReceiveBuffer portReceiveBuffer __attribute__((aligned(64), section(".bss")));
PortFrame portSendBuffer __attribute__((aligned(64), section(".bss")));

extern const SemaParam linkWorkerSemaphore __attribute__((aligned(8))) = { 0, 1, 0, 0, 0, 0 };

void refreshLinkState();
void runLinkWorker(void *context);

void initializeLinkLayer() {
    activePortMap = new pdi1394(GT3_ILINK_NODE_ID);
    activePortMap->resetNodes();
    ilink::setCallback((ilink::Callback)refreshLinkState, 0);
}

void refreshLinkState() {
    LinkSnapshot snapshot;
    readLinkSnapshot(&snapshot);
    linkNodeCount = snapshot.nodeCount;
    portPendingCount = 1;
    if (linkRequestSema == -1) portConnectionState = 0;
    else if (!portConnectionState) {
        if (snapshot.ready) portConnectionState = 3;
        else portConnectionState = 2;
    }
}

void enablePortPolling() {
    portPollingEnabled = 1;
}

void disablePortPolling() {
    portPollingEnabled = 0;
}

int isPortPollingEnabled() {
    return portPollingEnabled;
}

PortPacket *outputPacket() {
    return &outgoingPortFrame.payload;
}

PortPacketBank *inputPackets() {
    return &portPacketBank;
}

PortPacket *mappedPacket(int port) {
    int index = activePortMap->nodeAt(port);
    if (index >= 0)
        return &portPacketBank.packets[index].payload;
    return 0;
}

int linkReady() {
    LinkSnapshot snapshot;
    readLinkSnapshot(&snapshot);
    return snapshot.ready != 0;
}

int resumePortTransfer() {
    if (portResyncReady) return 1;
    if (portCommandState != 0x80) portCommandState = 0;
    portResyncReady = 1;
    SignalSema(linkRequestSema);
    return 1;
}

ee_u64 isPortResyncPending(void) {
    return (ee_s64)portResyncReady ^ 1;
}

int connectionState() {
    return portConnectionState;
}

void requestPortStop() {
    pendingPortCommand = 0x81;
}

ee_u64 isPortCommandComplete(void) {
    return portCommandState == 129;
}

void flushPortCommand() {
    if (pendingPortCommand) {
        portSendBuffer.payload.command = pendingPortCommand;
        pendingPortCommand = 0;
    } else outgoingPortFrame.payload.command = 0;
}

// A command is echoed in the returned frames, in the last byte of each. Consume
// the previous echo before looking for a new request; a start takes priority
// over a stop.
void processPortCommands() {
    enum { Start = 0x80, Stop = 0x81, FrameCount = 8 };
    static int previous;
    int i, command;
    if (portPendingCount) {
        portCommandState = Start;
        portConnectionState = 1;
        portResync = 1;
        portResyncReady = 0;
        previous = Start;
        return;
    }
    if (previous) {
        for (i = 0; i < FrameCount; ++i) {
            int offset = i * sizeof(PortFrame);
            offset += sizeof(PortFrame) - 1;
            unsigned char *last = &portReceiveBuffer.transfer[offset];
            command = *last;
            if (command == previous) *last = 0;
        }
        previous = 0;
    }
    for (i = 0; i < FrameCount; ++i) {
        int offset = i * sizeof(PortFrame);
        offset += sizeof(PortFrame) - 1;
        unsigned char *last = &portReceiveBuffer.transfer[offset];
        command = *last;
        if (portCommandState == Start) continue;
        if (command == Stop) {
            portConnectionState = 1;
            portCommandState = command;
            portResync = 1;
            portResyncReady = 0;
            *last = 0;
        }
        if (command == Start) {
            *last = 0;
            portCommandState = command;
            portResync = 1;
            portResyncReady = 0;
        }
    }
    previous = portCommandState;
}

extern "C" void serviceLinkPorts() {
    int result;
    WaitSema(linkRequestSema);
    if (linkRequestSema == -1) return;
    if (portFirstTransfer) {
        memset(&portReceiveBuffer, 0, sizeof(portReceiveBuffer));
        portSequence = 1;
        exchangePortFrames(&portSendBuffer, &portReceiveBuffer, sizeof(PortFrame), 0, portSequence);
        ++portSequence;
        portFirstTransfer = 0;
        SignalSema(linkReplySema);
        return;
    }
    if (portResync) {
        // Replay the previous transfer before advancing to the next sequence.
        if (!portResyncReady) return;
        result = exchangePortFrames(&portSendBuffer, &portReceiveBuffer, sizeof(PortFrame), 3, portSequence++);
        if (!result) ++portSequence;
        portResync = 0;
        portConnectionState = 0;
        portPacketBank = portReceiveBuffer.bank;
        if (result) SignalSema(linkRequestSema);
        else SignalSema(linkReplySema);
        return;
    }
    if (portCommandState) return;
    flushPortCommand();
    result = exchangePortFrames(&portSendBuffer, &portReceiveBuffer, sizeof(PortFrame), 1, portSequence);
    processPortCommands();
    if (portCommandState) {
        ++portSequence;
        return;
    }
    switch (result) {
    case 0:
        ++portSequence;
        SignalSema(linkReplySema);
        break;
    case 1:
        break;
    case 3:
        portResync = 1;
        portResyncReady = 0;
        break;
    }
}

extern "C" int transmitPortOutput() {
    if (portCommandState) return 0;
    if (portFirstTransfer) {
        SignalSema(linkRequestSema);
        return 0;
    }
    // Publish the completed bank before handing the next output frame to the worker.
    if (linkReplySema != -1 && PollSema(linkReplySema) == linkReplySema) {
        portPacketBank = portReceiveBuffer.bank;
        portSendBuffer = outgoingPortFrame;
        SignalSema(linkRequestSema);
        return 1;
    }
    return 0;
}

void PortFlags::clear() {
    active = 0;
    mode = 0;
    state = 0;
    pending = 0;
}

void resetLinkPorts();

void initializeLinkPorts() {
    initializeLinkLayer();
    resetLinkPorts();
    controlRegistry.add(&linkControl, 4);
}

void resetLinkPorts() {
    for (int i = 0; i < 8; ++i)
        portFlags[i].clear();
    portReadyCount = 0;
    portPendingCount = 0;
    portStatus = 0;
}

pdi1394 *currentPortMap() {
    return activePortMap;
}

namespace gt2k_menu {

// Trades the local race choices, then the saved options, with every linked machine.
// The options travel seven bytes to a packet; each peer's copy lands in the session.
int exchangeRaceSelection(int car, int category, int color, int handling, int transmission, int *course) {
    activePortMap->disconnectPeers();
    if (!activePortMap->setDestination(3)) return 0;

    beginLinkPacket((unsigned)activePortMap, 16);
    activePortMap->putByte(car);
    activePortMap->putByte(category);
    activePortMap->putByte(color);
    activePortMap->putByte(handling);
    activePortMap->putByte(transmission);
    activePortMap->putByte(pdistd::nextRandom(&linkSeed.value) & 127);
    activePortMap->putByte(*course);
    finishPacket(activePortMap);
    activePortMap->transmit(3);
    if (!activePortMap->receiveGroup(3, 1)) return 0;

    int port, packet;
    portStatus = 0;
    for (port = 0; port < 8; ++port) {
        activePortMap->selectInput(port);
        PortFlags *flags = &portFlags[port];
        flags->active = activePortMap->getByte();
        flags->index = activePortMap->getByte();
        flags->mode = activePortMap->getByte();
        flags->state = activePortMap->getByte();
        flags->pending = activePortMap->getByte();
        portStatus += activePortMap->getByte();
        int choice = activePortMap->getByte();
        if (choice != -1 && *course == 255 && choice != *course) *course = choice;
        finishInput(activePortMap);
    }

    GarageRecordBlock *options = &gt2k_game::getGameStatus()->options;
    unsigned size = GarageRecordBlock::packedSize();
    int packetCount = (size - 1) / 7 + 1;
    int remainder = size % 7;
    char *received[8];
    int offsets[8];
    for (packet = 0; packet < 8; ++packet) received[packet] = (char *)pdistd::malloc(size);
    char *outgoing = (char *)pdistd::malloc(size);
    options->write(outgoing);
    memset(offsets, 0, sizeof(offsets));

    int sent = 0;
    for (packet = 0; packet < packetCount; ++packet) {
        int length = 7;
        if (remainder && packet == packetCount - 1) length = remainder;
        beginLinkPacket((unsigned)activePortMap, 16);
        for (int i = 0; i < length; ++i) activePortMap->putByte(outgoing[sent++]);
        finishPacket(activePortMap);
        activePortMap->transmit(3);
        if (!activePortMap->receiveGroup(3, 1)) return 0;
        for (port = 0; port < 8; ++port) {
            activePortMap->selectInput(port);
            char *buffer = received[port];
            for (int i = 0; i < length; ++i) buffer[offsets[port]++] = activePortMap->getByte();
            finishInput(activePortMap);
        }
    }

    GarageRecordBlock *peerOptions = gt2k_game::getGameStatus()->peerOptions;
    for (port = 0; port < 8; ++port) {
        peerOptions[port].load(received[port]);
        pdistd::free(received[port]);
    }
    pdistd::free(outgoing);
    return 1;
}

} // namespace gt2k_menu

PortFlags *mappedPortFlags(int port) {
    if (activePortMap->nodeAt(port) >= 0)
        return &portFlags[port];
    return 0;
}

ee_u64 isPortInPrimaryGroup(unsigned int param_0) {
    return activePortMap->groupAt(param_0) == 1;
}

ee_u64 isPortInSecondaryGroup(unsigned int param_0) {
    return activePortMap->groupAt(param_0) == 2;
}

int isPortConnected(int port) {
    int state = activePortMap->groupAt(port);
    return state == 1 || state == 2;
}

extern "C" int localPortIndex() {
    return activePortMap->getLocalIndex();
}

extern "C" int linkedPortCount() {
    return activePortMap->getGroupSize(1);
}

void startLinkWorker() {
    linkRequestSema = CreateSema(const_cast<SemaParam *>(&linkWorkerSemaphore));
    linkReplySema = CreateSema(const_cast<SemaParam *>(&linkWorkerSemaphore));
    memset(&portPacketBank, 0, sizeof(portPacketBank));
    memset(&outgoingPortFrame, 0, sizeof(outgoingPortFrame));
    memset(&portReceiveBuffer, 0, sizeof(portReceiveBuffer));
    memset(&portSendBuffer, 0, sizeof(portSendBuffer));
    portResync = 0;
    portFirstTransfer = 1;
    portResyncReady = 1;
    pendingPortCommand = 0;
    portCommandState = 0;
    portConnectionState = 0;
    enablePortPolling();
    linkWorkerFinished = 0;
    void *stack = pdistd::memalign(16, 4096);
    pdistd::startThread(runLinkWorker, stack, 4, stack, 4096);
}

void runLinkWorker(void *context) {
    while (!linkWorkerFinished) serviceLinkPorts();
    ChangeThreadPriority(GetThreadId(), 1);
    pdistd::free(context);
    ExitDeleteThread();
}

void finalizeLinkNetworkState() {
    linkWorkerFinished = 1;
    disablePortPolling();
    if (linkRequestSema != -1) DeleteSema(linkRequestSema);
    linkRequestSema = -1;
    if (linkReplySema != -1) DeleteSema(linkReplySema);
    linkReplySema = -1;
    ilink::resetQueues();
}

int getPortStatus() {
    return portStatus;
}

void requestPortStart() {
    pendingPortCommand = 0x80;
}

int isPortStarted() {
    return portCommandState == 0x80;
}

extern "C" int isPortHandshakeComplete() {
    return portCommandState == 0x80;
}
