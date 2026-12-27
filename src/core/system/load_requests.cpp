#include "ee_hw.h"
#include "core/gzip/inflate_loader.h"
#include "core/system/pdistd_heap.h"
#include <eekernel.h>
#include <string.h>
#include "core/system/pdi_client_rpc.h"
#include "core/system/database_io.h"
#include "core/system/iso_directory.h"

#define enableInterrupts() ee_ei()
extern "C" int disableInterrupts();

struct LoadRequest {
    LoadRequest *next;
    int status;
    void *result;
    int size, thread;
};

struct LoadJob {
    DatabaseIoContext *context;
    const char *path;
    DatabaseFileInfo info;
    int ownsMemory;
    void *memory;
    int size, flags;
};

struct LoadWorker {
    int reserved[2];
    void *stack;
    int stopping, semaphore, queued, pending;
    int cancelled;
    LoadRequest *first;
    LoadJob job;
    int handle;
    void *result;
    int status;
};

DatabaseIoContext databaseIoContext;
LoadWorker loadWorker = { 0 };
static unsigned char archiveWorkspace[12672];

void *waitLoadRequest(LoadRequest *request);
void waitLoadWorker();
int queueLoadRequest(DatabaseIoContext *context, const char *path, void *memory, int size,
                     int inflate, LoadRequest *request);
void releaseArchiveBuffer(DatabaseIoContext *);
void mcInit();
void mcExit();
extern "C" int startWorkerThread(LoadWorker *, void (*)(void *), void *, int, void *, int);
extern "C" void joinWorkerThread(LoadWorker *);
extern "C" void exitWorkerThread(LoadWorker *);

namespace pdipipe {
int openRead(int sector, int size, int bufferSize, const char *path);
void readEx(int handle, void *buffer, int size, int noCache);
void close(int handle);
}
template <class T> T min(T, T);

int isLoadRequestQueued(LoadRequest *request) {
    LoadWorker *worker = &loadWorker;
    int enabled = disableInterrupts();
    LoadRequest *entry = worker->first;
    while (entry && entry != request) entry = entry->next;
    if (enabled) enableInterrupts();
    return entry == request;
}

void setLoadRequestStatus(int status) {
    int enabled = disableInterrupts();
    for (LoadRequest *entry = loadWorker.first; entry; entry = entry->next)
        entry->status = status;
    if (enabled) enableInterrupts();
}

void resolveDatabasePath(DatabaseIoContext *context, const char **path, unsigned *offset,
                         int compressed, char *buffer, int capacity) {
    switch (context->mode) {
    case DATABASE_ARCHIVE: {
        *path = 0;
        DatabaseFileInfo archive;
        archive = context->archive;
        *offset += archive.sector;
        break;
    }
    case DATABASE_DISC:
        *path = 0;
        break;
    case DATABASE_HOST_ARCHIVE:
        strcpy(buffer, "host:");
        strcat(buffer, context->archivePath);
        *path = buffer;
        *offset <<= 11;
        break;
    case DATABASE_HOST_FILES:
        strcpy(buffer, "host:data/");
        strcat(buffer, *path);
        if (compressed) strcat(buffer, ".gz");
        *offset = 0;
        *path = buffer;
        break;
    }
    if (!*path) buffer[0] = 0;
}

void loadWorkerMain(void *) {
    LoadWorker *worker = &loadWorker;
    for (;;) {
        WaitSema(worker->semaphore);
        if (worker->stopping) break;
        int enabled = disableInterrupts();
        int queued = worker->queued;
        LoadJob job;
        job = worker->job;
        setLoadRequestStatus(1);
        if (enabled) enableInterrupts();
        if (!queued) continue;

        char buffer[256];
        const char *path = job.path;
        unsigned offset = job.info.sector;
        int size = job.info.size;
        if (job.flags) size = job.info.unpackedSize;
        resolveDatabasePath(job.context, &path, &offset, job.flags, buffer, sizeof(buffer));
        int pipe = pdipipe::openRead(offset, size, 0x40000, path);
        worker->handle = pipe;
        unsigned char *result = (unsigned char *)job.memory;
        if (!job.flags) {
            int remaining = job.size;
            unsigned char *dest = result;
            while (remaining && !worker->cancelled) {
                int count = min(remaining, 0x40000);
                pdipipe::read(pipe, dest, count);
                remaining -= count;
                dest += count;
            }
        } else {
            int alignMask = -64;
            int readSize = 8192;
            char input[readSize + 64];
            ChangeThreadPriority(GetThreadId(), 9);
            GZIP::InflateLoader(pipe, result, (void *)(((int)input + 63) & alignMask), readSize);
            ChangeThreadPriority(GetThreadId(), 4);
        }
        enabled = disableInterrupts();
        // Detach the waiters before closing the pipe and waking their threads.
        int status = 3;
        worker->queued = worker->pending = 0;
        if (worker->cancelled) {
            if (job.ownsMemory) {
                pdistd::free(result);
                result = 0;
            }
            status = 2;
        }
        LoadRequest *request = worker->first;
        worker->result = result;
        worker->status = status;
        worker->first = 0;
        if (enabled) enableInterrupts();
        pdipipe::close(pipe);
        while (request) {
            enabled = disableInterrupts();
            int thread = request->thread;
            request->status = status;
            request->result = result;
            request->size = size;
            request->thread = -1;
            request = request->next;
            if (enabled) enableInterrupts();
            if (thread != -1) WakeupThread(thread);
        }
    }
    exitWorkerThread(worker);
}

void addLoadRequest(LoadRequest *request, int thread) {
    LoadWorker *worker = &loadWorker;
    if (!request) return;
    int enabled = disableInterrupts();
    if (!isLoadRequestQueued(request)) {
        request->next = worker->first;
        request->status = 0;
        worker->first = request;
        request->result = 0;
    }
    request->thread = thread;
    if (enabled) enableInterrupts();
}

int queueLoadRequest(DatabaseIoContext *context, const char *path, void *memory, int size,
                     int inflate, LoadRequest *request) {
    LoadWorker *worker = &loadWorker;
    DatabaseFileInfo info;
    while (findDatabaseFile(path, &info, &databaseIoContext) == -1) {}
    int fileSize;
    if (inflate) fileSize = info.unpackedSize;
    else fileSize = info.size;
    fileSize = (fileSize + 63) & ~63;
    int ownsMemory = 0;
    if (!size) size = fileSize;
    if (!(info.flags & 4)) inflate = 0;
    if (!memory) {
        memory = pdistd::memalign(64, size);
        ownsMemory = 1;
    }
    int enabled = disableInterrupts();
    int accepted = 0;
    if (!worker->pending) {
        worker->queued = 1;
        worker->job.context = context;
        worker->job.path = path;
        worker->cancelled = 0;
        worker->job.info = info;
        worker->job.ownsMemory = ownsMemory;
        worker->job.memory = memory;
        worker->job.size = size;
        worker->job.flags = inflate;
        addLoadRequest(request, -1);
        accepted = 1;
    }
    if (enabled) enableInterrupts();
    return accepted;
}

void notifyLoadWorker() {
    loadWorker.pending = 1;
    pdistdSignalSema(loadWorker.semaphore);
}

void *waitLoadRequest(LoadRequest *request) {
    LoadWorker *worker = &loadWorker;
    int queued;
    int enabled = disableInterrupts();
    if (!worker->pending) {
        queued = 0;
        void *result = worker->result;
        int status = worker->status;
        request->status = status;
        request->result = result;
        request->thread = -1;
    } else {
        queued = 1;
        addLoadRequest(request, GetThreadId());
    }
    if (enabled) enableInterrupts();
    while (queued) {
        SleepThread();
        if (request->thread == -1) break;
    }
    return request->result;
}

void requestLoadCancellation() {
    LoadWorker *worker = &loadWorker;
    int enabled = disableInterrupts();
    if (worker->pending) worker->cancelled = 1;
    if (enabled) enableInterrupts();
}

extern "C" void *readDatabaseFile(const char *path, void *memory, int size, int flags,
                                  DatabaseIoContext *context) {
    LoadRequest request;
    while (!queueLoadRequest(context, path, memory, size, flags, &request))
        waitLoadWorker();
    notifyLoadWorker();
    return waitLoadRequest(&request);
}

int submitLoadRequest(const char *path, void *memory, int size, int inflate, DatabaseIoContext *context) {
    if (!queueLoadRequest(context, path, memory, size, inflate, 0)) return 0;
    notifyLoadWorker();
    return 1;
}

void waitLoadWorker() {
    LoadRequest request;
    waitLoadRequest(&request);
}

struct InstrumentFileHeader {
    int magic;
    int pad04[3];
    int sampleSize;    // bytes of sample data following the instrument data
    int size;          // instrument data, including this header
    int pad18[2];
};

enum {
    ENGINE_MAGIC = 0x4e474e45,       // "ENGN"
    INSTRUMENT_MAGIC = 0x54534e49    // "INST"
};

// Loads the instrument data into memory and streams its samples to the sound processor.
extern "C" void *readInstrumentFile(const char *path, unsigned sampleAddress, void *memory, int capacity) {
    DatabaseFileInfo info;
    char resolved[256];
    unsigned sector;
    int alignMask = -64;
    InstrumentFileHeader *header = (InstrumentFileHeader *)(((int)alloca(64 + 63) + 63) & alignMask);
    while (findDatabaseFile(path, &info, &databaseIoContext) == -1) {}
    int size = info.size;
    sector = info.sector;
    resolveDatabasePath(&databaseIoContext, &path, &sector, 0, resolved, 256);
    int pipe = pdipipe::openRead(sector, size, 0x40000, path);
    pdipipe::readEx(pipe, header, sizeof(InstrumentFileHeader), 0);
    if (header->magic == ENGINE_MAGIC || header->magic == INSTRUMENT_MAGIC) {
        int remaining = header->size;
        if (!capacity) capacity = remaining;
        if (!memory) memory = pdistd::memalign(64, capacity);
        remaining -= sizeof(InstrumentFileHeader);
        pdipipe::readEx(pipe, memory, remaining, 0);
        memmove((char *)memory + sizeof(InstrumentFileHeader), memory, remaining);
        memcpy(memory, header, sizeof(InstrumentFileHeader));
        pdipipe::readEx(pipe, (void *)sampleAddress, ((InstrumentFileHeader *)memory)->sampleSize, 1);
    }
    pdipipe::close(pipe);
    return memory;
}

int loadWorkerActive = 0;

void initializeLoadWorker(int mode) {
    if (loadWorkerActive) return;
    loadWorkerActive = 1;
    setArchiveWorkspace(archiveWorkspace, 12672);
    openArchiveContext(&databaseIoContext, DATABASE_ARCHIVE, (const char *)mode, 0);
    mcInit();
    LoadWorker *worker = &loadWorker;
    memset(worker, 0, sizeof(*worker));
    worker->stopping = 0;
    worker->semaphore = pdistdCreateSema(0);
    worker->stack = pdistd::memalign(64, 0x8000);
    startWorkerThread(worker, loadWorkerMain, 0, 4, worker->stack, 0x8000);
}

void shutdownLoadWorker() {
    LoadWorker *worker = &loadWorker;
    if (!loadWorkerActive) return;
    loadWorkerActive = 0;
    worker->stopping = 1;
    pdistdSignalSema(worker->semaphore);
    joinWorkerThread(worker);
    exitWorkerThread(worker);
    DeleteSema(worker->semaphore);
    pdistd::free(worker->stack);
    releaseArchiveBuffer(&databaseIoContext);
    mcExit();
}

int minLoadSize(int a, int b) { return a < b ? a : b; }
