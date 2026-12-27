#ifndef GT3_CORE_LIB_SIFFILE_H
#define GT3_CORE_LIB_SIFFILE_H

/* libkernl file RPC. Every request starts with the same completion
   information. The commands differ in both layout and transfer length. */
enum {
    FioAsync = 0x8000,
    FioOpenMask = 0x0fffffff,
    FioAllocated = 0x10000000,
    FioSkipCacheSync = 0x20000000
};

struct FioDesc {
    int iopFd;
    unsigned int flags;
    unsigned char pad08[8];
};

struct FioHeader {
    int semaphore;
    void *result;
    int resultSize;
};

/* The unaligned bytes at each end of a read arrive with its completion. */
struct FioReadEdges {
    int first, last;
    unsigned char *start, *end;
    unsigned char head[64], tail[64];
};

struct FioPathRequest {
    struct FioHeader header;
    char name[1024];
};

struct FioMkdirRequest {
    struct FioHeader header;
    int mode;
    char name[1024];
};

struct FioAddDriverRequest {
    struct FioHeader header;
    void *driver;
};

struct FioGetStatRequest {
    struct FioHeader header;
    void *stat;
    unsigned char name[1024];
};

struct FioSyncRequest {
    struct FioHeader header;
    unsigned char pad0c[4];
    int flag;
    char name[1024];
};

struct FioChangeStatRequest {
    struct FioHeader header;
    int mask;
    unsigned char stat[64], name[1024];
};

struct FioCloseRequest {
    struct FioHeader header;
    int fd, index;
};

struct FioReadDirectoryRequest {
    struct FioHeader header;
    int fd;
    void *entry;
};

struct FioPathPairRequest {
    struct FioHeader header;
    char first[1024], second[1024];
};

struct FioReadLinkRequest {
    struct FioHeader header;
    unsigned int size;
    char *out;
    char name[1024];
};

struct FioMountRequest {
    struct FioHeader header;
    char fs[1024], device[1024], args[1024];
    int flags, size;
};

struct FioDeviceControlRequest {
    struct FioHeader header;
    char device[1024], args[1024];
    int cmd;
    unsigned int size;
    void *out;
    unsigned int outSize;
};

struct FioIoControlRequest {
    struct FioHeader header;
    int fd, cmd;
    char args[1024];
    void *out;
    unsigned int outSize, size;
};

struct FioFormatRequest {
    struct FioHeader header;
    char device[1024], block[1024], args[1024];
    int size;
};

struct FioOpenRequest {
    struct FioHeader header;
    int flags, mode;
    char name[1024];
    int index;
};

struct FioSeekRequest {
    struct FioHeader header;
    int fd, offset, origin, index;
};

struct FioSeek64Request {
    struct FioHeader header;
    int fd;
    long offset;
    int origin, index;
};

struct FioReadRequest {
    struct FioHeader header;
    int fd;
    void *buffer;
    int size;
    unsigned char pad18[4];
    int index;
};

struct FioWriteRequest {
    struct FioHeader header;
    int fd;
    const void *buffer;
    int size, prefix;
    unsigned char bytes[16];
    int index;
};

union FioRequest {
    struct FioHeader header;
    struct FioPathRequest path;
    struct FioMkdirRequest mkdir;
    struct FioAddDriverRequest adddrv;
    struct FioGetStatRequest getstat;
    struct FioSyncRequest sync;
    struct FioChangeStatRequest chstat;
    struct FioCloseRequest close;
    struct FioReadDirectoryRequest directory;
    struct FioPathPairRequest pair;
    struct FioReadLinkRequest link;
    struct FioMountRequest mount;
    struct FioDeviceControlRequest devctl;
    struct FioIoControlRequest ioctl2;
    struct FioFormatRequest format;
    struct FioOpenRequest open;
    struct FioSeekRequest seek;
    struct FioSeek64Request seek64;
    struct FioReadRequest read;
    struct FioWriteRequest write;
    unsigned char data[3136];
};

#endif
