#include "ee_hw.h"
#include "core/system/load_callback_queue.h"
#include "core/system/async_load.h"
#include "core/system/database_io.h"
#include "core/menu/page_manager.h"
#include <eekernel.h>
#include <string.h>

extern "C" void *_gp;
extern "C" int disableInterrupts();

static unsigned char loadCallbacksData[208] __attribute__((aligned(16), section(".data"))) = { 0 };
__asm__(".globl loadCallbacks\nloadCallbacks = loadCallbacksData\n");
char loadPath[64] __attribute__((section(".data"))) = { 0 };

int loadStatus = 0;
int loadProgress = 0;
int loadError = 0;
int asyncLoadThreadId = 0;
static unsigned char asyncLoadStack[4096] __attribute__((aligned(16)));

/* The loading thread polls these words, so each write must reach memory in order. */
static inline void postToLoader(volatile int &word, int value) {
    word = value;
}

extern "C" void resetFileLoads() {
    loadPath[0] = 0;
    loadError = 0;
    loadProgress = 0;
    loadStatus = 0;
    loadCallbacks.reset();
}

void asyncLoadThread(void *) {
    for (;;) {
        switch (loadProgress) {
        case 0:
            setPageMode(2);
            dispatchLoadCallbacks();
            break;
        case 1:
            if (loadStatus)
                readDatabaseFile(loadPath, (void *)loadStatus, 0, 1, &databaseIoContext);
            else
                loadStatus = (int)readDatabaseFile(loadPath, 0, 0, 1, &databaseIoContext);
            loadProgress = 0;
            break;
        case 2:
            loadError = 0;
            loadProgress = 0;
            ExitDeleteThread();
            break;
        }
    }
}

void startAsyncLoader() {
    ThreadParam param;
    loadError = 1;
    loadStatus = 0;
    param.entry = asyncLoadThread;
    param.stack = asyncLoadStack;
    param.stackSize = sizeof(asyncLoadStack);
    param.initPriority = 16;
    param.gpReg = &_gp;
    param.option = 0;
    asyncLoadThreadId = CreateThread(&param);
    StartThread(asyncLoadThreadId, 0);
}

void shutdownAsyncLoader() {
    if (loadProgress == 1) {
        requestLoadCancellation();
        while (isAsyncLoadIdle() == 0) {
            setPageMode(1);
        }
    }
    setPageMode(2);
    postToLoader(loadProgress, 2);
    while (isAsyncLoadIdle() == 0) {
        setPageMode(1);
    }
    loadError = 0;
}

int startAsyncLoad(const char *path, void *target) {
    if (loadProgress)
        return 0;
    int enabled = disableInterrupts();
    strcpy(loadPath, path);
    postToLoader(loadStatus, (int)target);
    postToLoader(loadProgress, 1);
    if (enabled)
        ee_ei();
    return 1;
}

int cancelAsyncLoad() {
    requestLoadCancellation();
    return 1;
}

int getLoadStatus() { return loadStatus; }

int isAsyncLoadIdle(void) {
    return loadProgress == 0;
}

void addLoadCallback(void (*invoke)(void *, void *), void *arg, void *data) {
    int enabled = disableInterrupts();
    LoadCallback callback;
    callback.invoke = invoke;
    callback.arg = arg;
    callback.data = data;
    queueLoadCallback(&loadCallbacks, &callback);
    if (enabled)
        ee_ei();
}

void dispatchLoadCallbacks() {
    int enabled = disableInterrupts();
    int count = loadCallbacks.count;
    for (int i = 0; i < count; i++) {
        LoadCallback callback = loadCallbacks.pop();
        callback.invoke(callback.arg, callback.data);
    }
    if (enabled)
        ee_ei();
}

void LoadCallbackQueue::reset() {
    count = 0;
    head = 0;
    tail = 0;
    for (int i = 0; i < 16; ++i) {
        entries[i].clear();
    }
}

void queueLoadCallback(LoadCallbackQueue *queue, const LoadCallback *callback) {
    LoadCallback *entry = &queue->entries[queue->tail];
    entry->arg = callback->arg;
    entry->invoke = callback->invoke;
    entry->data = callback->data;
    if (++queue->tail >= 16)
        queue->tail = 0;
    ++queue->count;
}

LoadCallback LoadCallbackQueue::pop() {
    LoadCallback callback = entries[head];
    entries[head].clear();
    if (++head >= 16)
        head = 0;
    --count;
    return callback;
}

void clearLoadCallbacks() {
    LoadCallback *entry = loadCallbacks.entries;
    for (int i = 15; i != -1; --i, ++entry)
        entry->clear();
}
