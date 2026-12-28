#ifndef CORE_SAVE_MEMORY_CARD_H
#define CORE_SAVE_MEMORY_CARD_H

struct McDirEntry {
    struct {
        unsigned char resv2;
        unsigned char sec;
        unsigned char min;
        unsigned char hour;
        unsigned char day;
        unsigned char month;
        unsigned short year;
    } create;
    struct {
        unsigned char resv2;
        unsigned char sec;
        unsigned char min;
        unsigned char hour;
        unsigned char day;
        unsigned char month;
        unsigned short year;
    } modify;
    unsigned int fileSizeByte;
    unsigned short attrFile;
    unsigned short attrPad;
    unsigned int reserve;
    char entryName[32];
    int entryTail;
};

struct McIconFile {
    const char *name;
    void *data;
    int size;
};

struct McSaveDesc {
    const char *dirName;
    void *iconSys;
    McIconFile *files[3];
};

struct McSlot {
    char currentPath[64];
    int dirEntryIndex;
    int dirEntryValid;
    int fd;
    int port;
    int slot;
    int dirty;
    int type;
    int freeClusters;
    int formatted;
    int changed;
    int result;

    void reset();
    void setError(int error, int resultVal);
    void updateInfo(int err, int typeVal, int freeVal, int formattedVal, int changedFlag);
    void pollInfo();
};

struct McPort {
    int port;
    int slotCount;
    int nextSlot;
    McSlot slots[4];

    int poll();
};

struct McPoller {
    int currentPort;
    McPort ports[2];

    void pollStep();
};

enum McCommand {
    MC_CMD_NONE = 0,
    MC_CMD_POLL = 1,
    MC_CMD_WRITE_FILE = 2,
    MC_CMD_DELETE = 3,
    MC_CMD_CHECK_FILE = 4,
    MC_CMD_FORMAT = 5,
    MC_CMD_GET_DIR = 6,
    MC_CMD_GET_ENT_SPACE = 7,
    MC_CMD_MKDIR = 8,
    MC_CMD_READ_FILE = 9,
    MC_CMD_RENAME = 10,
    MC_CMD_SET_FILE_INFO = 11,
    MC_CMD_WRITE_FILE_AT = 12,
    MC_CMD_UNFORMAT = 13
};

struct McRequest {
    McCommand cmd;
    int handle;
    char path[64];
    int payload;
    int offsetOrFlags;
    int length;
    void (*callback)(void *, int);
    void *callbackArg;
};

struct McWaiter {
    McWaiter *next;
    int threadId;
    int result;
};

struct McWorker {
    int threadId;
    int completionSema;
};

struct McContext {
    unsigned char ioBuf[2048];
    unsigned char threadStack[3072];
    McWorker worker;
    int workerSema;
    int apiSema;
    int shutdown;
    McPoller poller;
    McRequest request;
    McRequest activeRequest;
    int busy;
    int lastResult;
    McWaiter *waiters;
    int contextTail[11];

    inline McSlot *getSlot(int port, int slot) {
        return &poller.ports[port].slots[slot];
    }

    inline McSlot *getSlot(int handle) {
        int port = handle / 4;
        int slot = handle % 4;
        return &poller.ports[port].slots[slot];
    }
};

void mcWorkerThread(McContext *ctx);
void mcInit(void);
void mcExit(void);
void mcSubmitRequest(int cmd, int handle, const char *path, int payload, int offsetOrFlags, int length, void (*callback)(void *, int), void *callbackArg);
void mcIdlePoll(void);
int mcGetSlotCount(int port);
int mcIsValidHandle(int handle);
int mcRefreshSlot(int handle);
int mcTakeChanged(int handle);
int mcGetResult(int handle);
int mcGetType(int handle);
int mcGetFreeClusters(int handle);
int mcGetFormatted(int handle);
int mcTakeResult(int handle);
int mcMapError(int defaultResult, int libmcErr);
int mcWriteFileInternal(int handle, const char *path, void *buf, int size);
int mcCheckFileInternal(int handle, const char *path);
int mcMkdirInternal(int handle, const char *path);
int mcWriteFileAtInternal(int handle, const char *path, void *buf, int offset, int size);
int mcSyncWriteFile(int handle, const char *path, void *buf, int size);
int mcSyncDelete(int handle, const char *path);
int mcSyncCheckFile(int handle, const char *path);
int mcSyncFormat(int handle);
int mcSyncGetDir(int handle, const char *path, McDirEntry *entries, int offset, int count);
int mcSyncGetEntSpace(int handle, const char *path, int *outSpace);
int mcSyncMkdir(int handle, const char *path);
int mcSyncReadFile(int handle, const char *path, void *buf, int offset, int size);
int mcSyncRename(int handle, const char *oldPath, const char *newPath);
int mcSyncSetFileInfo(int handle, const char *path, unsigned char *info, int flags);
int mcSyncUnformat(int handle);
int mcSyncWriteFileAt(int handle, const char *path, void *buf, int offset, int size);
int mcSyncSaveIconSys(int handle, const McSaveDesc *desc);
void mcLock(void);
void mcUnlock(void);
void mcAsyncWriteFile(int handle, const char *path, void *buf, int size, void (*callback)(void *, int), void *callbackArg);
void mcAsyncDelete(int handle, const char *path, void (*callback)(void *, int), void *callbackArg);
void mcAsyncCheckFile(int handle, const char *path, void (*callback)(void *, int), void *callbackArg);
void mcAsyncFormat(int handle, void (*callback)(void *, int), void *callbackArg);
void mcAsyncGetDir(int handle, const char *path, McDirEntry *entries, int offset, int count, void (*callback)(void *, int), void *callbackArg);
void mcAsyncGetEntSpace(int handle, const char *path, int *outSpace, void (*callback)(void *, int), void *callbackArg);
void mcAsyncMkdir(int handle, const char *path, void (*callback)(void *, int), void *callbackArg);
void mcAsyncReadFile(int handle, const char *path, void *buf, int offset, int size, void (*callback)(void *, int), void *callbackArg);
void mcAsyncRename(int handle, const char *oldPath, const char *newPath, void (*callback)(void *, int), void *callbackArg);
void mcAsyncSetFileInfo(int handle, const char *path, unsigned char *info, int flags, void (*callback)(void *, int), void *callbackArg);
void mcAsyncUnformat(int handle, void (*callback)(void *, int), void *callbackArg);
void mcAsyncWriteFileAt(int handle, const char *path, void *buf, int offset, int size, void (*callback)(void *, int), void *callbackArg);
int mcWaitAsync(void);
int mcGetDirEntryValid(int handle);
int mcGetLastReadBytes(int handle);

template <class T>
T min(T a, T b);

extern "C" void waitForMcCompletion(int *command, int *result);

namespace McBlocking {
extern int commandSema;
}

#endif
