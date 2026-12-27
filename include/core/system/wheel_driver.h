#ifndef CORE_SYSTEM_WHEEL_DRIVER_H
#define CORE_SYSTEM_WHEEL_DRIVER_H

#include "core/system/pdi_client_rpc.h"
#include "core/system/slot_pool.h"

struct AudioServer {
    unsigned char buffer[64];
    sceSifQueueData queue;
    sceSifServeData server;
};

void runAudioServer(AudioServer *audio);
int initWheelDriver(int priority);
void shutdownWheelDriver(void);
void *dispatchAudioRequest(unsigned function, void *data, int size);

namespace wheel {

typedef void (*Notify)(void *, int, int *);
typedef void (*Poll)(void *);

struct DriverClient {
    sceSifClientData client;
    unsigned service;
    int type;
    Notify notify;
    Poll poll;
};

struct Listener {
    int type;
    Notify notify;
    void *context;
    TAILQ_ENTRY(Listener) link;
};

struct Poller {
    Poll poll;
    void *context;
    TAILQ_ENTRY(Poller) link;
};

struct DriverRequest {
    int used;
    pdistd::SlotCallback callback;
    pdistd::SlotPool *pool;
    int deferred, type, event;
    pdistd::SlotEvent data;
    DriverRequest *next;
};

struct DriverPool {
    AudioServer rpc;
    int owner, handler, clients, pending;
    pdistd::SlotCallback callbacks[3];
    pdistd::SlotPool *pools[3];
    TAILQ_HEAD(ListenerQueue, Listener) listeners;
    TAILQ_HEAD(PollerQueue, Poller) pollers;
    STAILQ_HEAD(RequestQueue, DriverRequest) queue;
    DriverRequest requests[5];
};

extern DriverPool driver;
extern int driverWake, driverMutex;
void driverLoop();
void serviceDriver();
int bindDriver(DriverClient *client);
void releaseRequest(DriverPool *pool, DriverRequest *request);
pdistd::SlotCallback registerClient(DriverClient *client, pdistd::SlotCallback callback, pdistd::SlotPool *pool);
void unregisterClient(pdistd::SlotCallback callback);
void destroyPool(int type);

} // namespace wheel
#endif
