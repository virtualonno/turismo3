#include "iop/libpdi.h"

int pdiCreateThread(struct ThreadParam *param) {
    int thid;

    for (;;) {
        thid = CreateThread(param);
        if (thid >= 0) {
            return thid;
        }
        DelayThread(1000);
    }
}

int pdiCreateThreadSimple(void (*entry)(void *), int priority) {
    struct ThreadParam param;

    param.attr = TH_C;
    param.entry = entry;
    param.initPriority = priority;
    param.stackSize = 2048;
    param.option = 0;
    return pdiCreateThread(&param);
}

void pdiStartThread(int thid, void *arg) {
    while (StartThread(thid, arg) != 0) {
        DelayThread(1000);
    }
}

void pdiDeleteThread(int thid) {
    while (DeleteThread(thid) != 0) {
        DelayThread(1000);
    }
}

void pdiSleepThread(void) {
    int ret;

    do {
        ret = SleepThread();
    } while (ret != KE_OK && ret != KE_ILLEGAL_CONTEXT);
}

int pdiWakeupThread(int thid) {
    return (GetThreadId() < 0 ? iWakeupThread : WakeupThread)(thid);
}

int pdiChangeThreadPriority(int thid, int priority) {
    return (GetThreadId() < 0 ? iChangeThreadPriority : ChangeThreadPriority)(thid, priority);
}

int pdiRotateThreadReadyQueue(int priority) {
    return (GetThreadId() < 0 ? iRotateThreadReadyQueue : RotateThreadReadyQueue)(priority);
}

int pdiCreateAndStartThread(struct ThreadParam *param, void *arg) {
    int thid = pdiCreateThread(param);
    pdiStartThread(thid, arg);
    return thid;
}

int pdiCreateAndStartThreadSimple(void (*entry)(void *), int priority, void *arg) {
    int thid = pdiCreateThreadSimple(entry, priority);
    pdiStartThread(thid, arg);
    return thid;
}

void pdiStartJoinThread(PdiJoinThread *jt, void (*entry)(void *),
                        int priority, void *arg) {
    jt->thid = pdiCreateThreadSimple(entry, priority);
    jt->sema = pdiCreateSema(0);
    pdiStartThread(jt->thid, arg);
}

void pdiJoinThread(PdiJoinThread *jt) {
    pdiWaitSema(jt->sema);
    pdiDeleteSema(jt->sema);
    pdiDeleteThread(jt->thid);
}

void pdiExitJoinThread(PdiJoinThread *jt) {
    pdiChangeThreadPriority(0, 9);
    pdiSignalSema(jt->sema);
    ExitThread();
}
