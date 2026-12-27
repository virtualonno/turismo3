#ifndef LOADER_IO_H
#define LOADER_IO_H

#include "gt3/edition.h"

// The launch disc uses the 2.2.2 EE libraries and IOP image. Later discs
// carry the 2.2.4 kernel and CD/DVD command protocol.
#if GT3_SDK_224
#define LOADER_SDK_VERSION 224
#else
#define LOADER_SDK_VERSION 222
#endif

#ifdef __cplusplus
#include <libmc.h>

// Host descriptors, shared with the loader's pdistd implementation.
extern "C" {
int createSemaphore(unsigned int initial);
int signalSemaphore(int semaphore);
void yieldThread();
void spinDelay(long delay);
int lockFileIO();
void unlockFileIO();
int openHostDescriptor(const char *path, int flags);
int seekHostDescriptor(int fd, int offset, int origin);
int closeHostDescriptor(int fd);
int queryHostFile(const char *path, int *info);
}

namespace pdistd {

void initMemoryCards();
void endMemoryCards();
int cardInfo(unsigned int port, unsigned int slot, int *type, int *freeBlocks, int *formatted);
int cardDirectory(unsigned int port, unsigned int slot, const char *path, unsigned int mode,
                  int count, sceMcTblGetDir *entries);
int cardOpen(unsigned int port, unsigned int slot, const char *path, int flags);
int cardRead(int fd, void *data, int size);
int cardClose(int fd);

int read(int fd, void *data, int size);
int write(int fd, const void *data, int size);

}

#endif
#endif
