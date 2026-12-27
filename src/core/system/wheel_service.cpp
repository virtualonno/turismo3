#include "ee_hw.h"
#include "core/system/wheel_driver.h"
#include "core/system/pdistd_heap.h"
#include <eekernel.h>
#include <string.h>

extern int _gp;

/* A file-scope malloc declaration keeps allocated storage unaliased for the
   queue insertions below. */
extern "C" void *malloc(size_t size) __asm__("malloc__6pdistdUi");

namespace wheel {
int driverActive = 0;
int driverWake = -1;
int driverMutex = -1;
int workerThread = -1;
int serverThread = -1;

DriverPool driver __attribute__((section(".bss"))) = { 0 };
unsigned char serverStack[4096] __attribute__((aligned(64), section(".bss")));
unsigned char driverStack[4096] __attribute__((aligned(64), section(".bss")));

pdistd::SlotPool *createPool(int type);
void destroyPool(int type);
void setPoolState(pdistd::SlotPool *pool, int state);
int driverInterrupt(int);
void driverLoop();

static inline void clearRequest(DriverRequest *request) {
    memset(request, 0, sizeof(DriverRequest));
    request->used = 1;
}

/* Takes the first free request, or null when all are waiting. */
DriverRequest *acquireRequest(DriverPool *pool) {
    for (int i = 0; i < 5; ++i) {
        if (!pool->requests[i].used) {
            clearRequest(&pool->requests[i]);
            return &pool->requests[i];
        }
    }
    return 0;
}

void releaseRequest(DriverPool *, DriverRequest *request) {
    request->used = 0;
}

int bindDriver(DriverClient *driverClient) {
    do {
        if (sceSifBindRpc(&driverClient->client, driverClient->service, 0) < 0) return 1;
        VSync();
    } while (!driverClient->client.serve);
    VSync();
    return 0;
}

} // namespace wheel

int initWheelDriver(int priority) {
    using namespace wheel;
    DriverPool *p = &driver;
    if (driverActive) return 0;

    ThreadParam thread;
    SemaParam sema;
    driverActive = 1;
    sema.maxCount = 1;
    sema.initCount = 0;
    driverWake = CreateSema(&sema);
    sema.initCount = 1;
    sema.maxCount = 1;
    driverMutex = CreateSema(&sema);
    STAILQ_INIT(&p->queue);
    TAILQ_INIT(&p->listeners);
    TAILQ_INIT(&p->pollers);
    p->owner = GetThreadId();
    p->handler = AddIntcHandler2(2, (int (*)(int, void *, void *))driverInterrupt, 0, p);
    EnableIntc(2);

    thread.entry = (void (*)(void *))runAudioServer;
    thread.stack = serverStack;
    thread.stackSize = sizeof(serverStack);
    thread.initPriority = priority;
    thread.gpReg = &_gp;
    thread.option = 0;
    serverThread = CreateThread(&thread);
    StartThread(serverThread, p);

    thread.entry = (void (*)(void *))driverLoop;
    thread.stack = driverStack;
    thread.stackSize = sizeof(driverStack);
    thread.initPriority = priority;
    thread.gpReg = &_gp;
    thread.option = 0;
    workerThread = CreateThread(&thread);
    StartThread(workerThread, p);
    return 0;
}

namespace wheel {

void initPool() {
    setPoolState(createPool(2), 1);
}

} // namespace wheel

void shutdownWheelDriver() {
    using namespace wheel;
    DriverPool *p = &driver;
    if (!driverActive) return;
    destroyPool(2);
    driverActive = 0;
    RemoveIntcHandler(2, p->handler);
    TerminateThread(workerThread);
    TerminateThread(serverThread);
    DeleteThread(workerThread);
    DeleteThread(serverThread);
}

namespace wheel {

int driverInterrupt(int) {
    int result = iPollSema(driverMutex);
    if (driverMutex == result) {
        iSignalSema(driverMutex);
        iSignalSema(driverWake);
    }
    ee_sync_l();
    ee_ei();
    return 0;
}

void driverLoop() {
    for (;;) {
        WaitSema(driverWake);
        WaitSema(driverMutex);
        serviceDriver();
        SignalSema(driverMutex);
    }
}

} // namespace wheel

void runAudioServer(AudioServer *audio) {
    sceSifSetRpcQueue(&audio->queue, GetThreadId());
    sceSifRegisterRpc(&audio->server, 0x42535550, dispatchAudioRequest, audio->buffer, 0, 0, &audio->queue);
    sceSifRpcLoop(&audio->queue);
}

struct SlotChangePacket {
    int type;
    int port;
    unsigned char id[8];
};

/* The IOP reports a slot change: device type, port and big-endian device id. */
void *dispatchAudioRequest(unsigned function, void *data, int) {
    using namespace wheel;
    // Left over from the original's event trace.
    const char *names[4] = { 0, "attach", "detach", "error" };
    DriverPool *pool = (DriverPool *)data;
    const SlotChangePacket *packet = reinterpret_cast<const SlotChangePacket *>(pool->rpc.buffer);
    int type = packet->type;
    ++pool->pending;
    DriverRequest *request = acquireRequest(pool);
    if (!pool->callbacks[type]) {
        request->deferred = type;
    } else {
        request->callback = pool->callbacks[type];
        request->pool = pool->pools[type];
    }
    int port = packet->port;
    request->event = function;
    request->type = type;
    request->data.port = port;
    const unsigned char *bytes = packet->id;
    unsigned long id = 0;
    for (int i = 0; i < 8; ++i)
        id |= (unsigned long)bytes[i] << (56 - i * 8);
    request->data.id = id;
    STAILQ_INSERT_TAIL(&pool->queue, request, next);
    return 0;
}

namespace wheel {

void serviceDriver() {
    DriverPool *p = &driver;
    DriverRequest *request;
    if (!p->clients) return;
    if (p->pending) {
        p->pending = 0;
        for (Listener *listener = p->listeners.tqh_first; listener; listener = listener->link.tqe_next) {
            for (request = p->queue.stqh_first; request; request = request->next) {
                if (request->type == listener->type) {
                    listener->notify(listener->context, request->event, &request->data.port);
                    break;
                }
            }
        }
    }
    for (Poller *poller = p->pollers.tqh_first; poller; poller = poller->link.tqe_next)
        poller->poll(poller->context);
    while ((request = p->queue.stqh_first) != 0) {
        if (request->deferred) {
            if (!p->callbacks[request->deferred]) continue;
            request->callback = p->callbacks[request->deferred];
            request->pool = p->pools[request->deferred];
            request->deferred = 0;
        }
        request->callback(request->pool, request->event, &request->data);
        STAILQ_REMOVE_HEAD(&p->queue, request, next);
        releaseRequest(p, request);
    }
}

pdistd::SlotCallback registerClient(DriverClient *client, pdistd::SlotCallback callback, pdistd::SlotPool *pool) {
    DriverPool *p = &driver;
    int type = client->type;
    if (p->callbacks[type]) return 0;
    p->callbacks[type] = callback;
    p->pools[type] = pool;
    if (client->notify) {
        Listener *listener = (Listener *)malloc(sizeof(Listener));
        listener->type = type;
        listener->notify = client->notify;
        listener->context = client;
        TAILQ_INSERT_TAIL(&p->listeners, listener, link);
    }
    if (client->poll) {
        Poller *poller = (Poller *)malloc(sizeof(Poller));
        poller->poll = client->poll;
        poller->context = client;
        TAILQ_INSERT_TAIL(&p->pollers, poller, link);
    }
    if (client->notify) client->notify(client, 1, 0);
    ++p->clients;
    return callback;
}

/* The original compares the callback slots with the handle and then reads the
   same handle as the client record. */
void unregisterClient(pdistd::SlotCallback callback) {
    DriverPool *p = &driver;
    const DriverClient *client = (const DriverClient *)callback;
    int i;
    for (i = 0; i < 3; ++i) {
        if (p->callbacks[i] == callback) goto found;
    }
    return;

found:
    p->callbacks[i] = 0;
    if (client->notify) {
        for (Listener *listener = p->listeners.tqh_first; listener; listener = listener->link.tqe_next) {
            if (listener->notify == client->notify) {
                TAILQ_REMOVE(&p->listeners, listener, link);
                pdistd::free(listener);
                goto removePoller;
            }
        }
        return;
    }

removePoller:
    if (client->poll) {
        for (Poller *poller = p->pollers.tqh_first; poller; poller = poller->link.tqe_next) {
            if (poller->poll == client->poll) {
                TAILQ_REMOVE(&p->pollers, poller, link);
                pdistd::free(poller);
                return;
            }
        }
        return;
    }
    --p->clients;
}

} // namespace wheel
