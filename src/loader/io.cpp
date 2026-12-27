#include "ee_hw.h"
#include "loader/io.h"
#include <eekernel.h>
#include <sifdev.h>

// Create a semaphore of one unit, waiting for a free slot when there is none.
extern "C" int createSemaphore(unsigned int initial) {
    SemaParam param;
    param.maxCount = 1;
    param.initCount = initial;
    param.option = 0;
    int semaphore;
    while ((semaphore = CreateSema(&param)) == -1)
        yieldThread();
    // Semaphore zero is indistinguishable from an unset handle.
    if (semaphore == 0)
        return createSemaphore(initial);
    return semaphore;
}

// Give lower-priority threads about a hundred turns.
extern "C" void yieldThread() {
    ThreadParam status;
    int thread = GetThreadId();
    ReferThreadStatus(thread, &status);
    ChangeThreadPriority(thread, 126);
    for (int remaining = 99; remaining >= 0; --remaining) {
        spinDelay(10);
        RotateThreadReadyQueue(126);
    }
    ChangeThreadPriority(thread, status.currentPriority);
}

// Signal with the form of the call meant for interrupt handlers. The Status
// register is read first and its value dropped.
extern "C" int signalSemaphore(int semaphore) {
    unsigned int status;
    status = ee_mfc0_status();
    return iSignalSema(semaphore);
}

int openHostDescriptor(const char *path, int flags) {
    lockFileIO();
    int fd = sceOpen(path, flags);
    unlockFileIO();
    return fd;
}

int seekHostDescriptor(int fd, int offset, int origin) {
    lockFileIO();
    int position = sceLseek(fd, offset, origin);
    unlockFileIO();
    return position;
}

namespace pdistd {

int read(int fd, void *data, int size) {
    lockFileIO();
    int result = sceRead(fd, data, size);
    unlockFileIO();
    return result;
}

int write(int fd, const void *data, int size) {
    lockFileIO();
    int result = sceWrite(fd, const_cast<void *>(data), size);
    unlockFileIO();
    return result;
}

}

int closeHostDescriptor(int fd) {
    lockFileIO();
    int result = sceClose(fd);
    unlockFileIO();
    return result;
}

// The file query declares the seek entry with 64-bit offsets.
extern "C" long seekHostOffset(int fd, long offset, int origin) __attribute__((alias("seekHostDescriptor")));

int queryHostFile(const char *path, int *info) {
    int fd = openHostDescriptor(path, SCE_RDONLY);
    if (fd < 0)
        return -1;
    long size = seekHostOffset(fd, 0, SCE_SEEK_END);
    closeHostDescriptor(fd);
    info[0] = 17;
    info[1] = size;
    return 0;
}

// Busy-wait without yielding the thread; each unit is 75 passes of the loop.
extern "C" void spinDelay(long delay)
{
    __asm__ volatile(
        ".set noreorder\n\t"
        ".set noat\n\t"
        "daddu $at, %0, $0\n"
        "1:\n\t"
        "nop\n\t"
        "nop\n\t"
        "nop\n\t"
        "nop\n\t"
        "nop\n\t"
        "nop\n\t"
        "bgez $at, 1b\n\t"
        "daddiu $at, $at, -1\n\t"
        ".set at\n\t"
        ".set reorder"
        : : "r"(delay * 75));
}
