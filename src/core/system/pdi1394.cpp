#define PDI1394_IMPLEMENTATION
#pragma implementation "link_protocol.h"
#include "gt3/edition.h"
#include "core/menu/page_manager.h"
#include "core/system/link_client.h"
#include "core/system/link_protocol.h"
#include <string.h>

namespace ilink {
void resetQueues();
void take(int node, Packet *out, int tag);
void peek(int node, Packet *out, int tag);
int sendPacket(Packet *packet);
int waitPacket();
void disconnect(int node);
}

unsigned char linkNodeIds[8 * 8] __attribute__((section(".bss")));

struct LinkProtocolView {
    unsigned char id[4];
    unsigned char outgoing[8];
    unsigned char incoming[8][8];
    unsigned char *input;
    int cursor;
    int localIndex, localGroup;
    int groupSize[4];
    int destination, status, connected;
    int nodes[8], groups[8];
};

unsigned long linkNodeMatchesGroup(unsigned int linkAddr, unsigned int nodeIndex, unsigned long group);
void beginLinkPacket(unsigned int linkAddr, unsigned int packetType);
void sortNodes(int *nodes, unsigned char *ids, int count);
int nodeIdGreater(const unsigned char *a, const unsigned char *b, int size);

pdi1394::pdi1394(unsigned code) {
    for (int i = 0; i < 4; ++i) {
        id[i] = (code >>= i * 8);
    }
}

void pdi1394::resetNodes() {
    ilink::resetQueues();
    int i;
    for (i = 3; i >= 0; --i) groupSize[i] = 0;
    for (i = 0; i < 8; ++i) {
        groups[i] = 15;
        nodes[i] = -1;
    }
    status = 0;
    destination = 0;
    connected = 0;
    localIndex = -1;
    localGroup = 15;
    memset(outgoing, 0, sizeof(outgoing));
    memset(incoming, 0, sizeof(incoming));
    input = 0;
}

void pdi1394::flush() { ilink::resetQueues(); }

int pdi1394::discoverNodes() {
    LinkSnapshot snapshot;
    readLinkSnapshot(&snapshot);
    if (snapshot.nodeCount <= 8) {
        int mask = snapshot.reserved;
        for (int i = 0; i < 8; ++i) {
            nodes[i] = -1;
            groups[i] = 0;
        }
        int count = 0;
        for (int i = 0; i < 8; ++i) {
            if ((mask >> i) & 1) {
                nodes[count] = i;
                memcpy(linkNodeIds + 8 * count, snapshot.data + 8 * i, 8);
                ++count;
            }
        }
        sortNodes(nodes, linkNodeIds, snapshot.nodeCount);
        localIndex = findNode(0);
        if (localIndex != -1) {
            connected = 1;
            groupSize[0] = snapshot.nodeCount;
            return 1;
        }
    }
    discoveryFailed(this);
    return 0;
}

int pdi1394::getLocalIndex() const {
    if (!connected) return -1;
    return localIndex;
}

int pdi1394::getGroupSize(int group) const {
    if (!connected) return -1;
    return groupSize[group];
}

int pdi1394::getLocalGroup() const {
    if (!connected) return 15;
    return localGroup;
}

unsigned long linkNodeMatchesGroup(unsigned int linkAddr, unsigned int nodeIndex, unsigned long group) {
    int nodeGroup = reinterpret_cast<const LinkProtocolView *>(linkAddr)->groups[nodeIndex];
    if (group == 3) {
        return (unsigned long)(int)((unsigned int)nodeGroup - 1) < 2;
    }
    return (unsigned long)nodeGroup == group;
}

void pdi1394::sendGroup(int group) {
    beginLinkPacket((unsigned)this, 16);
    putByte(group);
    finishPacket(this);
    transmit(0);
}

void pdi1394::setGroup(int index, int group) {
    if (groups[index] != group) {
        --groupSize[groups[index]];
        ++groupSize[group];
        groups[index] = group;
        localGroup = group;
    }
}

void pdi1394::arrangeGroups() {
    int i;
    int count;
    int oldNodes[8], oldGroups[8];
    for (count = 0; count < 8; ++count) {
        selectInput(count);
        int group = getByte();
        switch (group) {
        case 1:
            ++groupSize[3];
            ++groupSize[1];
            groups[count] = group;
            break;
        case 2:
            ++groupSize[3];
            ++groupSize[2];
            groups[count] = group;
            break;
        }
        finishInput(this);
    }
    memcpy(oldNodes, nodes, sizeof(nodes));
    memcpy(oldGroups, groups, sizeof(groups));
    count = 0;
    for (i = 0; i < 8; ++i) {
        groups[i] = 15;
        nodes[i] = -1;
    }
    for (i = 0; i < 8; ++i) {
        if (oldGroups[i] == 1) {
            nodes[count] = oldNodes[i];
            groups[count++] = oldGroups[i];
        }
    }
    for (i = 0; i < 8; ++i) {
        if (oldGroups[i] == 2) {
            nodes[count] = oldNodes[i];
            groups[count++] = oldGroups[i];
        }
    }
    localIndex = findNode(0);
    groupsReady(this);
}

int pdi1394::setDestination(int group) {
    destination = group;
    return refresh(destination);
}

void setLinkDestination(unsigned int linkAddr, unsigned int destination) {
    reinterpret_cast<LinkProtocolView *>(linkAddr)->destination = destination;
    return;
}

void pdi1394::sendByte(unsigned char data) {
    beginLinkPacket((unsigned)this, 32);
#if GT3_ILINK_DATA_PAYLOAD
    putByte(data);
#endif
    finishPacket(this);
    transmit(destination);
}

// JP packets are bare signals; the later releases also carry a data byte.
#if GT3_ILINK_DATA_PAYLOAD
void pdi1394::sendZero() {
    sendByte(0);
}

int pdi1394::receiveByte(unsigned char *out) {
    if (!poll(destination, 0x20, 0)) return 0;
    if (destination != 15) refresh(destination);
    poll(destination, 0x20, 1);
    *out = value;
    return 1;
}
#endif

int pdi1394::receive() {
#if GT3_ILINK_DATA_PAYLOAD
    unsigned char data;
    return receiveByte(&data);
#else
    if (!poll(destination, 0x20, 0)) return 0;
    if (destination != 15) refresh(destination);
    poll(destination, 0x20, 1);
    return 1;
#endif
}

int pdi1394::consumeByte() {
    return poll(destination, 0x20, 1);
}

void pdi1394::sendId() {
    beginLinkPacket((unsigned)this, 64);
    for (int i = 0; i < 4; ++i) putByte(id[i]);
    finishPacket(this);
    transmit(0);
}

int pdi1394::pollConnection() {
    return poll(0, 64, 0);
}

int pdi1394::checkIds() {
    for (int i = 0; i < 8; ++i) {
        ilink::peek(i, (ilink::Packet *)outgoing, 64);
        if (outgoing[0] == 64) {
            for (int j = 0; j < 4; ++j) if (outgoing[j+1] != id[j]) return 0;
        }
    }
    return 1;
}

void pdi1394::consumeId() {
    poll(destination, 0x40, 1);
}

int pdi1394::refresh(int group) {
    beginLinkPacket((unsigned)this, 48);
    finishPacket(this);
    transmit(group);
    int retries = 2;
    while (poll(group, 48, 0) != groupSize[group]) {
        if (ilink::waitPacket()) --retries;
        if (!retries) break;
    }
    poll(group, 48, 1);
    return retries > 0;
}

void pdi1394::clearStatus() {
    status = 0;
    ilink::resetQueues();
}

int pdi1394::tryRefresh(int group) {
    if (status) {
        if (poll(group, 48, 0) != groupSize[group]) return 0;
        poll(group, 48, 1);
        status = 0;
        return 1;
    }
    beginLinkPacket((unsigned)this, 48);
    finishPacket(this);
    transmit(group);
    status = 1;
    return 0;
}

void beginLinkPacket(unsigned int linkAddr, unsigned int packetType) {
    LinkProtocolView *link = reinterpret_cast<LinkProtocolView *>(linkAddr);
    memset(link->outgoing, 0, sizeof(link->outgoing));
    link->outgoing[0] = packetType;
    link->cursor = 1;
}

void pdi1394::putByte(unsigned char data) {
    outgoing[cursor++] = data;
}

void finishPacket(void *) {
}

void pdi1394::transmit(int group) {
    outgoing[0] |= group & 15;
    while (ilink::sendPacket((ilink::Packet *)outgoing)) setPageMode(1);
}

unsigned char pdi1394::selectInput(int node) {
    cursor = 0;
    if (node == -1) {
        int i;
        for (i = 0; i < 8; ++i)
            if ((incoming[i][0] & 0xf0) == 16) break;
        input = incoming[i];
    }
    else input = incoming[node];
    return input[cursor++];
}

unsigned char pdi1394::getByte() {
    return input[cursor++];
}

void finishInput(pdi1394 *) {
}

int pdi1394::poll(int group, int command, int consume) {
    int tag = (group & 15) | (command & 0xf0);
    int count = 0;
    if (group == 15) {
        for (int i = 0; i < 8; ++i) {
            ilink::peek(i, (ilink::Packet *)outgoing, tag);
            if (outgoing[0] == tag) {
                sender = findNode(i);
// The Japanese protocol neither sends nor keeps this command's data byte.
#if GT3_ILINK_DATA_PAYLOAD
                value = outgoing[1];
#endif
                ++count;
                if (consume) ilink::take(i, (ilink::Packet *)outgoing, tag);
            }
        }
    } else {
        for (int i = 0; i < 8; ++i) {
            int node = nodes[i];
            if (node == -1) memset(incoming[i], 0, 8);
            else if (linkNodeMatchesGroup((unsigned)this, i, group)) {
                ilink::peek(node, (ilink::Packet *)incoming[i], tag);
                if (incoming[i][0] == tag) {
                    ++count;
                    if (consume) ilink::take(node, (ilink::Packet *)incoming[i], tag);
                }
            }
        }
    }
    return count;
}

int pdi1394::receiveGroup(int group, int flags) {
    memset(incoming, 0, sizeof(incoming));
    int retries = 2;
    if (flags & 1) {
        while (poll(group, 16, 0) != getGroupSize(group)) {
            if (flags & 2) return 0;
            if (ilink::waitPacket()) --retries;
            if (!retries && (flags & 4)) return 0;
        }
    } else {
        while (!poll(group, 16, 0)) {
            if (flags & 2) return 0;
            if (ilink::waitPacket()) --retries;
            if (!retries && (flags & 4)) return 0;
        }
    }
    poll(group, 16, 1);
    return 1;
}

void pdi1394::disconnectPeers() {
    for (int i = 0; i < 8; ++i) {
        if ((unsigned)(groups[i] - 1) < 2 && nodes[i] >= 0) ilink::disconnect(nodes[i]);
    }
}

void sortNodes(int *nodes, unsigned char *ids, int count) {
    unsigned char *order[8];
    int i;
    for (i = 0; i < count; ++i) order[i] = ids + 8 * i;
    for (i = 0; i < count; ++i) {
        for (int j = 0; j < count - 1; ++j) {
            if (nodeIdGreater(order[j + 1], order[j], 8)) {
                int node = nodes[j];
                nodes[j] = nodes[j + 1];
                nodes[j + 1] = node;
                unsigned char *id = order[j];
                order[j] = order[j + 1];
                order[j + 1] = id;
            }
        }
    }
}

int pdi1394::findNode(int node) const {
    for (int i = 0; i < 8; ++i) {
        if (nodes[i] == node) return i;
    }
    return -1;
}

void discoveryFailed(pdi1394 *) {
}

void groupsReady(pdi1394 *) {
}

int nodeIdGreater(const unsigned char *a, const unsigned char *b, int size) {
    for (int i = 0; i < size; ++i) {
        if (a[i] > b[i]) return 1;
        if (a[i] < b[i]) return 0;
    }
    return 0;
}

pdi1394::~pdi1394() {}
