#include "core/menu/smart_index_double_range.h"
#include "core/menu/arcade_control.h"
#include "gt3/edition.h"
#include "core/menu/control_base.h"
#include "core/menu/mpeg_surface.h"
#include "core/menu/records_navigation.h"
#include "core/menu/scroll_loop.h"
#include "core/system/link_client.h"
#include "core/system/link_protocol.h"
#include "core/system/video_mode.h"

extern "C" {
int localPortIndex();
int linkedPortCount();
void resetReplayOwner(void *, int);
int setPageMode(int);
void setTextBuffer__13TextPageStatePv(void *, void *);
int refresh__7pdi1394i(pdi1394 *, int);
void sendByte__7pdi1394Uc(pdi1394 *, unsigned char);
int receiveByte__7pdi1394PUc(pdi1394 *, unsigned char *);
}
pdi1394 *currentPortMap();
void resetLinkPorts();
void setLinkDestination(unsigned, unsigned);
int garageNamesMatch(const char *a, const char *b);
extern int portReadyCount;
extern bool portPendingCount;
namespace ilink { int requestPoll(); }

namespace gt2k_menu {

extern int activePortMode;
extern MpegSurface g_mpegSurface;

int linkFramesLeft = 0;
int localPortReady = 0;
static int linkLayout;

struct ArcadePorts {
    void configurePort(int port, int state);
    void configure(int mode);
};
void selectLinkMode(int *mode, int players, int layout);

struct LinkInput {
    unsigned char controlPrefix[0x270];
    bool idleExpired;
    int expired() const { return idleExpired; }
    void resume() { idleExpired = 0; }
    void onUpdate() { reinterpret_cast<ControlBase *>(this)->onUpdate(); }
};

struct ConnectText {
    char fields[192];
    char selection[140];
};

struct LinkPad {
    char controls[260];
    int cancelMask;
};

struct LinkPacketSource {
    char protocol[184];
    int sender;
};

static inline RecordsNavigation *controlPage(char *control) {
    return reinterpret_cast<RecordsNavigation *>(control + 0x2e4);
}

// Japan exchanges bare start signals. Later releases also send zero to cancel the connection.
int ArcadeControl::connect(int) {
    int connected = 0;
    int counting = 0;
    int layouts = 3;
    ConnectText text;
    LinkSnapshot snapshot;
    RecordsNavigation *page = controlPage(prefix);
    ScrollLoopControl *scroll = reinterpret_cast<ScrollLoopControl *>(this);
    LinkInput *input = reinterpret_cast<LinkInput *>(this);
    LinkPad *pad = reinterpret_cast<LinkPad *>(this);
    input->onUpdate();
    g_mpegSurface.setPaused(1);
    linkFramesLeft = 9 * VideoFrameRate;
    linkLayout = -1;
    localPortReady = 0;
    page->open("ar/connect", 0);
    page->enter(0);
    scroll->animateScrollTarget();
    setTextBuffer__13TextPageStatePv(page, &text);
    pdi1394 *port = currentPortMap();
    resetLinkPorts();
    port->resetNodes();
    setLinkDestination(reinterpret_cast<unsigned>(port), 15);
    port->consumeId();
    pad->cancelMask = 0;
    do {
        if (garageNamesMatch(text.selection, "i_link_play")) localPortReady = 0;
        else if (garageNamesMatch(text.selection, "i_link_live")) localPortReady = 1;
        port->sendId();
        readLinkSnapshot(&snapshot);
        if (port->pollConnection() == snapshot.nodeCount) pad->cancelMask = 64;
        portReadyCount = localPortReady;
        if (!port->discoverNodes()) goto close;
        if (controlPage(prefix)->isDone()) {
#if GT3_ILINK_DATA_PAYLOAD
            sendByte__7pdi1394Uc(port, 0);
#endif
            goto close;
        }
        controlPage(prefix)->update();
        input->onUpdate();
#if !GT3_ILINK_DATA_PAYLOAD
        int received = port->receive();
#else
        unsigned char signal;
        int received = receiveByte__7pdi1394PUc(port, &signal);
        if (received && !signal) goto close;
#endif
        if (received) {
            if (linkLayout == -1) linkLayout = reinterpret_cast<LinkPacketSource *>(port)->sender % layouts;
            counting = 1;
        }
        if (counting) --linkFramesLeft;
    } while (linkFramesLeft > 0);
    connected = port->checkIds() != 0;
close:
    pad->cancelMask = 64;
    setTextBuffer__13TextPageStatePv(page, 0);
    scroll->runScrollLoop();
    page->finish();
    g_mpegSurface.setPaused(0);
    if (!connected) ilink::requestPoll();
    portPendingCount = 0;
    input->resume();
    return connected;
}

int ArcadeControl::waitForPeers(int) {
    int ready = 0;
    pdi1394 *port = currentPortMap();
    RecordsNavigation *page = controlPage(prefix);
    ScrollLoopControl *scroll = reinterpret_cast<ScrollLoopControl *>(this);
    LinkInput *input = reinterpret_cast<LinkInput *>(this);
    page->open("ar/wait_other", 0);
    page->enter(0);
    resetReplayOwner(page, 1);
    scroll->animateScrollTarget();
    while (!port->tryRefresh(0)) {
        page->update();
        input->onUpdate();
        if (input->expired()) goto close;
    }
    if (!refresh__7pdi1394i(port, 0)) {
        port->consumeByte();
    } else {
        for (int frame = 10; frame > 0; --frame) {
            port->consumeByte();
            port->consumeId();
            input->onUpdate();
        }
        port->sendGroup(localPortReady ? 2 : 1);
        int retries = 10;
        while (retries > 0 && !port->receiveGroup(0, 5)) --retries;
        if (retries) {
            port->arrangeGroups();
            int linked = linkedPortCount();
            int total = port->getGroupSize(0);
            int players = port->getGroupSize(3);
            if (players == total) {
                if (!linked) {
                    int layoutMode;
                    selectLinkMode(&layoutMode, players, linkLayout);
                    if (layoutMode) {
                        reinterpret_cast<ArcadePorts *>(this)->configure(layoutMode);
                        ready = 1;
                    }
                } else if (linked <= 6) {
                    activePortMode = 0;
                    ready = 1;
                }
            }
            if (!ready) ilink::requestPoll();
        }
    }
close:
    scroll->runScrollLoop();
    resetReplayOwner(page, 0);
    page->finish();
    setPageMode(2);
    return ready;
}

void ArcadePorts::configure(int mode) {
    configurePort(0, 1);
    if (mode == 5)
        configurePort(1, 1);
    else
        configurePort(1, 2);
    activePortMode = mode;
}

void ArcadePorts::configurePort(int port, int state) {
    if (port == localPortIndex()) {
        localPortReady = state == 2;
        portReadyCount = state == 2;
    }
    currentPortMap()->setGroup(port, state);
}

void selectLinkMode(int *mode, int players, int layout) {
    switch (players) {
    default: *mode = 0; break;
    case 2:
        if (layout) *mode = 1;
        else *mode = 3;
        break;
    case 3: *mode = 4; break;
    case 4: *mode = 7; break;
    case 5: *mode = 8; break;
    case 6:
        switch (layout) {
        case 0: *mode = 9; break;
        case 1: *mode = 5; break;
        case 2: *mode = 2; break;
        }
        break;
    }
}

} // namespace gt2k_menu
