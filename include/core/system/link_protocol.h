#ifndef CORE_SYSTEM_LINK_PROTOCOL_H
#define CORE_SYSTEM_LINK_PROTOCOL_H
#if defined(PDI1394_IMPLEMENTATION) || defined(GT3_SUPPRESS_PDI1394_RTTI)
#pragma interface
#endif
#include "gt3/edition.h"
// The link layer exchanges eight-byte packets with up to eight nodes.
class pdi1394 {
    unsigned char id[4];
    unsigned char outgoing[8];
    unsigned char incoming[8][8];
    unsigned char *input;
    int cursor;
    int localIndex, localGroup;
    int groupSize[4];
    int destination, status, connected;
    int nodes[8], groups[8];
    int sender;
#if GT3_ILINK_DATA_PAYLOAD
    unsigned char value;
#endif

    int refresh(int group);
    void sendByte(unsigned char data);
    int receiveByte(unsigned char *out);
    int poll(int group, int command, int consume);

public:
    pdi1394(unsigned);
    void resetNodes();
    int discoverNodes();
    void arrangeGroups();
    void flush();
    int pollConnection();
    void clearStatus();
    int receiveGroup(int group, int flags);
    unsigned char selectInput(int node);
    void sendGroup(int);
    void sendId();
    void transmit(int);
    int tryRefresh(int);
    int checkIds();
    void disconnectPeers();
#ifdef PDI1394_IMPLEMENTATION
    virtual ~pdi1394();
#else
    virtual ~pdi1394() {}
#endif
    int getLocalIndex() const;
    int getGroupSize(int group) const;
    int getLocalGroup() const;
    void setGroup(int index, int group);
    int setDestination(int group);
#if GT3_ILINK_DATA_PAYLOAD
    void sendZero();
#ifndef PDI1394_IMPLEMENTATION
    // Any value but zero starts the race on the receiving consoles; zero cancels it.
    void sendStart() { sendByte(1); }
#endif
#else
    // In Japan the send routine puts no data byte in its packet, so it is the bare signal itself.
    void sendZero() __asm__("sendByte__7pdi1394Uc");
#ifndef PDI1394_IMPLEMENTATION
    void sendStart() { sendZero(); }
#endif
#endif
    int receive();
    int consumeByte();
    void consumeId();
    void putByte(unsigned char data);
    unsigned char getByte();
    int findNode(int node) const;
#ifndef PDI1394_IMPLEMENTATION
    int nodeAt(int index) const { return nodes[index]; }
    int groupAt(int index) const { return groups[index]; }
#endif
};

#if GT3_SDK_224
extern "C" void finishPacket(void *) __asm__("linkFinishPacketHook");
extern "C" void finishInput(pdi1394 *) __asm__("linkFinishInputHook");
extern "C" void discoveryFailed(pdi1394 *) __asm__("linkDiscoveryFailedHook");
extern "C" void groupsReady(pdi1394 *) __asm__("linkGroupsReadyHook");
#else
extern "C" void finishPacket(void *) __asm__("linkFinishPacketHookJp");
extern "C" void finishInput(pdi1394 *) __asm__("linkFinishInputHookJp");
extern "C" void discoveryFailed(pdi1394 *) __asm__("linkDiscoveryFailedHookJp");
extern "C" void groupsReady(pdi1394 *) __asm__("linkGroupsReadyHookJp");
#endif
#endif
