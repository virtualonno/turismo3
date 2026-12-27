/* PlayStation 2 libkernl file I/O RPC. */
#include <stdarg.h>
#include <sif.h>
#include <sifcmd.h>
#include <string.h>
#include <sifrpc.h>
#include <eekernel.h>

#include "core/lib/kernel.h"
#include "core/lib/siffile.h"

static volatile int fioPending[32] = {
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1
};

static int _fio_init_flag = 0;
static int _fio_io_sema = -1;
static int _fio_sema_id = -1;
static int _fio_sema_id2 = -1;

static int *fioIoctlResult __attribute__((section(".bss"))) = 0;

static union FioRequest _fio_send __attribute__((aligned(64), section(".bss"))) = {0};
static int _fio_reply[16] __attribute__((aligned(64), section(".bss"))) = {0};

/* The largest completion has a 28-byte header and 1024 bytes of output. */
unsigned char fioTransferBuffer[28 + 1024] __attribute__((aligned(64), section(".bss"))) = {0};
static struct FioDesc _fio_fdescs[32] __attribute__((aligned(64), section(".bss"))) = {0};
static sceSifClientData _fio_client __attribute__((aligned(64), section(".bss"))) = {0};
static char _fio_version[8];

/* The completion handler does not read its state. Both the loader and CORE
   leave 80 bytes from this argument to the next cache-line aligned object;
   one cache line of state is consistent with that span. */
static int fioCompletionState[16];

#define FIO_UNCACHED(p) ((void *)((unsigned int)(p) | 0x20000000))

/* Negative semaphore IDs mark asynchronous requests for the IOP. */
#define FIO_QUEUE(request) { \
    int i; \
    WaitSema(_fio_sema_id2); \
    for (i = 0; i < 32; ++i) { \
        if (fioPending[i] == -1) { \
            fioPending[i] = request->header.semaphore; \
            request->header.semaphore = -request->header.semaphore; \
            break; \
        } \
    } \
    SignalSema(_fio_sema_id2); \
}

static void _fio_init_sema(void)
{
    struct SemaParam sp;

    if (_fio_sema_id != -1)
        return;

    sp.initCount = 1;
    sp.maxCount = 1;
    sp.option = 0;
    _fio_sema_id = CreateSema(&sp);
    _fio_sema_id2 = CreateSema(&sp);
}

static struct FioDesc *_fio_alloc_fdesc(void)
{
    struct FioDesc *d;

    _fio_init_sema();
    WaitSema(_fio_sema_id);
    for (d = _fio_fdescs; d < &_fio_fdescs[32]; ++d) {
        if (!d->flags) {
            d->flags = FioAllocated;
            SignalSema(_fio_sema_id);
            return d;
        }
    }
    SignalSema(_fio_sema_id);
    return 0;
}

static struct FioDesc *_fio_get_fdesc(int fd)
{
    struct FioDesc *desc;
    _fio_init_sema();
    WaitSema(_fio_sema_id);
    if ((unsigned int)fd >= 32) {
        SignalSema(_fio_sema_id);
        return 0;
    }
    desc = &_fio_fdescs[fd];
    SignalSema(_fio_sema_id);
    return desc;
}

void fioComplete(void *packet, void *state)
{
    int sema, command, size, i;
    void *result, *out;
    unsigned int length;
    struct FioReadEdges *edges;
    unsigned char *dst;
    memcpy(&sema, FIO_UNCACHED(fioTransferBuffer), 4);
    memcpy(&command, FIO_UNCACHED(fioTransferBuffer + 4), 4);
    memcpy(&result, FIO_UNCACHED(fioTransferBuffer + 8), 4);
    memcpy(&size, FIO_UNCACHED(fioTransferBuffer + 12), 4);
    memcpy(result, FIO_UNCACHED(fioTransferBuffer + 16), size);
    switch (command) {
    case 2:
        edges = FIO_UNCACHED(fioTransferBuffer + 20);
        if (edges->first > 0) {
            dst = edges->start;
            for (i = 0; i < edges->first; ++i)
                dst[i] = edges->head[i];
        }
        if (edges->last > 0) {
            dst = edges->end;
            for (i = 0; i < edges->last; ++i)
                dst[i] = edges->tail[i];
        }
        break;
    case 11:
        memcpy(&out, FIO_UNCACHED(fioTransferBuffer + 20), 4);
        memcpy(out, FIO_UNCACHED(fioTransferBuffer + 24), 324);
        break;
    case 12:
        memcpy(&out, FIO_UNCACHED(fioTransferBuffer + 20), 4);
        memcpy(out, FIO_UNCACHED(fioTransferBuffer + 24), 64);
        break;
    case 23:
    case 25:
    case 26:
        memcpy(&out, FIO_UNCACHED(fioTransferBuffer + 20), 4);
        memcpy(&length, FIO_UNCACHED(fioTransferBuffer + 24), 4);
        if (length > 1024)
            length = 1024;
        memcpy(out, FIO_UNCACHED(fioTransferBuffer + 28), length);
        break;
    }
    if (sema < 0) {
        sema = -sema;
        for (i = 0; i < 32; ++i) {
            if (fioPending[i] == sema) {
                fioPending[i] = -1;
                break;
            }
        }
    } else {
        iSignalSema(sema);
    }
}

static void _fio_init_io_sema(void)
{
    struct SemaParam sp;

    if (_fio_io_sema != -1)
        return;

    sp.initCount = 1;
    sp.maxCount = 1;
    sp.option = 0;
    _fio_io_sema = CreateSema(&sp);
}

static int _fio_lock(int command)
{
    _fio_init_io_sema();
    WaitSema(_fio_io_sema);
    return 0;
}

static void _fio_unlock(void)
{
    SignalSema(_fio_io_sema);
}

int sceFsInit(void)
{
    struct FioDesc *desc;
    int delay;
    void *buffer;

    sceSifInitRpc(0);
    DIntr();
    sceSifAddCmdHandler(SIF_CMDI_SYSTEM | 17, fioComplete, fioCompletionState);
    EIntr();
    for (;;) {
        if (sceSifBindRpc(&_fio_client, 0x80000001, 0) < 0)
            return -1;
        if (_fio_client.serve)
            break;
        for (delay = 0x100000; delay--; )
            ;
    }
    _fio_init_sema();
    WaitSema(_fio_sema_id);
    for (desc = _fio_fdescs; desc < &_fio_fdescs[32]; ++desc)
        desc->flags = 0;
    SignalSema(_fio_sema_id);
    buffer = fioTransferBuffer;
    if (sceSifCallRpc(&_fio_client, 255, 0, &buffer, 4, _fio_reply, 4, 0, 0) < 0)
        return -65537;
    memcpy(_fio_version, (void *)((unsigned int)_fio_reply | 0x20000000), 4);
    _fio_init_flag = 1;
    return 0;
}

char *_fio_alt_version = "....";

static int _fio_check_version(void)
{
    const char *version = __ps2_klibinfo__ + 12;
    int ret = 0;

    if (memcmp(_fio_version, version, 4) != 0 &&
        memcmp(_fio_version, _fio_alt_version, 4) != 0 &&
        memcmp(version, _fio_alt_version, 4) != 0)
        ret = 1;
    return ret;
}

int sceFsReset(void)
{
    _fio_init_flag = 0;
    memset(_fio_version, 0, 4);
    return 0;
}

/* Directory reads wait even on send failure; other commands delete the semaphore. */
static inline int fioSubmit(union FioRequest *request, int command, int size, int nameLength, int error,
                            int waitOnError)
{
    struct SemaParam sp;
    int result, sema, accepted;
    sp.initCount = 0;
    sp.maxCount = 1;
    sp.option = 0;
    sema = CreateSema(&sp);
    request->header.semaphore = sema;
    request->header.result = &result;
    request->header.resultSize = sizeof(result);
    if (sceSifCallRpc(&_fio_client, command, 0, &_fio_send, size + nameLength,
                      _fio_reply, 4, 0, 0) < 0) {
        if (waitOnError)
            WaitSema(sema);
        else
            DeleteSema(sema);
        _fio_unlock();
        return error;
    }
    accepted = *(int *)((unsigned int)_fio_reply | 0x20000000);
    _fio_unlock();
    if (!accepted) {
        DeleteSema(sema);
        return error;
    }
    WaitSema(sema);
    DeleteSema(sema);
    return result;
}

static inline int fioSubmitFixed(union FioRequest *request, int command, int size,
                                 void *out, unsigned int outSize)
{
    struct SemaParam sp;
    int result, sema, accepted;
    sp.initCount = 0;
    sp.maxCount = 1;
    sp.option = 0;
    sema = CreateSema(&sp);
    request->header.semaphore = sema;
    request->header.result = &result;
    request->header.resultSize = sizeof(result);
    if (command == 23) {
        request->devctl.out = out;
        request->devctl.outSize = outSize;
    } else if (command == 26) {
        request->ioctl2.out = out;
        request->ioctl2.outSize = outSize;
    }
    if (command != 24 && command != 25)
        sceSifWriteBackDCache(&_fio_send, size);
    if (sceSifCallRpc(&_fio_client, command, 0, &_fio_send, size,
                      _fio_reply, 4, 0, 0) < 0) {
        DeleteSema(sema);
        _fio_unlock();
        return -11;
    }
    accepted = *(int *)((unsigned int)_fio_reply | 0x20000000);
    _fio_unlock();
    if (!accepted) {
        DeleteSema(sema);
        return -11;
    }
    WaitSema(sema);
    DeleteSema(sema);
    return result;
}

int sceOpen(const char *path, int flags, ...)
{
    struct SemaParam sp;
    int result, sema, accepted;
    union FioRequest *request = &_fio_send;
    struct FioDesc *desc;
    va_list ap;
    int mode, i;
    _fio_lock(0);
    if (!_fio_init_flag)
        sceFsInit();
    if (_fio_check_version()) {
        _fio_unlock();
        return -65540;
    }
    desc = _fio_alloc_fdesc();
    if (!desc) {
        _fio_unlock();
        return -19;
    }
    va_start(ap, flags);
    mode = va_arg(ap, int);
    va_end(ap);
    for (i = 0; i < 1024; ++i)
        if (!(request->open.name[i] = path[i]))
            break;
    if (i == 1024)
        request->open.name[1023] = 0;
    request->open.flags = flags & FioOpenMask;
    request->open.mode = mode;
    request->open.index = desc - _fio_fdescs;
    sp.initCount = 0;
    sp.maxCount = 1;
    sp.option = 0;
    sema = CreateSema(&sp);
    request->header.semaphore = sema;
    request->header.result = &result;
    request->header.resultSize = sizeof(result);
    if (sceSifCallRpc(&_fio_client, 0, 0, &_fio_send, sizeof(request->open),
                      _fio_reply, 4, 0, 0) < 0) {
        DeleteSema(sema);
        _fio_unlock();
        return -11;
    }
    accepted = *(int *)((unsigned int)_fio_reply | 0x20000000);
    _fio_unlock();
    if (!accepted) {
        DeleteSema(sema);
        return -11;
    }
    WaitSema(sema);
    DeleteSema(sema);
    if (result < 0) {
        WaitSema(_fio_sema_id);
        desc->flags = 0;
        SignalSema(_fio_sema_id);
        return result;
    }
    accepted = desc - _fio_fdescs;
    WaitSema(_fio_sema_id);
    desc->iopFd = result;
    desc->flags |= flags;
    SignalSema(_fio_sema_id);
    return accepted;
}

int sceClose(int fd)
{
    struct SemaParam sp;
    int result, sema, accepted;
    union FioRequest *request = &_fio_send;
    struct FioDesc *desc = _fio_get_fdesc(fd);
    _fio_lock(1);
    if (!_fio_init_flag) {
        _fio_unlock();
        return -1;
    }
    if (!desc || !desc->flags) {
        _fio_unlock();
        return -9;
    }
    request->close.fd = desc->iopFd;
    request->close.index = desc - _fio_fdescs;
    sp.initCount = 0;
    sp.maxCount = 1;
    sp.option = 0;
    sema = CreateSema(&sp);
    request->header.semaphore = sema;
    request->header.result = &result;
    request->header.resultSize = sizeof(result);
    if (sceSifCallRpc(&_fio_client, 1, 0, &_fio_send, sizeof(request->close),
                      _fio_reply, 4, 0, 0) < 0) {
        DeleteSema(sema);
        _fio_unlock();
        return -11;
    }
    desc->flags = 0;
    accepted = *(int *)((unsigned int)_fio_reply | 0x20000000);
    _fio_unlock();
    if (!accepted) {
        DeleteSema(sema);
        return -11;
    }
    WaitSema(sema);
    DeleteSema(sema);
    if (result < 0)
        return result;
    return 0;
}

int sceLseek(int fd, int offset, int origin)
{
    struct SemaParam sp;
    int result;
    int sema, accepted;
    unsigned int flags;
    union FioRequest *request = &_fio_send;
    struct FioDesc *desc = _fio_get_fdesc(fd);
    _fio_lock(4);
    if (!_fio_init_flag) {
        _fio_unlock();
        return -1;
    }
    if (!desc || !desc->flags) {
        _fio_unlock();
        return -9;
    }
    flags = desc->flags;
    request->seek.fd = desc->iopFd;
    request->seek.offset = offset;
    request->seek.origin = origin;
    request->seek.index = desc - _fio_fdescs;
    sp.initCount = 0;
    sp.maxCount = 1;
    sp.option = 0;
    sema = CreateSema(&sp);
    request->header.semaphore = sema;
    request->header.result = &result;
    request->header.resultSize = sizeof(result);
    if (flags & FioAsync) {
        FIO_QUEUE(request);
    }
    if (sceSifCallRpc(&_fio_client, 4, 0, &_fio_send, sizeof(request->seek),
                      _fio_reply, 4, 0, 0) < 0) {
        DeleteSema(sema);
        _fio_unlock();
        return -11;
    }
    accepted = *(int *)((unsigned int)_fio_reply | 0x20000000);
    _fio_unlock();
    if (!accepted) {
        DeleteSema(sema);
        return -11;
    }
    if (flags & FioAsync) {
        DeleteSema(sema);
        return 0;
    }
    WaitSema(sema);
    DeleteSema(sema);
    return result;
}

int sceRead(int fd, void *buffer, int size)
{
    struct SemaParam sp;
    int result;
    int sema, accepted;
    unsigned int flags;
    union FioRequest *request = &_fio_send;
    struct FioDesc *desc = _fio_get_fdesc(fd);
    _fio_lock(2);
    if (!_fio_init_flag) {
        _fio_unlock();
        return -1;
    }
    if (!desc || !desc->flags) {
        _fio_unlock();
        return -9;
    }
    flags = desc->flags;
    request->read.fd = desc->iopFd;
    request->read.buffer = buffer;
    request->read.size = size;
    request->read.index = desc - _fio_fdescs;
    sp.initCount = 0;
    sp.maxCount = 1;
    sp.option = 0;
    sema = CreateSema(&sp);
    request->header.semaphore = sema;
    request->header.result = &result;
    request->header.resultSize = sizeof(result);
    if (flags & FioAsync) {
        FIO_QUEUE(request);
    }
    if (!(flags & FioSkipCacheSync))
        sceSifWriteBackDCache(buffer, size);
    sceSifWriteBackDCache(fioTransferBuffer, 164);
    sceSifWriteBackDCache(request, sizeof(request->read));
    if (sceSifCallRpc(&_fio_client, 2, 0, &_fio_send, sizeof(request->read),
                      _fio_reply, 4, 0, 0) < 0) {
        DeleteSema(sema);
        _fio_unlock();
        return -11;
    }
    accepted = *(int *)((unsigned int)_fio_reply | 0x20000000);
    _fio_unlock();
    if (!accepted) {
        DeleteSema(sema);
        return -11;
    }
    if (flags & FioAsync) {
        DeleteSema(sema);
        return 0;
    }
    WaitSema(sema);
    DeleteSema(sema);
    return result;
}

int sceWrite(int fd, const unsigned char *buffer, int size)
{
    struct SemaParam sp;
    int result;
    int sema, accepted;
    unsigned int flags;
    int i, prefix;
    union FioRequest *request = &_fio_send;
    struct FioDesc *desc = _fio_get_fdesc(fd);
    _fio_lock(3);
    if (!_fio_init_flag) {
        _fio_unlock();
        return -1;
    }
    if (!desc || !desc->flags) {
        _fio_unlock();
        return -9;
    }
    flags = desc->flags;
    request->write.fd = desc->iopFd;
    request->write.size = size;
    request->write.buffer = buffer;
    request->write.index = desc - _fio_fdescs;
    sp.initCount = 0;
    sp.maxCount = 1;
    sp.option = 0;
    sema = CreateSema(&sp);
    request->header.semaphore = sema;
    request->header.result = &result;
    request->header.resultSize = sizeof(result);
    if (flags & FioAsync) {
        FIO_QUEUE(request);
    }
    if (!((unsigned int)buffer & 15))
        prefix = 0;
    else
        prefix = (((unsigned int)buffer >> 4) << 4) + 16 - (unsigned int)buffer;
    if (size < prefix)
        prefix = size;
    if (!(flags & FioSkipCacheSync))
        sceSifWriteBackDCache((void *)buffer, size);
    buffer = (const unsigned char *)((unsigned int)buffer | 0x20000000);
    request->write.prefix = prefix;
    for (i = 0; i < prefix; ++i)
        request->write.bytes[i] = buffer[i];
    if (sceSifCallRpc(&_fio_client, 3, 0, &_fio_send, sizeof(request->write),
                      _fio_reply, 4, 0, 0) < 0) {
        DeleteSema(sema);
        _fio_unlock();
        return -11;
    }
    accepted = *(int *)((unsigned int)_fio_reply | 0x20000000);
    _fio_unlock();
    if (!accepted) {
        DeleteSema(sema);
        return -11;
    }
    if (flags & FioAsync) {
        DeleteSema(sema);
        return 0;
    }
    WaitSema(sema);
    DeleteSema(sema);
    return result;
}

int sceIoctl(int fd, int cmd, void *arg)
{
    union FioRequest *request = &_fio_send;
    struct FioDesc *desc = _fio_get_fdesc(fd);
    int i, local = 1;
    _fio_lock(5);
    fioIoctlResult = arg;
    if (!_fio_init_flag)
        sceFsInit();
    if (!desc || !desc->flags) {
        _fio_unlock();
        return -9;
    }
    request->ioctl2.out = 0;
    request->ioctl2.outSize = 0;
    switch (cmd) {
    case 1:
        WaitSema(_fio_sema_id2);
        for (i = 0; i < 32; ++i)
            if (fioPending[i] != -1)
                break;
        if (i == 32)
            *fioIoctlResult = 0;
        else
            *fioIoctlResult = 1;
        SignalSema(_fio_sema_id2);
        break;
    case 2:
        *(int *)arg = *(int *)FIO_UNCACHED(fioTransferBuffer + 16);
        break;
    case 3:
        *(long *)arg = *(long *)FIO_UNCACHED(fioTransferBuffer + 16);
        break;
    default:
        goto submit;
    }
    if (local) {
        _fio_unlock();
        return 0;
    }
submit:
    request->ioctl2.fd = desc->iopFd;
    request->ioctl2.cmd = cmd;
    if (!arg) {
        request->ioctl2.size = 0;
    } else {
        request->ioctl2.size = 1024;
        memcpy(request->ioctl2.args, arg, 1024);
    }
    return fioSubmitFixed(request, 5, sizeof(request->ioctl2), 0, 0);
}

int sceIoctl2(int fd, int cmd, const char *args, unsigned int size, void *out, unsigned int outSize)
{
    union FioRequest *request = &_fio_send;
    struct FioDesc *desc = _fio_get_fdesc(fd);
    _fio_lock(26);
    if (!_fio_init_flag)
        sceFsInit();
    if (!desc || !desc->flags) {
        _fio_unlock();
        return -9;
    }
    if (size > 1024 || outSize > 1024)
        return -22;
    if (!args)
        request->ioctl2.size = 0;
    else
        memcpy(request->ioctl2.args, args, size);
    request->ioctl2.fd = desc->iopFd;
    request->ioctl2.cmd = cmd;
    request->ioctl2.size = size;
    return fioSubmitFixed(request, 26, sizeof(request->ioctl2), out, outSize);
}

/* Single-path requests share the same synchronous RPC. */

int _fio_path_request(const char *path, int command)
{
    union FioRequest *request = &_fio_send;
    int len;
    _fio_lock(command);
    if (!_fio_init_flag)
        sceFsInit();
    for (len = 0; len < 1024; ++len)
        if (!(request->path.name[len] = path[len]))
            break;
    if (len == 1024) {
        request->path.name[1023] = 0;
        len = 1023;
    }
    return fioSubmit(request, command, 13, len, -11, 0);
}

int sceRemove(const char *path)
{
    return _fio_path_request(path, 6);
}

int sceMkdir(const char *path, int mode)
{
    union FioRequest *request = &_fio_send;
    int len;
    _fio_lock(7);
    if (!_fio_init_flag)
        sceFsInit();
    for (len = 0; len < 1024; ++len)
        if (!(request->mkdir.name[len] = path[len]))
            break;
    if (len == 1024) {
        request->mkdir.name[1023] = 0;
        len = 1023;
    }
    request->mkdir.mode = mode;
    return fioSubmit(request, 7, 17, len, -11, 0);
}

int sceRmdir(const char *path)
{
    return _fio_path_request(path, 8);
}

int sceFormat(const char *device, const char *block, const char *args, int size)
{
    union FioRequest *request = &_fio_send;
    int i;
    _fio_lock(14);
    if (!_fio_init_flag)
        sceFsInit();
    for (i = 0; i < 1024; ++i)
        if (!(request->format.device[i] = device[i]))
            break;
    if (i == 1024)
        request->format.device[1023] = 0;
    if (!block) {
        request->format.block[0] = 0;
    } else {
        for (i = 0; i < 1024; ++i)
            if (!(request->format.block[i] = block[i]))
                break;
        if (i == 1024)
            request->format.block[1023] = 0;
    }
    if (size > 1024) {
        _fio_unlock();
        return -7;
    }
    for (i = 0; i < size; ++i)
        request->format.args[i] = args[i];
    request->format.size = size;
    return fioSubmitFixed(request, 14, sizeof(request->format), 0, 0);
}

int sceAdddrv(void *driver)
{
    union FioRequest *request = &_fio_send;
    _fio_lock(15);
    if (!_fio_init_flag)
        sceFsInit();
    request->adddrv.driver = driver;
    return fioSubmit(request, 15, sizeof(request->adddrv), 0, -1, 0);
}

int sceDeldrv(const char *driver)
{
    return _fio_path_request(driver, 16);
}

int sceDopen(const char *path)
{
    int fd;
    struct FioDesc *desc = _fio_alloc_fdesc();
    if (!desc)
        return -19;
    fd = _fio_path_request(path, 9);
    if (fd < 0) {
        WaitSema(_fio_sema_id);
        desc->flags = 0;
        SignalSema(_fio_sema_id);
        return fd;
    } else {
        WaitSema(_fio_sema_id);
        desc->iopFd = fd;
        fd = desc - _fio_fdescs;
    }
    SignalSema(_fio_sema_id);
    return fd;
}

int sceDclose(int fd)
{
    struct SemaParam sp;
    int result, sema, accepted;
    union FioRequest *request = &_fio_send;
    struct FioDesc *desc = _fio_get_fdesc(fd);
    _fio_lock(10);
    if (!_fio_init_flag) {
        _fio_unlock();
        return -1;
    }
    if (!desc || !desc->flags) {
        _fio_unlock();
        return -9;
    }
    request->close.fd = desc->iopFd;
    sp.initCount = 0;
    sp.maxCount = 1;
    sp.option = 0;
    sema = CreateSema(&sp);
    request->header.semaphore = sema;
    request->header.result = &result;
    request->header.resultSize = sizeof(result);
    if (sceSifCallRpc(&_fio_client, 10, 0, &_fio_send, sizeof(request->close),
                      _fio_reply, 4, 0, 0) < 0) {
        DeleteSema(sema);
        _fio_unlock();
        return -11;
    }
    desc->flags = 0;
    accepted = *(int *)((unsigned int)_fio_reply | 0x20000000);
    _fio_unlock();
    if (!accepted) {
        DeleteSema(sema);
        return -11;
    }
    WaitSema(sema);
    DeleteSema(sema);
    if (result < 0)
        return result;
    return 0;
}

int sceDread(int fd, void *entry)
{
    union FioRequest *request = &_fio_send;
    struct FioDesc *desc = _fio_get_fdesc(fd);
    _fio_lock(11);
    if (!_fio_init_flag) {
        _fio_unlock();
        return -1;
    }
    if (!desc || !desc->flags) {
        _fio_unlock();
        return -9;
    }
    request->directory.fd = desc->iopFd;
    request->directory.entry = entry;
    return fioSubmit(request, 11, 32, 0, -11, 1);
}

int sceGetstat(const char *path, void *stat)
{
    union FioRequest *request = &_fio_send;
    int i;
    _fio_lock(12);
    if (!_fio_init_flag)
        sceFsInit();
    for (i = 0; i < 1024; ++i)
        if (!(request->getstat.name[i] = path[i]))
            break;
    if (i == 1024) {
        request->getstat.name[1023] = 0;
        i = 1023;
    }
    request->getstat.stat = stat;
    return fioSubmit(request, 12, 17, i, -11, 0);
}

int sceChstat(const char *path, const void *stat, int mask)
{
    struct SemaParam sp;
    int result, sema, accepted;
    union FioRequest *request = &_fio_send;
    int i;
    _fio_lock(13);
    if (!_fio_init_flag)
        sceFsInit();
    for (i = 0; i < 1024; ++i)
        if (!(request->chstat.name[i] = path[i]))
            break;
    if (i == 1024) {
        request->chstat.name[1023] = 0;
        i = 1023;
    }
    memcpy(request->chstat.stat, stat, 64);
    request->chstat.mask = mask;
    sp.initCount = 0;
    sp.maxCount = 1;
    sp.option = 0;
    sema = CreateSema(&sp);
    request->header.semaphore = sema;
    request->header.result = &result;
    request->header.resultSize = sizeof(result);
    sceSifWriteBackDCache(&_fio_send, sizeof(request->chstat));
    if (sceSifCallRpc(&_fio_client, 13, 0, &_fio_send, 81 + i,
                      _fio_reply, 4, 0, 0) < 0) {
        DeleteSema(sema);
        _fio_unlock();
        return -11;
    }
    accepted = *(int *)((unsigned int)_fio_reply | 0x20000000);
    _fio_unlock();
    if (!accepted) {
        DeleteSema(sema);
        return -11;
    }
    WaitSema(sema);
    DeleteSema(sema);
    return result;
}

int sceRename(const char *oldPath, const char *newPath)
{
    union FioRequest *request = &_fio_send;
    int i;
    _fio_lock(17);
    if (!_fio_init_flag)
        sceFsInit();
    for (i = 0; i < 1024; ++i)
        if (!(request->pair.first[i] = oldPath[i]))
            break;
    if (i == 1024)
        request->pair.first[1023] = 0;
    for (i = 0; i < 1024; ++i)
        if (!(request->pair.second[i] = newPath[i]))
            break;
    if (i == 1024)
        request->pair.second[1023] = 0;
    return fioSubmitFixed(request, 17, sizeof(request->pair), 0, 0);
}

int sceChdir(const char *path)
{
    return _fio_path_request(path, 18);
}

int sceSync(const char *path, int flag)
{
    union FioRequest *request = &_fio_send;
    int len;
    _fio_lock(19);
    if (!_fio_init_flag)
        sceFsInit();
    for (len = 0; len < 1024; ++len)
        if (!(request->sync.name[len] = path[len]))
            break;
    if (len == 1024) {
        request->sync.name[1023] = 0;
    }
    request->sync.flag = flag;
    return fioSubmit(request, 19, sizeof(request->sync), 0, -11, 0);
}

int sceMount(const char *fs, const char *device, int flags, const char *args, int size)
{
    union FioRequest *request = &_fio_send;
    int i;
    _fio_lock(20);
    if (!_fio_init_flag)
        sceFsInit();
    for (i = 0; i < 1024; ++i)
        if (!(request->mount.fs[i] = fs[i]))
            break;
    if (i == 1024)
        request->mount.fs[1023] = 0;
    for (i = 0; i < 1024; ++i)
        if (!(request->mount.device[i] = device[i]))
            break;
    if (i == 1024)
        request->mount.device[1023] = 0;
    if (size > 1024) {
        _fio_unlock();
        return -7;
    }
    for (i = 0; i < size; ++i)
        request->mount.args[i] = args[i];
    request->mount.flags = flags;
    request->mount.size = size;
    return fioSubmitFixed(request, 20, sizeof(request->mount), 0, 0);
}

int sceUmount(const char *path)
{
    return _fio_path_request(path, 21);
}

long sceLseek64(int fd, long offset, int origin)
{
    struct SemaParam sp;
    long result;
    int sema, accepted;
    unsigned int flags;
    union FioRequest *request = &_fio_send;
    struct FioDesc *desc = _fio_get_fdesc(fd);
    _fio_lock(22);
    if (!_fio_init_flag) {
        _fio_unlock();
        return -1;
    }
    if (!desc || !desc->flags) {
        _fio_unlock();
        return -9;
    }
    flags = desc->flags;
    request->seek64.fd = desc->iopFd;
    request->seek64.offset = offset;
    request->seek64.origin = origin;
    request->seek64.index = desc - _fio_fdescs;
    sp.initCount = 0;
    sp.maxCount = 1;
    sp.option = 0;
    sema = CreateSema(&sp);
    request->header.semaphore = sema;
    request->header.result = &result;
    request->header.resultSize = sizeof(result);
    if (flags & FioAsync) {
        FIO_QUEUE(request);
    }
    if (sceSifCallRpc(&_fio_client, 22, 0, &_fio_send, sizeof(request->seek64),
                      _fio_reply, 4, 0, 0) < 0) {
        DeleteSema(sema);
        _fio_unlock();
        return -11;
    }
    accepted = *(int *)((unsigned int)_fio_reply | 0x20000000);
    _fio_unlock();
    if (!accepted) {
        DeleteSema(sema);
        return -11;
    }
    if (flags & FioAsync) {
        DeleteSema(sema);
        return 0;
    }
    WaitSema(sema);
    DeleteSema(sema);
    return result;
}

int sceDevctl(const char *device, int cmd, const char *args, unsigned int size, void *out, unsigned int outSize)
{
    union FioRequest *request = &_fio_send;
    int i;
    _fio_lock(23);
    if (!_fio_init_flag)
        sceFsInit();
    for (i = 0; i < 1024; ++i)
        if (!(request->devctl.device[i] = device[i]))
            break;
    if (i == 1024)
        request->devctl.device[1023] = 0;
    if (size > 1024 || outSize > 1024)
        return -22;
    for (i = 0; i < size; ++i)
        request->devctl.args[i] = args[i];
    request->devctl.cmd = cmd;
    request->devctl.size = size;
    return fioSubmitFixed(request, 23, sizeof(request->devctl), out, outSize);
}

int sceSymlink(const char *oldPath, const char *newPath)
{
    union FioRequest *request = &_fio_send;
    int i;
    _fio_lock(17);
    if (!_fio_init_flag)
        sceFsInit();
    for (i = 0; i < 1024; ++i)
        if (!(request->pair.first[i] = oldPath[i]))
            break;
    if (i == 1024)
        request->pair.first[1023] = 0;
    for (i = 0; i < 1024; ++i)
        if (!(request->pair.second[i] = newPath[i]))
            break;
    if (i == 1024)
        request->pair.second[1023] = 0;
    return fioSubmitFixed(request, 24, sizeof(request->pair), 0, 0);
}

int sceReadlink(const char *path, char *out, unsigned int size)
{
    union FioRequest *request = &_fio_send;
    int i;
    _fio_lock(17);
    if (!_fio_init_flag)
        sceFsInit();
    for (i = 0; i < 1024; ++i)
        if (!(request->link.name[i] = path[i]))
            break;
    if (i == 1024)
        request->link.name[1023] = 0;
    if (size >= 1024)
        size = 1023;
    request->link.out = out;
    request->link.size = size;
    sceSifWriteBackDCache(out, size);
    return fioSubmitFixed(request, 25, sizeof(request->pair), 0, 0);
}
