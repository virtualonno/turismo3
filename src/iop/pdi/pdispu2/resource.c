#include "pdi/pdispu2/pdispu2_internal.h"

typedef struct PdiSpuPool {
    int waitSema;
    int mutexSema;
    u_char used[2];
} PdiSpuPool;

typedef struct PdiSpuIrqHandler {
    void (*fn)(void *);
    void *arg;
} PdiSpuIrqHandler;

static PdiSpuPool s_dmaChannels;
static PdiSpuIrqHandler s_irqHandlers[2];
static PdiSpuPool s_irqCores;

static int findFreeSlot(PdiSpuPool *pool, int preferred) {
    int i;

    if ((u_int)preferred < 2) {
        if (!pool->used[preferred]) {
            return preferred;
        }
    } else {
        for (i = 0; i < 2; i++) {
            if (!pool->used[i]) {
                return i;
            }
        }
    }
    return -1;
}

static void poolInit(PdiSpuPool *pool) {
    memset(pool, 0, sizeof(*pool));
    pool->waitSema = pdiCreateSema(0);
    pool->mutexSema = pdiCreateSema(1);
}

static int poolTryAlloc(PdiSpuPool *pool, int preferred) {
    int slot;

    pdiWaitSema(pool->mutexSema);
    slot = findFreeSlot(pool, preferred);
    if (slot >= 0) {
        pool->used[slot] = 1;
    }
    pdiSignalSema(pool->mutexSema);
    return slot;
}

static int poolAlloc(PdiSpuPool *pool, int preferred) {
    int slot;

    while ((slot = poolTryAlloc(pool, preferred)) < 0) {
        pdiWaitSema(pool->waitSema);
    }
    return slot;
}

static void poolFree(PdiSpuPool *pool, int slot) {
    pdiWaitSema(pool->mutexSema);
    pool->used[slot] = 0;
    pdiSignalSema(pool->mutexSema);
    pdiSignalSema(pool->waitSema);
}

void pdiSpuInitDmaChannels(void) {
    poolInit(&s_dmaChannels);
}

int pdiSpuAllocDmaChannel(int preferred) {
    return poolAlloc(&s_dmaChannels, preferred);
}

void pdiSpuFreeDmaChannel(int channel) {
    poolFree(&s_dmaChannels, channel);
}

void pdiSpuSetTransIntrHandler(int ch, sceSdTransIntrHandler fn, void *arg) {
    int oldstat;

    CpuSuspendIntr(&oldstat);
    sceSdSetTransIntrHandler(ch, fn, arg);
    CpuResumeIntr(oldstat);
}

static int spu2IntrDispatcher(int coreBit, void *data) {
    PdiSpuIrqHandler *handlers = (PdiSpuIrqHandler *)data;

    if (coreBit & 1) {
        void (*fn)(void *) = handlers[0].fn;
        void *arg = handlers[0].arg;
        if (fn != NULL) {
            fn(arg);
        }
        pdiSpuEnableIrq(0);
    }
    if (coreBit & 2) {
        void (*fn)(void *) = handlers[1].fn;
        void *arg = handlers[1].arg;
        if (fn != NULL) {
            fn(arg);
        }
        pdiSpuEnableIrq(1);
    }
    return 0;
}

void pdiSpuSetIrqHandler(int core, void (*handler)(void *), void *arg) {
    int oldstat;

    CpuSuspendIntr(&oldstat);
    s_irqHandlers[core].fn = handler;
    s_irqHandlers[core].arg = arg;
    CpuResumeIntr(oldstat);
}

void pdiSpuEnableIrq(int core) {
    int oldstat;
    int entry = core | SD_C_IRQ_ENABLE;

    CpuSuspendIntr(&oldstat);
    sceSdSetCoreAttr(entry, 0);
    sceSdSetCoreAttr(entry, 1);
    CpuResumeIntr(oldstat);
}

void pdiSpuDisableIrq(int core) {
    int oldstat;

    CpuSuspendIntr(&oldstat);
    sceSdSetCoreAttr(core | SD_C_IRQ_ENABLE, 0);
    CpuResumeIntr(oldstat);
}

void pdiSpuInitIrqSystem(void) {
    poolInit(&s_irqCores);
    memset(s_irqHandlers, 0, sizeof(s_irqHandlers));
    sceSdSetSpu2IntrHandler(spu2IntrDispatcher, s_irqHandlers);
}

int pdiSpuAllocIrqCore(int preferred) {
    return poolAlloc(&s_irqCores, preferred);
}

void pdiSpuFreeIrqCore(int core) {
    poolFree(&s_irqCores, core);
}
