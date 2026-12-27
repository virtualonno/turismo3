#include <sifdev.h>

// File queries use the long-offset declaration of the same seek entry.
extern "C" long seekHostOffset(int, long, int) __attribute__((alias("pdistdSeekFile")));

namespace pdistd {
void lockFileIO();
void unlockFileIO();
} // namespace pdistd

extern "C" int pdistdOpenFile(const char *path, int flags) {
    pdistd::lockFileIO();
    int descriptor = sceOpen(path, flags);
    pdistd::unlockFileIO();
    return descriptor;
}

extern "C" int pdistdSeekFile(int descriptor, int offset, int origin) {
    pdistd::lockFileIO();
    int position = sceLseek(descriptor, offset, origin);
    pdistd::unlockFileIO();
    return position;
}

namespace pdistd {

int read(int fd, void *buffer, int size) {
    lockFileIO();
    int result = sceRead(fd, buffer, size);
    unlockFileIO();
    return result;
}

int write(int fd, const void *buffer, int size) {
    lockFileIO();
    int result = sceWrite(fd, buffer, size);
    unlockFileIO();
    return result;
}

} // namespace pdistd

extern "C" int pdistdCloseFile(int descriptor) {
    pdistd::lockFileIO();
    int result = sceClose(descriptor);
    pdistd::unlockFileIO();
    return result;
}

extern "C" int pdistdStatFile(const char *path, int *fileInfo) {
    int descriptor = pdistdOpenFile(path, 1);
    if (descriptor < 0)
        return -1;
    long size = seekHostOffset(descriptor, 0, 2);
    pdistdCloseFile(descriptor);
    fileInfo[0] = 17;
    fileInfo[1] = (int)size;
    return 0;
}
