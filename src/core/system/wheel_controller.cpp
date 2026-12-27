#include "core/system/wheel_rpc.h"
#include "core/system/slot_pool.h"
#include "core/system/pdistd_heap.h"
#include <eekernel.h>

namespace wheel {
extern const SemaParam controllerMutexParam = { 0, 1, 1 };
/* Alternates the order in which queued reports leave on successive updates. */
int sendForward __attribute__((section(".sbss"))) = 0;

Controller controller __attribute__((section(".bss")));
Request requestBuffer __attribute__((aligned(64), section(".bss")));
Reply replyBuffer __attribute__((aligned(64), section(".bss")));

void updateDevices(Controller *c, int event, int *port);
void serviceController(Controller *c);
int sendPending(Controller *c, Report *report, int index);

Controller *initController() {
    Controller *c = &controller;
    if (c->initialized) return c;
    c->rpc.request = &requestBuffer;
    c->rpc.reply = &replyBuffer;
    c->rpc.service = 0x594f4a50;
    c->rpc.type = 2;
    c->mutex = CreateSema(const_cast<SemaParam *>(&controllerMutexParam));
    if (bindDriver(&c->rpc)) {
        pdistd::free(c->rpc.request);
        pdistd::free(c->rpc.reply);
        pdistd::free(c);
        return 0;
    }
    c->rpc.notify = (Notify)updateDevices;
    c->rpc.poll = (Poll)serviceController;
    c->initialized = 1;
    return c;
}

void setPool(pdistd::SlotPool *pool) {
    controller.rpc.pool = pool;
}

int consumeResult(int index) {
    int slot = controller.rpc.pool->consume(index);
    if ((unsigned int)slot >= 4) return -1;
    return controller.results[slot];
}

int readInput(int port, InputReport *out) {
    Controller *c = &controller;
    int slot = c->rpc.pool->consume(port);
    if ((unsigned)slot >= 4) return 3;
    int result = 0;
    if (PollSema(c->mutex) == c->mutex) {
        if (c->connected[slot] != 1) result = 2;
        else *out = c->reports[slot];
        SignalSema(c->mutex);
    } else result = 5;
    return result;
}

int queueForce(int port, const ForcePacket *packet) {
    Controller *c = &controller;
    int result = 0;
    int slot = c->rpc.pool->consume(port);
    if ((unsigned)slot >= 4) return 3;
    if (PollSema(c->mutex) != c->mutex) return 5;
    if (c->connected[slot] != 1) result = 2;
    else if (c->pendingCount >= 4) result = 7;
    else {
        for (int i = 0; i < c->pendingCount; ++i) {
            if (c->pending[i].slot == slot) {
                result = 7;
                goto done;
            }
        }
        PendingForce *item = &c->pending[c->pendingCount++];
        item->slot = slot;
        item->report = *(const Report *)packet;
    }
done:
    SignalSema(c->mutex);
    return result;
}

int readDeviceInfo(int port, DeviceInfo *out) {
    Controller *c = &controller;
    int slot = c->rpc.pool->consume(port);
    if ((unsigned)slot >= 4) return 3;
    WaitSema(c->mutex);
    *out = c->info[slot];
    SignalSema(c->mutex);
    return 0;
}

struct Connections { int slots[4]; };
void updateDevices(Controller *c, int event, int *port) {
    int slot = 0;
    if (port) slot = *port;
    WaitSema(c->mutex);
    ++c->results[slot];
    if (event == 2 || event == 3) {
        c->connected[slot] = 0;
        SignalSema(c->mutex);
        return;
    }
    int status;
    *(Connections *)c->connected = *(Connections *)c->rpc.query(-1, &status, 1);
    for (int i = 0; i < 4; ++i) {
        if (c->connected[i] == 1) {
            DeviceInfo *info = (DeviceInfo *)c->rpc.query(i, &c->status[i], 2);
            if (!c->status[i]) c->info[i] = *info;
        }
    }
    SignalSema(c->mutex);
}

int sendPending(Controller *c, Report *report, int index) {
    PendingForce *item = &c->pending[index];
    if (item->slot == -1) return 3;
    // The original leaves the result unspecified for a disconnected slot.
    int status;
    if (c->connected[item->slot] == 1) {
        *report = item->report;
        c->rpc.sendReport(item->slot, report, &status);
    }
    item->slot = -1;
    return status;
}

/* Refreshes the reports of connected devices, then sends the queued forces. */
void serviceController(Controller *c) {
    int status;
    for (int slot = 0; slot < 4; ++slot) {
        WaitSema(c->mutex);
        if (c->connected[slot] == 1) {
            SignalSema(c->mutex);
            InputReport *report = (InputReport *)c->rpc.query(slot, &status, 3);
            WaitSema(c->mutex);
            c->status[slot] = status;
            if (!status) c->reports[slot] = *report;
        }
        SignalSema(c->mutex);
    }
    WaitSema(c->mutex);
    if (c->pendingCount > 0) {
        Report *report = &c->rpc.request->report;
        int i;
        sendForward ^= 1;
        if (sendForward) {
            for (i = 0; i < c->pendingCount; ++i) sendPending(c, report, i);
        } else {
            for (i = c->pendingCount - 1; i >= 0; --i) sendPending(c, report, i);
        }
        c->pendingCount = 0;
    }
    SignalSema(c->mutex);
}

unsigned char *WheelRpc::query(int port, int *status, unsigned int function) {
    Request *packet = request;
    if (sceSifCheckStatRpc(&client.rpcd) == 1) {
        *status = 5;
        return reply->data;
    }
    packet->port = port;
    packet->function = function;
    pdiSifCallRpc(&client, function, 0, packet, sizeof(Request), reply, sizeof(Reply), 0, 0);
    *status = reply->status;
    return reply->data;
}

void WheelRpc::sendReport(int port, const Report *report, int *status) {
    Request *packet = request;
    if (sceSifCheckStatRpc(&client.rpcd) == 1) {
        *status = 5;
        return;
    }
    packet->port = port;
    packet->function = 4;
    packet->report = *report;
    pdiSifCallRpc(&client, packet->function, 0, packet, sizeof(Request), 0, 0, 0, 0);
    *status = 0;
}

} // namespace wheel
