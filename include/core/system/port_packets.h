#ifndef CORE_SYSTEM_PORT_PACKETS_H
#define CORE_SYSTEM_PORT_PACKETS_H

#include "core/system/port_flags.h"

class pdi1394;

extern PortFlags portFlags[8];
extern pdi1394 *activePortMap;
extern bool portPendingCount;
extern int pendingPortCommand;
extern volatile int linkWorkerFinished;
void enablePortPolling(void);
void disablePortPolling(void);
namespace ilink { void resetQueues(void); }
void runLinkWorker(void *context);
void startLinkWorker(void);
void finalizeLinkNetworkState(void);

// Each 124-byte link frame carries the steering data after its first word.
struct PortPacket {
    unsigned char data[119];
    unsigned char command;
};
struct PortFrame {
    unsigned char header[4];
    PortPacket payload;
};
struct PortPacketBank { PortFrame packets[8]; };
union PortReceiveBuffer {
    PortPacketBank bank;
    unsigned int status;
    unsigned char transfer[1024];
};

extern PortPacketBank portPacketBank;
extern PortFrame outgoingPortFrame;
extern PortReceiveBuffer portReceiveBuffer;
extern PortFrame portSendBuffer;
extern int linkRequestSema, linkReplySema;
extern int portConnectionState;
extern unsigned int portCommandState;
extern int portSequence, portFirstTransfer, portResync, portResyncReady;

PortPacket *outputPacket(void);
PortPacket *mappedPacket(int port);
void flushPortCommand(void);
void processPortCommands(void);
int exchangePortFrames(PortFrame *output, PortReceiveBuffer *input, int size, int mode, int sequence);
extern "C" void serviceLinkPorts(void);
extern "C" int transmitPortOutput(void);

#endif
