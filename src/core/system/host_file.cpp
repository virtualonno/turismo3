#include "core/system/host_file.h"
#include "core/system/pdistd_heap.h"
#include <string.h>

extern "C" {
int pdistdOpenFile(const char *path, int flags);
int pdistdCloseFile(int descriptor);
int pdistdSeekFile(int descriptor, int offset, int origin);
}
namespace pdistd {
int read(int, void *, int);
int write(int, const void *, int);
}

void *readHostFile(const char *name, void *memory, unsigned offset, unsigned count) {
    char path[128];
    strcpy(path, "host:");
    strcat(path, name);
    int fd = pdistdOpenFile(path, 1);
    if (fd < 0) return 0;
    unsigned available = pdistdSeekFile(fd, 0, 2) - offset;
    pdistdSeekFile(fd, offset, 0);
    if (!count || available < count) count = available;
    if (!memory) memory = pdistd::malloc(count);
    unsigned bytes;
    if (memory) bytes = pdistd::read(fd, memory, count);
    pdistdCloseFile(fd);
    return bytes == count ? memory : 0;
}

int writeHostFile(const char *name, const void *memory, int size) {
    char path[128];
    strcpy(path, "host:");
    strcat(path, name);
    int fd = pdistdOpenFile(path, 0x602);
    if (fd < 0) return 0;
    pdistd::write(fd, memory, size);
    pdistdCloseFile(fd);
    return 1;
}

int hostFileSize(const char *name) {
    HostFileStatus info;
    char path[128];
    strcpy(path, "host:");
    strcat(path, name);
    if (pdistdStatFile(path, &info) < 0) return 0;
    return info.size;
}

int hostFileExists(const char *name) {
    HostFileStatus info;
    char path[128];
    strcpy(path, "host:");
    strcat(path, name);
    if (pdistdStatFile(path, &info) < 0) return 0;
    return 1;
}
