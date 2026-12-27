#include "ee_hw.h"
#include "core/save/memory_card.h"
#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>
#include <libmc.h>
#include "core/system/pdistd_heap.h"
#include <string.h>

#undef EI
#define EI() ee_ei()

extern "C" {
int disableInterrupts();
void waitForMcCompletion(int *command, int *result);
int startWorkerThread(McWorker *threadOut, void (*entry)(McContext *), void *arg, int prio, void *stack, int stackSize);
void joinWorkerThread(McWorker *thread);
void exitWorkerThread(McWorker *thread);
}

// These shared runtime entry points already have bindings in every CORE.
static inline int createSemaphore(int count) { return pdistdCreateSema(count); }
static inline int signalSemaphore(int id) { return pdistdSignalSema(id); }
static inline void yieldThread() { pdistdYieldThread(); }

static inline int mcError(int result) {
    if (result <= -11) {
        result = -11;
    }
    return result;
}

namespace McBlocking {
void sceMcInit();
int sceMcClose(int fd);
int sceMcDelete(int port, int slot, const char *path);
int sceMcFormat(int port, int slot);
int sceMcGetDir(int port, int slot, const char *path, int mode, int maxEnt, sceMcTblGetDir *table);
int sceMcGetEntSpace(int port, int slot, const char *path);
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
int sceMcGetSlotMax(int port);
int sceMcMkdir(int port, int slot, const char *path);
int sceMcOpen(int port, int slot, const char *path, int mode);
int sceMcRead(int fd, void *buf, int size);
int sceMcRename(int port, int slot, const char *oldName, const char *newName);
int sceMcSeek(int fd, int offset, int origin);
int sceMcSetFileInfo(int port, int slot, const char *path, unsigned char *info, int flags);
int sceMcUnformat(int port, int slot);
int sceMcWrite(int fd, void *buf, int size);
} // namespace McBlocking

McContext *s_mcContext = 0;
int s_mcPollCounter = 0;
int s_mcLastGetDirHandle = -1;

void McSlot::reset() {
    int di = disableInterrupts();
    currentPath[0] = 0;
    dirEntryIndex = 0;
    dirEntryValid = 0;
    dirty = 0;
    type = 0;
    freeClusters = 0;
    formatted = 0;
    changed = 0;
    if (di) {
        EI();
    }
}

void McSlot::setError(int error, int resultVal) {
    int di = disableInterrupts();
    result = resultVal;
    if (error < 0) {
        int e = mcError(error);
        currentPath[0] = 0;
        dirEntryIndex = 0;
        switch (e) {
        case -1:
            reset();
            dirty = 1;
            changed = 1;
            break;
        case -11:
            reset();
            break;
        }
    }
    if (di) {
        EI();
    }
}

void McSlot::updateInfo(int err, int typeVal, int freeVal, int formattedVal, int changedFlag) {
    int di = disableInterrupts();
    int e = mcError(err);
    switch (e) {
    case -1:
        changedFlag = 1;
        // fall through
    case 0:
        type = typeVal;
        freeClusters = freeVal;
        formatted = formattedVal != 0;
        break;
    default:
        if (type) {
            changedFlag = 1;
        }
        type = 0;
        if (err == -2) {
            type = typeVal;
        }
        freeClusters = 0;
        formatted = 0;
    }
    changed = changedFlag;
    if (di) {
        EI();
    }
}

void McSlot::pollInfo() {
    int cardType;
    int free;
    int fmt;
    int *pFree = 0;
    int *pFmt = 0;
    int di = disableInterrupts();
    free = freeClusters;
    fmt = formatted;
    int *pType = &cardType;
    if (dirty) {
        dirty = 0;
        pFree = &free;
        pFmt = &fmt;
    }
    if (di) {
        EI();
    }
    int changedFlag = 0;
    int err;
    int retry;
    do {
        err = McBlocking::sceMcGetInfo(port, slot, pType, pFree, pFmt);
        err = mcError(err);
        retry = 0;
        switch (err) {
        case 0:
            if (pFree != 0) {
                retry = 1;
                pFree = 0;
                pFmt = 0;
            }
            break;
        case -1:
            retry = 1;
            pFree = &free;
            pFmt = &fmt;
            changedFlag = 1;
            break;
        case -11:
            cardType = 0;
            free = 0;
            fmt = 0;
            break;
        case -2:
            free = 0;
            changedFlag = 1;
            fmt = 0;
            break;
        }
    } while (retry);
    updateInfo(err, cardType, free, fmt, changedFlag);
}

int McPort::poll() {
    int prev = slotCount;
    int cnt = min(4, McBlocking::sceMcGetSlotMax(port));
    if (prev != cnt) {
        int di = disableInterrupts();
        slotCount = cnt;
        nextSlot = 0;
        for (int i = 0; i < 4; i++) {
            slots[i].reset();
        }
        if (di) {
            EI();
        }
    }
    slots[nextSlot].pollInfo();
    nextSlot++;
    if (nextSlot >= slotCount) {
        nextSlot = 0;
        return 1;
    }
    return 0;
}

void McPoller::pollStep() {
    if (ports[currentPort].poll()) {
        currentPort++;
        if (currentPort >= 2) {
            currentPort = 0;
        }
    }
}

// Background memory-card service loop: snapshots the pending request under
// disabled interrupts, runs the blocking libmc operation, invokes the optional
// completion callback, and wakes all threads waiting on the operation.
void mcWorkerThread(McContext *ctx) {
    while (true) {
        WaitSema(ctx->workerSema);
        if (ctx->shutdown) {
            break;
        }
        McRequest *req = &ctx->activeRequest;
        int di = disableInterrupts();
        *req = ctx->request;
        ctx->request.cmd = MC_CMD_NONE;
        if (di) {
            EI();
        }
        switch (ctx->activeRequest.cmd) {
        case 0:
            break;
        case 1:
            WaitSema(s_mcContext->apiSema);
            ctx->poller.pollStep();
            signalSemaphore(s_mcContext->apiSema);
            break;
        case 2: {
            int res = mcSyncWriteFile(req->handle, req->path, (void *)req->payload, req->length);
            void (*callback)(void *, int) = req->callback;
            void *arg = req->callbackArg;
            ctx->lastResult = res;
            if (callback) {
                callback(arg, res);
            }
            break;
        }
        case 3: {
            int res = mcSyncDelete(req->handle, req->path);
            void (*callback)(void *, int) = req->callback;
            void *arg = req->callbackArg;
            ctx->lastResult = res;
            if (callback) {
                callback(arg, res);
            }
            break;
        }
        case 4: {
            int res = mcSyncCheckFile(req->handle, req->path);
            void (*callback)(void *, int) = req->callback;
            void *arg = req->callbackArg;
            ctx->lastResult = res;
            if (callback) {
                callback(arg, res);
            }
            break;
        }
        case 5: {
            int res = mcSyncFormat(req->handle);
            void (*callback)(void *, int) = req->callback;
            void *arg = req->callbackArg;
            ctx->lastResult = res;
            if (callback) {
                callback(arg, res);
            }
            break;
        }
        case 6: {
            int res = mcSyncGetDir(req->handle, req->path, (McDirEntry *)req->payload, req->offsetOrFlags, req->length);
            void (*callback)(void *, int) = req->callback;
            void *arg = req->callbackArg;
            ctx->lastResult = res;
            if (callback) {
                callback(arg, res);
            }
            break;
        }
        case 7: {
            int res = mcSyncGetEntSpace(req->handle, req->path, (int *)req->payload);
            void (*callback)(void *, int) = req->callback;
            void *arg = req->callbackArg;
            ctx->lastResult = res;
            if (callback) {
                callback(arg, res);
            }
            break;
        }
        case 8: {
            int res = mcSyncMkdir(req->handle, req->path);
            void (*callback)(void *, int) = req->callback;
            void *arg = req->callbackArg;
            ctx->lastResult = res;
            if (callback) {
                callback(arg, res);
            }
            break;
        }
        case 9: {
            int res = mcSyncReadFile(req->handle, req->path, (void *)req->payload, req->offsetOrFlags, req->length);
            void (*callback)(void *, int) = req->callback;
            void *arg = req->callbackArg;
            ctx->lastResult = res;
            if (callback) {
                callback(arg, res);
            }
            break;
        }
        case 10: {
            int res = mcSyncRename(req->handle, req->path, (const char *)req->payload);
            void (*callback)(void *, int) = req->callback;
            void *arg = req->callbackArg;
            ctx->lastResult = res;
            if (callback) {
                callback(arg, res);
            }
            break;
        }
        case 11: {
            int res = mcSyncSetFileInfo(req->handle, req->path, (unsigned char *)req->payload, req->offsetOrFlags);
            void (*callback)(void *, int) = req->callback;
            void *arg = req->callbackArg;
            ctx->lastResult = res;
            if (callback) {
                callback(arg, res);
            }
            break;
        }
        case 13: {
            int res = mcSyncUnformat(req->handle);
            void (*callback)(void *, int) = req->callback;
            void *arg = req->callbackArg;
            ctx->lastResult = res;
            if (callback) {
                callback(arg, res);
            }
            break;
        }
        case 12: {
            int res = mcSyncWriteFileAt(req->handle, req->path, (void *)req->payload, req->offsetOrFlags, req->length);
            void (*callback)(void *, int) = req->callback;
            void *arg = req->callbackArg;
            ctx->lastResult = res;
            if (callback) {
                callback(arg, res);
            }
            break;
        }
        }
        int di2 = disableInterrupts();
        McWaiter *w = ctx->waiters;
        ctx->waiters = 0;
        ctx->busy = 0;
        if (di2) {
            EI();
        }
        while (w != 0) {
            w->result = ctx->lastResult;
            int tid = w->threadId;
            w = w->next;
            WakeupThread(tid);
        }
    }
    exitWorkerThread(&ctx->worker);
}

void mcInit() {
    if (s_mcContext != 0) {
        return;
    }
    McBlocking::sceMcInit();
    McContext *ctx = (McContext *)pdistd::memalign(64, sizeof(McContext));
    memset(ctx, 0, sizeof(McContext));
    ctx->workerSema = createSemaphore(0);
    ctx->apiSema = createSemaphore(1);
    ctx->shutdown = 0;
    int p;
    for (p = 0; p < 2; p++) {
        McPoller *poller = &ctx->poller;
        McPort *port = &poller->ports[p];
        port->port = p;
        port->slotCount = 0;
        McSlot *slot = port->slots;
        for (int s = 0; s < 4; s++, slot++) {
            slot->slot = s;
            slot->port = p;
            slot->reset();
        }
    }
    s_mcContext = ctx;
    McPoller *poller = &ctx->poller;
    for (p = 0; p < 8; p++) {
        poller->pollStep();
    }
    startWorkerThread(&ctx->worker, mcWorkerThread, ctx, 4, ctx->threadStack, sizeof(ctx->threadStack));
}

void mcExit() {
    McContext *ctx = s_mcContext;
    if (ctx == 0) {
        return;
    }
    ctx->shutdown = 1;
    signalSemaphore(ctx->workerSema);
    joinWorkerThread(&ctx->worker);
    DeleteSema(ctx->workerSema);
    DeleteSema(ctx->apiSema);
    pdistd::free(s_mcContext);
    s_mcContext = 0;
}

void mcSubmitRequest(int cmd, int handle, const char *path, int payload, int offsetOrFlags, int length, void (*callback)(void *, int), void *callbackArg) {
    McContext *ctx = s_mcContext;
    int di = disableInterrupts();
    McRequest *req = &ctx->request;
    req->cmd = (McCommand)cmd;
    req->handle = handle;
    if (path != 0) {
        strcpy(req->path, path);
    } else {
        req->path[0] = 0;
    }
    *(int *)&req->callbackArg = (int)callbackArg;
    req->payload = payload;
    req->offsetOrFlags = offsetOrFlags;
    req->length = length;
    req->callback = callback;
    ctx->busy = 1;
    if (di) {
        EI();
    }
    signalSemaphore(ctx->workerSema);
}

void mcIdlePoll() {
    McContext *ctx = s_mcContext;
    if (ctx == 0 || ctx->busy != 0) {
        return;
    }
    s_mcPollCounter++;
    if (s_mcPollCounter < 4) {
        return;
    }
    s_mcPollCounter = 0;
    mcSubmitRequest(1, 0, 0, 0, 0, 0, 0, 0);
}

int mcGetSlotCount(int port) {
    if (port < 2) {
        return s_mcContext->poller.ports[port].slotCount;
    }
    return 0;
}

int mcIsValidHandle(int handle) {
    McContext *ctx = s_mcContext;
    int valid = 0;
    int di = disableInterrupts();
    if (handle < 8) {
        int port = handle / 4;
        int slot = handle % 4;
        valid = slot < ctx->poller.ports[port].slotCount;
    }
    if (di) {
        EI();
    }
    return valid;
}

int mcRefreshSlot(int handle) {
    if (!mcIsValidHandle(handle)) {
        return 0;
    }
    mcLock();
    s_mcContext->getSlot(handle)->pollInfo();
    int changed = mcTakeChanged(handle);
    mcUnlock();
    return changed;
}

int mcTakeChanged(int handle) {
    int di = disableInterrupts();
    McSlot *s = s_mcContext->getSlot(handle);
    int val = s->changed;
    s->changed = 0;
    if (di) {
        EI();
    }
    return val;
}

int mcGetResult(int handle) {
    int di = disableInterrupts();
    int val = 1;
    if (mcIsValidHandle(handle)) {
        val = s_mcContext->getSlot(handle)->result;
    }
    if (di) {
        EI();
    }
    return val;
}

int mcGetType(int handle) {
    int di = disableInterrupts();
    int val = 0;
    if (mcIsValidHandle(handle)) {
        val = s_mcContext->getSlot(handle)->type;
    }
    if (di) {
        EI();
    }
    return val;
}

int mcGetFreeClusters(int handle) {
    int di = disableInterrupts();
    int val = 0;
    if (mcIsValidHandle(handle)) {
        val = s_mcContext->getSlot(handle)->freeClusters;
    }
    if (di) {
        EI();
    }
    return val;
}

int mcGetFormatted(int handle) {
    int di = disableInterrupts();
    int val = 0;
    if (mcIsValidHandle(handle)) {
        val = s_mcContext->getSlot(handle)->formatted;
    }
    if (di) {
        EI();
    }
    return val;
}

int mcTakeResult(int handle) {
    int di = disableInterrupts();
    int val = 1;
    if (mcIsValidHandle(handle)) {
        McSlot *s = s_mcContext->getSlot(handle);
        val = s->result;
        s->result = 0;
    }
    if (di) {
        EI();
    }
    return val;
}

int mcMapError(int defaultResult, int libmcErr) {
    int e = mcError(libmcErr);
    switch (e) {
    case -11:
    case -2:
    case -1:
        return 3;
    case -4:
        return 2;
    default:
        return defaultResult;
    }
}

int mcWriteFileInternal(int handle, const char *path, void *buf, int size) {
    int res = 1;
    if (mcIsValidHandle(handle)) {
        int port = handle / 4;
        int slot = handle % 4;
        res = 5;
        int err = McBlocking::sceMcOpen(port, slot, path, 0x702);
        int fd = err;
        if (err >= 0) {
            res = 15;
            err = McBlocking::sceMcWrite(err, buf, size);
            if (err >= 0) {
                res = 4;
                err = McBlocking::sceMcClose(fd);
                if (err == 0) {
                    res = 0;
                }
            }
        }
        res = mcMapError(res, err);
        s_mcContext->getSlot(handle)->setError(err, res);
        s_mcContext->getSlot(handle)->dirty = 1;
        s_mcContext->getSlot(handle)->currentPath[0] = 0;
    }
    return res;
}

int mcCheckFileInternal(int handle, const char *path) {
    if (!mcIsValidHandle(handle)) {
        return 1;
    }
    int errCode = 10;
    int port = handle / 4;
    int slot = handle % 4;
    int err = McBlocking::sceMcOpen(port, slot, path, 1);
    if (err >= 0) {
        errCode = 4;
        err = McBlocking::sceMcClose(err);
        if (err == 0) {
            errCode = 0;
        }
    }
    errCode = mcMapError(errCode, err);
    s_mcContext->getSlot(port, slot)->setError(err, errCode);
    s_mcContext->getSlot(port, slot)->currentPath[0] = 0;
    return errCode;
}

int mcMkdirInternal(int handle, const char *path) {
    int res = 1;
    if (mcIsValidHandle(handle)) {
        int port = handle / 4;
        int slot = handle % 4;
        int errCode = 9;
        int err = McBlocking::sceMcMkdir(port, slot, path);
        if (err == 0) {
            errCode = 0;
        }
        res = mcMapError(errCode, err);
        s_mcContext->getSlot(handle)->setError(err, res);
        s_mcContext->getSlot(handle)->dirty = 1;
        s_mcContext->getSlot(handle)->currentPath[0] = 0;
    }
    return res;
}

int mcWriteFileAtInternal(int handle, const char *path, void *buf, int offset, int size) {
    int res = 1;
    if (mcIsValidHandle(handle)) {
        int port = handle / 4;
        int slot = handle % 4;
        res = 10;
        int err = McBlocking::sceMcOpen(port, slot, path, 0x103);
        int fd = err;
        if (err == -4 && offset == 0) {
            res = 5;
            err = McBlocking::sceMcOpen(port, slot, path, 0x200);
            fd = err;
        }
        if (err >= 0) {
            res = 13;
            if (offset != 0) {
                err = McBlocking::sceMcSeek(err, offset, 0);
                if (err != offset) {
                    goto fail;
                }
            }
            res = 15;
            err = McBlocking::sceMcWrite(fd, buf, size);
            if (err >= 0) {
                res = 4;
                err = McBlocking::sceMcClose(fd);
                if (err == 0) {
                    res = 0;
                }
            }
        }
    fail:
        res = mcMapError(res, err);
        s_mcContext->getSlot(handle)->setError(err, res);
        s_mcContext->getSlot(handle)->dirty = 1;
        s_mcContext->getSlot(handle)->currentPath[0] = 0;
    }
    return res;
}

int mcSyncWriteFile(int handle, const char *path, void *buf, int size) {
    WaitSema(s_mcContext->apiSema);
    int res = mcWriteFileInternal(handle, path, buf, size);
    signalSemaphore(s_mcContext->apiSema);
    return res;
}

int mcSyncDelete(int handle, const char *path) {
    WaitSema(s_mcContext->apiSema);
    int res = 1;
    if (mcIsValidHandle(handle)) {
        int port = handle / 4;
        int slot = handle % 4;
        int errCode = 6;
        int err = McBlocking::sceMcDelete(port, slot, path);
        if (err == 0) {
            errCode = 0;
        }
        res = mcMapError(errCode, err);
        s_mcContext->getSlot(handle)->setError(err, res);
        s_mcContext->getSlot(handle)->dirty = 1;
        s_mcContext->getSlot(handle)->currentPath[0] = 0;
    }
    signalSemaphore(s_mcContext->apiSema);
    return res;
}

int mcSyncCheckFile(int handle, const char *path) {
    WaitSema(s_mcContext->apiSema);
    int res = mcCheckFileInternal(handle, path);
    signalSemaphore(s_mcContext->apiSema);
    return res;
}

int mcSyncFormat(int handle) {
    WaitSema(s_mcContext->apiSema);
    int res = 1;
    if (mcIsValidHandle(handle)) {
        int port = handle / 4;
        int slot = handle % 4;
        int errCode = 7;
        int err = McBlocking::sceMcFormat(port, slot);
        if (err >= 0) {
            errCode = 0;
        }
        res = mcMapError(errCode, err);
        s_mcContext->getSlot(handle)->setError(err, res);
        s_mcContext->getSlot(handle)->dirty = 1;
        s_mcContext->getSlot(handle)->currentPath[0] = 0;
    }
    signalSemaphore(s_mcContext->apiSema);
    return res;
}

int mcSyncGetDir(int handle, const char *path, McDirEntry *entries, int offset, int count) {
    WaitSema(s_mcContext->apiSema);
    int res = 1;
    if (mcIsValidHandle(handle)) {
        McContext *ctx = s_mcContext;
        McSlot *s = ctx->getSlot(handle);
        res = 8;
        s->dirEntryValid = 0;
        if (s_mcLastGetDirHandle != handle) {
            s_mcLastGetDirHandle = handle;
            s->dirEntryIndex = 0x7fffffff;
        }
        if (strcmp(s->currentPath, path) != 0) {
            strcpy(s->currentPath, path);
            s->dirEntryIndex = 0x7fffffff;
        }
        int skip = offset - s->dirEntryIndex;
        bool firstFlag = offset == 0;
        if (skip < 0) {
            s->dirEntryIndex = 0;
            skip = offset;
            firstFlag = true;
        }
        int err;
        while (skip != 0) {
            int req = (skip <= 32) ? skip : 32;
            err = McBlocking::sceMcGetDir(s->port, s->slot, path, !firstFlag, req, (sceMcTblGetDir *)ctx->ioBuf);
            if (err == req) {
                firstFlag = false;
                skip -= err;
                s->dirEntryIndex += err;
            } else {
                goto done;
            }
        }
        unsigned int remaining;
        int i;
        do {
            memset(ctx->ioBuf, 0, sizeof(ctx->ioBuf));
            int req = count;
            if ((unsigned int)req > 32) {
                req = 32;
            }
            err = McBlocking::sceMcGetDir(s->port, s->slot, path, !firstFlag, req, (sceMcTblGetDir *)ctx->ioBuf);
            if (err < 0) {
                goto done;
            }
            sceMcTblGetDir *src = (sceMcTblGetDir *)ctx->ioBuf;
            for (i = 0; i < err; i++, src++, entries++) {
                memset(entries, 0, sizeof(McDirEntry));
                entries->create.sec = src->_Create.Sec;
                entries->create.min = src->_Create.Min;
                entries->create.hour = src->_Create.Hour;
                entries->create.day = src->_Create.Day;
                entries->create.month = src->_Create.Month;
                entries->create.year = src->_Create.Year;
                entries->modify.sec = src->_Modify.Sec;
                entries->modify.min = src->_Modify.Min;
                entries->modify.hour = src->_Modify.Hour;
                entries->modify.day = src->_Modify.Day;
                entries->modify.month = src->_Modify.Month;
                entries->modify.year = src->_Modify.Year;
                entries->fileSizeByte = src->FileSizeByte;
                entries->attrFile = src->AttrFile;
                entries->reserve = src->Reserve2[1];
                strcpy(entries->entryName, (const char *)src->EntryName);
                s->dirEntryValid++;
                s->dirEntryIndex++;
            }
            firstFlag = false;
            remaining = count - req;
            count = remaining;
            if (err != req) {
                break;
            }
        } while (remaining != 0);
        for (i = 0; i < remaining; i++, entries++) {
            memset(entries, 0, sizeof(McDirEntry));
        }
    done:
        if (err >= 0) {
            res = 0;
        }
        res = mcMapError(res, err);
        s->setError(err, res);
    }
    signalSemaphore(s_mcContext->apiSema);
    return res;
}

int mcSyncGetEntSpace(int handle, const char *path, int *outSpace) {
    WaitSema(s_mcContext->apiSema);
    int res = 1;
    *outSpace = 0;
    if (mcIsValidHandle(handle)) {
        int port = handle / 4;
        int slot = handle % 4;
        int err = McBlocking::sceMcGetEntSpace(port, slot, path);
        if (err >= 0) {
            *outSpace = err;
            res = 0;
        }
        res = mcMapError(res, err);
        s_mcContext->getSlot(port, slot)->setError(err, res);
        s_mcContext->getSlot(port, slot)->currentPath[0] = 0;
    }
    signalSemaphore(s_mcContext->apiSema);
    return res;
}

int mcSyncMkdir(int handle, const char *path) {
    WaitSema(s_mcContext->apiSema);
    int res = mcMkdirInternal(handle, path);
    signalSemaphore(s_mcContext->apiSema);
    return res;
}

int mcSyncReadFile(int handle, const char *path, void *buf, int offset, int size) {
    int res = 1;
    WaitSema(s_mcContext->apiSema);
    if (mcIsValidHandle(handle)) {
        int port = handle / 4;
        int slot = handle % 4;
        res = 10;
        s_mcContext->getSlot(handle)->fd = -1;
        int err = McBlocking::sceMcOpen(port, slot, path, 1);
        int fd = err;
        if (err >= 0) {
            res = 13;
            if (offset != 0) {
                err = McBlocking::sceMcSeek(err, offset, 0);
                if (err != offset) {
                    goto fail;
                }
            }
            res = 11;
            err = McBlocking::sceMcRead(fd, buf, size);
            if (err >= 0) {
                s_mcContext->getSlot(handle)->fd = err;
                res = 4;
                err = McBlocking::sceMcClose(fd);
                if (err == 0) {
                    res = 0;
                }
            }
        }
    fail:
        res = mcMapError(res, err);
        s_mcContext->getSlot(handle)->setError(err, res);
        s_mcContext->getSlot(handle)->currentPath[0] = 0;
    }
    signalSemaphore(s_mcContext->apiSema);
    return res;
}

int mcSyncRename(int handle, const char *oldPath, const char *newPath) {
    WaitSema(s_mcContext->apiSema);
    int res = 1;
    if (mcIsValidHandle(handle)) {
        int port = handle / 4;
        int slot = handle % 4;
        int errCode = 7;
        int err = McBlocking::sceMcRename(port, slot, oldPath, newPath);
        if (err >= 0) {
            errCode = 0;
        }
        res = mcMapError(errCode, err);
        s_mcContext->getSlot(handle)->setError(err, res);
        s_mcContext->getSlot(handle)->dirty = 1;
        s_mcContext->getSlot(handle)->currentPath[0] = 0;
    }
    signalSemaphore(s_mcContext->apiSema);
    return res;
}

int mcSyncSetFileInfo(int handle, const char *path, unsigned char *info, int flags) {
    WaitSema(s_mcContext->apiSema);
    int res = 1;
    if (mcIsValidHandle(handle)) {
        int port = handle / 4;
        int slot = handle % 4;
        int errCode = 7;
        int err = McBlocking::sceMcSetFileInfo(port, slot, path, info, flags);
        if (err >= 0) {
            errCode = 0;
        }
        res = mcMapError(errCode, err);
        s_mcContext->getSlot(handle)->setError(err, res);
        s_mcContext->getSlot(handle)->dirty = 1;
        s_mcContext->getSlot(handle)->currentPath[0] = 0;
    }
    signalSemaphore(s_mcContext->apiSema);
    return res;
}

int mcSyncUnformat(int handle) {
    WaitSema(s_mcContext->apiSema);
    int res = 1;
    if (mcIsValidHandle(handle)) {
        int port = handle / 4;
        int slot = handle % 4;
        int errCode = 14;
        int err = McBlocking::sceMcUnformat(port, slot);
        if (err >= 0) {
            errCode = 0;
        }
        res = mcMapError(errCode, err);
        s_mcContext->getSlot(handle)->setError(err, res);
        s_mcContext->getSlot(handle)->dirty = 1;
        s_mcContext->getSlot(handle)->currentPath[0] = 0;
    }
    signalSemaphore(s_mcContext->apiSema);
    return res;
}

int mcSyncWriteFileAt(int handle, const char *path, void *buf, int offset, int size) {
    WaitSema(s_mcContext->apiSema);
    int res = mcWriteFileAtInternal(handle, path, buf, offset, size);
    signalSemaphore(s_mcContext->apiSema);
    return res;
}

int mcSyncSaveIconSys(int handle, const McSaveDesc *desc) {
    char path[64];
    WaitSema(s_mcContext->apiSema);
    path[0] = '/';
    strcpy(&path[1], desc->dirName);
    int res = mcCheckFileInternal(handle, path);
    if (res == 0 || (res == 2 && (res = mcMkdirInternal(handle, path)) == 0)) {
        strcat(path, "/");
        char *filePart = path + strlen(path);
        strcpy(filePart, desc->files[0]->name);
        res = mcWriteFileAtInternal(handle, path, desc->files[0]->data, 0, desc->files[0]->size);
        if (res == 0) {
            if (desc->files[1] != 0) {
                strcpy(filePart, desc->files[1]->name);
                res = mcWriteFileAtInternal(handle, path, desc->files[1]->data, 0, desc->files[1]->size);
                if (res != 0) {
                    signalSemaphore(s_mcContext->apiSema);
                    return res;
                }
            }
            if (desc->files[2] != 0) {
                strcpy(filePart, desc->files[2]->name);
                res = mcWriteFileAtInternal(handle, path, desc->files[2]->data, 0, desc->files[2]->size);
                if (res != 0) {
                    signalSemaphore(s_mcContext->apiSema);
                    return res;
                }
            }
            strcpy(filePart, "icon.sys");
            res = mcWriteFileAtInternal(handle, path, desc->iconSys, 0, sizeof(sceMcIconSys));
        }
    }
    signalSemaphore(s_mcContext->apiSema);
    return res;
}

void mcLock() {
    WaitSema(s_mcContext->apiSema);
}

void mcUnlock() {
    signalSemaphore(s_mcContext->apiSema);
}

void mcAsyncWriteFile(int handle, const char *path, void *buf, int size, void (*callback)(void *, int), void *callbackArg) {
    mcSubmitRequest(12, handle, path, (int)buf, 0, size, callback, callbackArg);
}

void mcAsyncDelete(int handle, const char *path, void (*callback)(void *, int), void *callbackArg) {
    mcSubmitRequest(3, handle, path, 0, 0, 0, callback, callbackArg);
}

void mcAsyncCheckFile(int handle, const char *path, void (*callback)(void *, int), void *callbackArg) {
    mcSubmitRequest(4, handle, path, 0, 0, 0, callback, callbackArg);
}

void mcAsyncFormat(int handle, void (*callback)(void *, int), void *callbackArg) {
    mcSubmitRequest(5, handle, 0, 0, 0, 0, callback, callbackArg);
}

void mcAsyncGetDir(int handle, const char *path, McDirEntry *entries, int offset, int count, void (*callback)(void *, int), void *callbackArg) {
    mcSubmitRequest(6, handle, path, (int)entries, offset, count, callback, callbackArg);
}

void mcAsyncGetEntSpace(int handle, const char *path, int *outSpace, void (*callback)(void *, int), void *callbackArg) {
    // Retail queues command 6 here, not the worker's GetEntSpace command 7.
    mcSubmitRequest(6, handle, path, (int)outSpace, 0, 0, callback, callbackArg);
}

void mcAsyncMkdir(int handle, const char *path, void (*callback)(void *, int), void *callbackArg) {
    mcSubmitRequest(8, handle, path, 0, 0, 0, callback, callbackArg);
}

void mcAsyncReadFile(int handle, const char *path, void *buf, int offset, int size, void (*callback)(void *, int), void *callbackArg) {
    mcSubmitRequest(9, handle, path, (int)buf, offset, size, callback, callbackArg);
}

void mcAsyncRename(int handle, const char *oldPath, const char *newPath, void (*callback)(void *, int), void *callbackArg) {
    mcSubmitRequest(10, handle, oldPath, (int)newPath, 0, 0, callback, callbackArg);
}

void mcAsyncSetFileInfo(int handle, const char *path, unsigned char *info, int flags, void (*callback)(void *, int), void *callbackArg) {
    mcSubmitRequest(11, handle, path, (int)info, flags, 0, callback, callbackArg);
}

void mcAsyncUnformat(int handle, void (*callback)(void *, int), void *callbackArg) {
    mcSubmitRequest(13, handle, 0, 0, 0, 0, callback, callbackArg);
}

void mcAsyncWriteFileAt(int handle, const char *path, void *buf, int offset, int size, void (*callback)(void *, int), void *callbackArg) {
    mcSubmitRequest(12, handle, path, (int)buf, offset, size, callback, callbackArg);
}

int mcWaitAsync() {
    McWaiter waiter;
    McContext *ctx = s_mcContext;
    int di = disableInterrupts();
    int waiting;
    if (ctx->busy != 0) {
        waiter.next = ctx->waiters;
        waiter.threadId = GetThreadId();
        ctx->waiters = &waiter;
        waiting = 1;
    } else {
        waiter.result = ctx->lastResult;
        waiting = 0;
    }
    if (di) {
        EI();
    }
    if (waiting) {
        SleepThread();
    }
    return waiter.result;
}

int mcGetDirEntryValid(int handle) {
    int di = disableInterrupts();
    int val = 0;
    if (mcIsValidHandle(handle)) {
        val = s_mcContext->getSlot(handle)->dirEntryValid;
    }
    if (di) {
        EI();
    }
    return val;
}

int mcGetLastReadBytes(int handle) {
    int di = disableInterrupts();
    int val = 0;
    if (mcIsValidHandle(handle)) {
        val = s_mcContext->getSlot(handle)->fd;
    }
    if (di) {
        EI();
    }
    return val;
}

template <class T>
T min(T a, T b) {
    return a < b ? a : b;
}
