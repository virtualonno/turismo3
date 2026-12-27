#include "loader/image.h"
#include "loader/io.h"
#include "loader/heap.h"
#include <string.h>

namespace ImageLoader {

unsigned char *readHostFile(const char *path, unsigned char *data, unsigned int offset, unsigned int count) {
    char name[128];
    strcpy(name, "host:");
    strcat(name, path);
    int fd = openHostDescriptor(name, SCE_RDONLY);
    if (fd < 0)
        return 0;
    unsigned int available = seekHostDescriptor(fd, 0, SCE_SEEK_END) - offset;
    seekHostDescriptor(fd, offset, SCE_SEEK_SET);
    if (!count || count > available)
        count = available;
    if (!data)
        data = (unsigned char *)pdistd::allocate(count);
    // Retail compares the read count even on allocation failure, when it is unset.
    unsigned int received;
    if (data)
        received = pdistd::read(fd, data, count);
    closeHostDescriptor(fd);
    return received == count ? data : 0;
}

bool writeHostFile(const char *path, const unsigned char *data, unsigned int count) {
    char name[128];
    strcpy(name, "host:");
    strcat(name, path);
    int fd = openHostDescriptor(name, SCE_WRONLY | SCE_CREAT | SCE_TRUNC);
    if (fd < 0)
        return false;
    pdistd::write(fd, data, count);
    closeHostDescriptor(fd);
    return true;
}

unsigned int hostFileSize(const char *path) {
    int info[2];
    char name[128];
    strcpy(name, "host:");
    strcat(name, path);
    if (queryHostFile(name, info) < 0)
        return 0;
    return info[1];
}

bool hostFileExists(const char *path) {
    int info[2];
    char name[128];
    strcpy(name, "host:");
    strcat(name, path);
    if (queryHostFile(name, info) < 0)
        return false;
    return true;
}

}
